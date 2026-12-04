// SPDX-License-Identifier: GPL-3.0-or-later
// GxTexCreate without its power-of-two test for a map object level's textures.

#include "draw/NonPow2.hpp"

#include "draw/Gx.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cctype>
#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::draw::nonpow2
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = wxl::offsets;

        // GxTexCreate(target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId&) at
        // GxTexCreate_681D90, cdecl (its disassembly: the arguments at ebp+8 to ebp+0x30, CGxTexFlags one dword by value). It
        // calls CGxDevice::TexCreate through the device's vtable (slot TexCreate, byte 0xE4), thiscall with the same arguments.
        constexpr uint32_t kFormatsLast = 0xD;   // GxTexCreate: format and dataFormat at most 13

        int32_t __cdecl GxTexCreate(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t dataFormat,
                                    uint32_t flags, void* userArg, void* userFunc, const char* name, CGxTex** texId);
        wxl::Hook<decltype(&GxTexCreate)> g_hook;
        // TextureAllocGxTex(target, width, height, depth, format, flags, userArg, userFunc, dataFormat, name), cdecl: the one
        // that knows the texture's name; it reaches GxTexCreate through its CGxTexParms form (GxTexCreate_681EE0), which hands
        // GxTexCreate an empty name.
        CGxTex* __cdecl TextureAllocGxTex(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t flags,
                                          void* userArg, void* userFunc, uint32_t dataFormat, const char* name);
        wxl::Hook<decltype(&TextureAllocGxTex)> g_alloc;
        thread_local const char* t_level = nullptr;   // the level texture TextureAllocGxTex is making (its name)
        bool g_on = false;

        bool Pow2(uint32_t v) { return (v & (v - 1)) == 0; }

        /// A map object level's texture by its name: world\wmo\...\..._lodN.blp or _lodN_l.blp.
        bool LevelTexture(const char* name)
        {
            if (!name)
                return false;
            char low[260];
            size_t n = 0;
            for (; name[n] && n < sizeof low - 1; ++n)
                low[n] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[n])));
            low[n] = 0;
            if (!std::strstr(low, "wmo"))
                return false;
            const char* lod = std::strstr(low, "_lod");
            return lod && lod[4] >= '1' && lod[4] <= '9';
        }

        int32_t __cdecl GxTexCreate(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t dataFormat,
                                    uint32_t flags, void* userArg, void* userFunc, const char* name, CGxTex** texId)
        {
            CGxDevice* device = gx::Device();
            if (!g_on || target != 0 || (Pow2(width) && Pow2(height)) || !device || !texId || !t_level)
                return g_hook(target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId);
            name = t_level;
            // The client's own tests (wxl::offsets::GxTexCreate_681D90) but the power of two: the target made, sizes from 8 to the device's
            // largest, the formats, no mip generation of a compressed format (and none without the device's), a filter the
            // device has, a fill callback.
            *texId = nullptr;
            const CGxCaps& caps = device->m_caps;
            const bool mipsGen = (flags & 0x40) != 0;
            const bool ok = caps.m_texTarget[0] == 1 && width >= 8 && height >= 8 && width <= caps.m_texMaxSize[0] &&
                            height <= caps.m_texMaxSize[0] && format <= kFormatsLast && dataFormat <= kFormatsLast && userFunc &&
                            !(mipsGen && (!caps.m_generateMipMaps || (format >= 6 && format <= 8))) &&
                            !((flags & 7) == 5 && !caps.m_texFilterAnisotropic);
            if (!ok)
                return g_hook(target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId);
            using TexCreateFn = int32_t(__fastcall*)(CGxDevice*, void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                                     void*, void*, const char*, CGxTex**);
            void* const* vtable = *reinterpret_cast<void* const* const*>(device);
            const auto create = reinterpret_cast<TexCreateFn>(vtable[off::CGxDeviceD3d::vftable_slot::TexCreate]);
            return create(device, nullptr, target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId);
        }
    }

    namespace
    {
        CGxTex* __cdecl TextureAllocGxTex(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t flags,
                                          void* userArg, void* userFunc, uint32_t dataFormat, const char* name)
        {
            const bool level = g_on && target == 0 && !(Pow2(width) && Pow2(height)) && LevelTexture(name);
            const char* outer = t_level;
            t_level = level ? name : nullptr;
            CGxTex* tex = g_alloc(target, width, height, depth, format, flags, userArg, userFunc, dataFormat, name);
            t_level = outer;
            return tex;
        }
    }

    bool Install(bool on)
    {
        g_on = on;
        if (!on)
            return false;
        const bool put = g_hook.Attach("GxTexCreate", off::GxTexCreate_681D90, &GxTexCreate) &&
                         g_alloc.Attach("TextureAllocGxTex", off::TextureAllocGxTex, &TextureAllocGxTex);
        wxl::Log::Info("map objects: a level's textures of a size not a power of two {} (LevelTexturesNonPow2)",
                       put ? "made by the device (GxTexCreate's power-of-two test left out for them)"
                           : "left to the client: GxTexCreate is not observed (they load as its green placeholder)");
        return put;
    }
}
