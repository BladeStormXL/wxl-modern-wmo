// SPDX-License-Identifier: GPL-3.0-or-later
// The client's green placeholder watched at each draw of the colour pass, emptied for a newer material, logged.

#include "draw/GreenWatch.hpp"

#include "draw/Gx.hpp"
#include "lod/Draw.hpp"
#include "lod/Fade.hpp"
#include "native/Switches.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/free/H.hpp"

#include <windows.h>

#include <format>
#include <string>
#include <unordered_set>

namespace wxl_modern_wmo::draw::green
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        CTexture* g_placeholder = nullptr;
        std::unordered_set<uint64_t> g_told;   // (root, material) logged
        std::unordered_set<uint64_t> g_toldLevels;   // (group, material) of level groups told
        uint64_t g_draws = 0, g_fading = 0, g_emptied = 0, g_logAt = 0;

        /// The stages a map object draw reads: the texture stages 0 to 3 and 8 to 12 (4 to 7 hold the shadow maps).
        constexpr uint32_t kStages[] = {0, 1, 2, 3, 8, 9, 10, 11, 12};

        const char* RoleName(lod::fade::Role role)
        {
            return role == lod::fade::Role::kEnter ? "the level coming in" : role == lod::fade::Role::kLeave ? "the level going out" : "none";
        }

        /// The group's number in its root, or -1: a level group (it is not in the root's array).
        int32_t GroupIndex(const CMapObj* root, const CMapObjGroup* group)
        {
            const int32_t n = root->m_groupInfoCount < 512 ? root->m_groupInfoCount : 512;
            for (int32_t i = 0; i < n; ++i)
                if (root->m_mapObjGroupArray[i] == group)
                    return i;
            return -1;
        }
    }

    void Note(CTexture* placeholder)
    {
        if (!placeholder || placeholder == g_placeholder)
            return;
        if (g_placeholder) {
            // Not expected while our reference holds the first one: TextureCreate hands the same texture back by name.
            static bool told = false;
            if (!told) {
                told = true;
                wxl::Log::Warn("map objects: the client made a second green placeholder ({} at 0x{:X}, the first at 0x{:X}); "
                               "the first one kept for the watch",
                               placeholder->m_filename, reinterpret_cast<uintptr_t>(placeholder),
                               reinterpret_cast<uintptr_t>(g_placeholder));
            }
            return;
        }
        // A reference of our own, never given back. The client frees a texture when the last material holding it lets
        // go (CMapObj::Clear, Wow.exe 0x007AE3B0; HandleClose 0x0047BF30 deletes it at a count of 0): a pointer kept
        // without a reference was read once the roots holding the placeholder were gone (TextureGetGxTex, 0x004B6D26).
        reinterpret_cast<wxl::offsets::HandleDuplicateFn>(wxl::offsets::HandleDuplicate)(
            static_cast<uint32_t>(reinterpret_cast<uintptr_t>(placeholder)));
        g_placeholder = placeholder;
        wxl::Log::Info("map objects: the client's green placeholder {} (0x{:X}) held by a reference of our own, for the "
                       "watch of the draws",
                       placeholder->m_filename, reinterpret_cast<uintptr_t>(placeholder));
    }

    namespace
    {
        const char* NameOf(const CTexture* t) { return t ? t->m_filename : "(none)"; }

        /// The texture a stage holds, by the material's own two when it is one of them.
        std::string StageText(CGxTex* tex, const SMOMaterial* m, CGxTex* green)
        {
            if (!tex)
                return "empty";
            if (tex == green)
                return "the green placeholder";
            if (m)
                for (uint32_t k = 0; k < 2; ++k) {
                    CTexture* t = reinterpret_cast<CTexture* const*>(&m->m_runTimeData[2])[k];
                    if (t && t->m_gxTex == tex)
                        return std::string(k ? "its texture_2 " : "its texture_1 ") + NameOf(t);
                }
            return "another texture";
        }

        void TellLevel(const Batch& b, CGxTex* green)
        {
            const uint32_t level = lod::g_drawLevel;
            if (!b.sample || !native::g_switches.debug || g_toldLevels.size() >= 400 || !level)
                return;
            const uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(b.group)) << 20) ^ b.material;
            if (!g_toldLevels.insert(key).second)
                return;
            CGxDevice* d = gx::Device();
            const auto stage = [&](uint32_t s) {
                return StageText(static_cast<CGxTex*>(d->m_appRenderStates.m_data[GxRs_Texture0 + s].m_value.m_data.p), b.client, green);
            };
            std::string own;
            for (uint32_t k = 0; b.client && k < 2; ++k) {
                const CTexture* t = reinterpret_cast<CTexture* const*>(&b.client->m_runTimeData[2])[k];
                own += std::format("{}texture {}: {}", k ? "; " : "", k + 1,
                                   t ? std::format("{} ({}x{}, {})", t->m_filename, t->m_gxWidth, t->m_gxHeight,
                                                   t->m_gxTex ? "on the device" : "NOT LOADED")
                                     : std::string("none"));
            }
            wxl::Log::Info("map object level draw: {} level {} group '{}' (index {}), material {} (its file's shader {}, the client's {}, "
                           "texture_1 FileDataID {}), cross-fade {}; stage 0: {}; stage 1: {}; the client's {}",
                           b.root->m_wmoName, level, b.group->m_groupName ? b.group->m_groupName : "", GroupIndex(b.root, b.group),
                           b.material, b.fileShader, b.clientShader, b.texture1,
                           RoleName(lod::fade::CurrentRole()), stage(0), stage(1), own);
        }
    }

    uint32_t BeforeDraw(const Batch& b)
    {
        if (!b.root || !b.group)
            return 0;
        CGxTex* placeholderTex = g_placeholder ? gx::GxTex(g_placeholder) : nullptr;
        if (b.sample && gx::Device() && gx::Device()->m_appRenderStates.m_data)
            TellLevel(b, placeholderTex);
        if (!g_placeholder)
            return 0;
        CGxTex* green = gx::GxTex(g_placeholder);
        if (!green)
            return 0;
        CGxDevice* d = gx::Device();
        if (!d || !d->m_appRenderStates.m_data)
            return 0;
        uint32_t found = 0, stageMask = 0;
        for (const uint32_t s : kStages)
            if (d->m_appRenderStates.m_data[GxRs_Texture0 + s].m_value.m_data.p == green)
                ++found, stageMask |= 1u << s;
        if (!found)
            return 0;
        const lod::fade::Role role = lod::fade::CurrentRole();
        const bool newer = b.fileShader >= 7;
        ++g_draws;
        g_fading += role != lod::fade::Role::kNone;
        const bool guard = newer && native::g_switches.greenGuard;
        if (guard)
            for (const uint32_t s : kStages)
                if (stageMask >> s & 1)
                    gx::Bind(static_cast<EGxRenderState>(GxRs_Texture0 + s), nullptr);
        g_emptied += guard;
        const uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(b.root)) << 20) ^ b.material;
        if (g_told.size() < 256 && g_told.insert(key).second) {
            const int32_t index = GroupIndex(b.root, b.group);
            wxl::Log::Warn("map objects: the client's green placeholder (createcrappygreentexture) on stages 0x{:X} of a draw: {} group "
                           "{} '{}' ({}), material {} (its file's shader {}, the client's {}, texture_1 {}){}, cross-fade: {}; "
                           "{}",
                           stageMask, b.root->m_wmoName, index, b.group->m_groupName ? b.group->m_groupName : "",
                           index >= 0 ? "the base" : "a level group", b.material, b.fileShader, b.clientShader, b.texture1,
                           b.transition ? ", a transition batch" : "",
                           RoleName(role), guard ? "the stages emptied (GreenGuard)" : newer ? "left (GreenGuard off)" : "left (a material of the client's own)");
        }
        return guard ? found : 0;
    }

    void Frame()
    {
        const uint64_t now = GetTickCount64();
        if (!g_logAt)
            g_logAt = now + 60000;
        if (now < g_logAt)
            return;
        g_logAt = now + 60000;
        if (g_draws)
            wxl::Log::Info("map objects: the last minute, {} draws found the client's green placeholder on a stage ({} in a cross-fade), "
                           "{} of them emptied (GreenGuard)",
                           g_draws, g_fading, g_emptied);
        g_draws = g_fading = g_emptied = 0;
    }
}
