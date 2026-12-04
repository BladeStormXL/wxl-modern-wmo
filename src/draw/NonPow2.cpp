// SPDX-License-Identifier: GPL-3.0-or-later
// GxTexCreate without its power-of-two test for a map object level's textures.

#include "draw/NonPow2.hpp"

#include "draw/Gx.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"

#include <windows.h>

#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>

namespace wxl_modern_wmo::draw::nonpow2
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        // GxTexCreate(target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId&), Wow.exe
        // 0x00681D90, cdecl (its disassembly: the arguments at ebp+8 to ebp+0x30, CGxTexFlags one dword by value).
        constexpr uintptr_t kGxTexCreate = 0x00681D90;
        // CGxDevice::TexCreate, the device's vtable at 0xE4 (GxTexCreate calls it there), thiscall with the same arguments.
        constexpr uint32_t kTexCreateSlot = 0xE4 / 4;
        constexpr uint32_t kFormatsLast = 0xD;   // GxTexCreate: format and dataFormat at most 13

        int32_t __cdecl GxTexCreate(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t dataFormat,
                                    uint32_t flags, void* userArg, void* userFunc, const char* name, CGxTex** texId);
        wxl::Hook<decltype(&GxTexCreate)> g_hook;
        // TextureAllocGxTex(target, width, height, depth, format, flags, userArg, userFunc, dataFormat, name), Wow.exe
        // 0x004B6760, cdecl: the one that knows the texture's name; it reaches GxTexCreate through its CGxTexParms form
        // (0x00681EE0), which hands GxTexCreate an empty name.
        constexpr uintptr_t kTextureAllocGxTex = 0x004B6760;
        CGxTex* __cdecl TextureAllocGxTex(uint32_t target, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint32_t flags,
                                          void* userArg, void* userFunc, uint32_t dataFormat, const char* name);
        wxl::Hook<decltype(&TextureAllocGxTex)> g_alloc;
        thread_local const char* t_level = nullptr;   // the level texture TextureAllocGxTex is making (its name)
        bool g_on = false;
        uint64_t g_made = 0, g_refused = 0, g_logAt = 0;
        std::string g_names;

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
            // The client's own tests (0x00681D90) but the power of two: the target made, sizes from 8 to the device's
            // largest, the formats, no mip generation of a compressed format (and none without the device's), a filter the
            // device has, a fill callback.
            *texId = nullptr;
            const CGxCaps& caps = device->m_caps;
            const bool mipsGen = (flags & 0x40) != 0;
            const bool ok = caps.m_texTarget[0] == 1 && width >= 8 && height >= 8 && width <= caps.m_texMaxSize[0] &&
                            height <= caps.m_texMaxSize[0] && format <= kFormatsLast && dataFormat <= kFormatsLast && userFunc &&
                            !(mipsGen && (!caps.m_generateMipMaps || (format >= 6 && format <= 8))) &&
                            !((flags & 7) == 5 && !caps.m_texFilterAnisotropic);
            if (!ok) {
                ++g_refused;
                return g_hook(target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId);
            }
            using TexCreateFn = int32_t(__fastcall*)(CGxDevice*, void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                                     void*, void*, const char*, CGxTex**);
            const auto create = reinterpret_cast<TexCreateFn>((*reinterpret_cast<void* const* const*>(device))[kTexCreateSlot]);
            const int32_t made = create(device, nullptr, target, width, height, depth, format, dataFormat, flags, userArg, userFunc, name, texId);
            if (made) {
                ++g_made;
                if (g_names.size() < 400)
                    g_names += std::string(g_names.empty() ? "" : ", ") + name + " " + std::to_string(width) + "x" + std::to_string(height);
            }
            return made;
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
        const bool put = g_hook.Attach("GxTexCreate", kGxTexCreate, &GxTexCreate) &&
                         g_alloc.Attach("TextureAllocGxTex", kTextureAllocGxTex, &TextureAllocGxTex);
        wxl::Log::Info("map objects: a level's textures of a size not a power of two {} (LevelTexturesNonPow2)",
                       put ? "made by the device (GxTexCreate's power-of-two test left out for them)"
                           : "left to the client: GxTexCreate is not observed (they load as its green placeholder)");
        return put;
    }

    void Frame()
    {
        const uint64_t now = GetTickCount64();
        if (!g_logAt)
            g_logAt = now + 60000;
        if (now < g_logAt)
            return;
        g_logAt = now + 60000;
        if (g_made || g_refused)
            wxl::Log::Info("map objects: the last minute, {} level textures of a size not a power of two made by the device, {} refused by "
                           "the client's other tests{}{}",
                           g_made, g_refused, g_names.empty() ? "" : ": ", g_names);
        g_made = g_refused = 0;
        g_names.clear();
    }
}
