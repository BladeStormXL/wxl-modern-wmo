// SPDX-License-Identifier: GPL-3.0-or-later
// The minimap inside a map object with no minimap tile where the player stands: drawn black, as the client means it.
//
// The client's indoor minimap (3.3.5a build 12340 addresses):
// - MinimapUpdate (0x007F5BA0) turns s_indoor.m_active on when the player is inside a map object (World::QueryObjectInside,
//   or the root's WMOAreaTable flags 1 / 0x18) and, at each reload, asks the root for the quads around the player
//   (World::QueryMapObjMinimap 0x0077F130 -> CMapObj::QueryMapObjMinimap 0x007B00A0); SetupQuad (0x007F5070) names each
//   quad "<wmo>_<group>_<x>_<y>.blp" and looks it up in the minimap translate table: a name it does not hold gives the
//   tile no texture ("No minimap texture", flag 2 cleared). The tiles are the 256 MINIMAPTILE at wxl::offsets::s_tiles (0xA4 bytes:
//   +0x90 texture, +0x94 flags).
// - wxl::offsets::CGMinimapFrame::MinimapTextureCallback (the GxTex_Latch of the 256 x 256 render target
//   "MinimapRenderTarget", wxl::offsets::s_indoor's m_texture, made by CGMinimapFrame::EnterWorld 0x005831C0) clears that
//   target to black (GxSceneClear 0x006813B0, colour 0, the frame's alpha) and draws the tiles that have a texture over it
//   (RenderInsideTexture 0x00581290, RenderInsideSortQuads 0x0057BD10: flags & 2 and a texture).
// - CGMinimapFrame::Render (0x00581E80) asks the target's update when it is dirty, then wxl::offsets::CGMinimapFrame::RenderInside
//   (__thiscall, ret 0xC: scale, centre, colour) draws it masked by the minimap's round mask.
// A map object without minimap tiles is so meant to show a black disc. Here it showed nothing in Direct3D 9 and noise in
// the GX switch, as a target whose texels were never written would (guessed: the log counts the client's
// writes of the target). With no tile to draw, the target holds nothing but that black clear: RenderInside is given a
// solid black texture in its place (wxl::offsets::TextureCreateSolid, the client's own cache of solid textures), the rest of
// its draw (mask, rotation, scale, states) left as it is.

#include "minimap/Inside.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGMinimapFrame.hpp"
#include "wxl/offsets/CSimpleFrame.hpp"
#include "wxl/offsets/MINIMAPINDOOR.hpp"
#include "wxl/offsets/MINIMAPTILE.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::minimap
{
    namespace
    {
        namespace off = wxl::offsets;

        using Tile = off::layout::MINIMAPTILE;
        // s_tiles holds 256 tiles (0xA400 bytes); RenderInsideSortQuads reads a tile's texture (MINIMAPTILE +0x90).
        constexpr uint32_t kTileCount = 256;
        constexpr uint32_t kTileInUse = 2;                 // set by SetupQuad / MinimapFindTile, cleared when no texture
        // s_indoor.m_texture, read by RenderInside at 0x005818BD.
        constexpr uintptr_t kIndoorTexture = off::s_indoor + off::MINIMAPINDOOR::fields::m_texture;

        void __fastcall RenderInside(void* frame, void* edx, float scale, const void* center, const void* color);
        void __cdecl TextureCallback(uint32_t command, uint32_t width, uint32_t height, uint32_t depth, uint32_t mip,
                                     void* user, uint32_t* stride, const void** texels);

        wxl::Hook<decltype(&RenderInside)> g_renderInside;
        wxl::Hook<decltype(&TextureCallback)> g_textureCallback;

        void* g_black = nullptr;     // the client's solid black texture, made at the first black draw
        bool g_blackTried = false;
        uint32_t g_latches = 0;      // the render target's texels written by the client (GxTex_Latch, command 1)
        uint32_t g_blackDraws = 0;   // RenderInside calls given the black texture
        uint32_t g_clientDraws = 0;  // RenderInside calls left as the client makes them

        // What the log said last: the map object's name, its area group and whether the black disc was drawn.
        char g_lastName[260] = {};
        int32_t g_lastGroup = -2;
        int g_lastBlack = -1;

        uint32_t TilesWithTexture()
        {
            uint32_t count = 0;
            for (uint32_t i = 0; i < kTileCount; ++i) {
                const Tile& tile = reinterpret_cast<const Tile*>(off::s_tiles)[i];
                if ((tile.m_flags & kTileInUse) && tile.m_texture)
                    ++count;
            }
            return count;
        }

        void* BlackTexture()
        {
            if (!g_blackTried) {
                g_blackTried = true;
                // CImVector is b, g, r, a: opaque black.
                static const uint32_t kBlack = 0xFF000000u;
                g_black = reinterpret_cast<off::TextureCreateSolidFn>(off::TextureCreateSolid)(&kBlack);
                if (!g_black)
                    wxl::Log::Warn("minimap inside a map object: the client gave no solid black texture: its own indoor texture is drawn");
            }
            return g_black;
        }

        /// A frame's alpha as MinimapTextureCallback reads it (m_alpha x m_parentAlpha / 255); -1 without a frame. The callback
        /// clears with the alpha of CGMinimapFrame::s_minimapFrame, the first minimap frame made (0x00581D9A..0x00581DB4), not
        /// of the frame drawn.
        int ClearAlpha(const void* frame)
        {
            if (!frame)
                return -1;
            const auto& f = *static_cast<const off::layout::CSimpleFrame*>(frame);
            return f.m_alpha * f.m_parentAlpha / 255;
        }

        /// One line when the map object, its area group or the choice changes.
        void Tell(bool black, uint32_t tiles, const void* frame)
        {
            const char* name = reinterpret_cast<const char*>(off::s_mapObjName);
            const int32_t group = *reinterpret_cast<const int32_t*>(off::s_mapObjAreaGroup);
            if (g_lastBlack == static_cast<int>(black) && g_lastGroup == group && std::strncmp(g_lastName, name, sizeof(g_lastName)) == 0)
                return;
            std::strncpy(g_lastName, name, sizeof(g_lastName) - 1);
            g_lastGroup = group;
            g_lastBlack = black;
            const void* first = *reinterpret_cast<void* const*>(off::CGMinimapFrame::s_minimapFrame);
            wxl::Log::Info("minimap inside a map object: the target's clear alpha {} (the first minimap frame {}), the frame drawn {} "
                           "(alpha {}{})", ClearAlpha(first), first, frame, ClearAlpha(frame),
                           first == frame ? ", the same" : ", another frame");
            if (black)
                wxl::Log::Info("minimap inside a map object: {} (area group {}): no minimap tile with a texture around the player "
                               "(0 of {}): drawn black, a solid black texture in place of the indoor render target (its texels "
                               "written {} time(s) by the client so far; {} black draws, {} of the client's)",
                               name, group, kTileCount, g_latches, g_blackDraws, g_clientDraws);
            else
                wxl::Log::Info("minimap inside a map object: {} (area group {}): {} minimap tile(s) with a texture: the client's "
                               "indoor render target drawn (its texels written {} time(s) by the client so far)",
                               name, group, tiles, g_latches);
        }

        void __fastcall RenderInside(void* frame, void* edx, float scale, const void* center, const void* color)
        {
            const uint32_t tiles = TilesWithTexture();
            void* black = tiles ? nullptr : BlackTexture();
            Tell(black != nullptr, tiles, frame);
            if (!black) {
                ++g_clientDraws;
                g_renderInside(frame, edx, scale, center, color);
                return;
            }
            ++g_blackDraws;
            // RenderInside binds s_indoor.m_texture (wxl::offsets::TextureGetGxTex) as its first stage: ours for this draw.
            void** slot = reinterpret_cast<void**>(kIndoorTexture);
            void* own = *slot;
            *slot = black;
            g_renderInside(frame, edx, scale, center, color);
            *slot = own;
        }

        void __cdecl TextureCallback(uint32_t command, uint32_t width, uint32_t height, uint32_t depth, uint32_t mip,
                                     void* user, uint32_t* stride, const void** texels)
        {
            if (command == 1 && ++g_latches == 1) {
                const void* first = *reinterpret_cast<void* const*>(off::CGMinimapFrame::s_minimapFrame);
                wxl::Log::Info("minimap inside a map object: the client writes its indoor render target ({}x{}) for the first time, "
                               "cleared with the alpha {} of the first minimap frame {}", width, height, ClearAlpha(first), first);
            }
            g_textureCallback(command, width, height, depth, mip, user, stride, texels);
        }
    }

    void Install(bool on)
    {
        if (!on) {
            wxl::Log::Info("minimap inside a map object: as the client draws it (MinimapBlackInside off)");
            return;
        }
        if (!g_renderInside.Attach("CGMinimapFrame::RenderInside", off::CGMinimapFrame::RenderInside, &RenderInside)) {
            wxl::Log::Warn("minimap inside a map object: CGMinimapFrame::RenderInside is not observed: no black minimap where a map object has no tile");
            return;
        }
        // Counted only, for the log: whether the client ever writes the indoor render target.
        g_textureCallback.Attach("CGMinimapFrame::MinimapTextureCallback", off::CGMinimapFrame::MinimapTextureCallback, &TextureCallback);
        wxl::Log::Info("minimap inside a map object: drawn black where the map object has no minimap tile around the player "
                       "(MinimapBlackInside); with tiles, the client's indoor minimap");
    }
}
