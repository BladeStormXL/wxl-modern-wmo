// SPDX-License-Identifier: GPL-3.0-or-later
// The client's functions and globals that the unified colour pass of a map object group and the map object shadow pass
// call or read, bound by their Wow.exe 12340 addresses with the conventions the client gives them. Internal header,
// no state of its own.

#pragma once

#include "client/Types.hpp"
#include "draw/Gx.hpp"

#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShadowCache.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native::calls
{
    using namespace wxl_modern_wmo::client;
    namespace off = ::wxl::offsets;

    /// The device's draw (DrawIndexedPrim of a batch list), by its slot in the device's table.
    inline constexpr uint32_t kDrawSlot = 42;

    /// A client address as a function pointer of type `Fn`.
    template <class Fn, class Address>
    Fn At(Address address)
    {
        return reinterpret_cast<Fn>(address);
    }

    /// A client global of type `T` at `address`.
    template <class T, class Address>
    T& Global(Address address)
    {
        return *reinterpret_cast<T*>(address);
    }

    inline CGxDevice* Device() { return draw::gx::Device(); }

    // The group's buffers (thiscall, ecx the group, no argument).
    inline void AllocVB(CMapObjGroup* group) { At<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::AllocVB)(group, nullptr); }
    inline void SetIndexVB(CMapObjGroup* group) { At<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::SetIndexVB)(group, nullptr); }
    inline void SetVertexVB(CMapObjGroup* group) { At<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::SetVertexVB)(group, nullptr); }
    inline void SetTransparencyVB(CMapObjGroup* group)
    {
        At<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::SetTransparencyVB)(group, nullptr);
    }

    // The device's render state stack (thiscall, ecx the device).
    inline void RsPush() { At<void(__fastcall*)(CGxDevice*, void*)>(off::CGxDevice::RsPush)(Device(), nullptr); }
    inline void RsPop() { At<void(__fastcall*)(CGxDevice*, void*)>(off::CGxDevice::RsPop)(Device(), nullptr); }

    /// A pointer state set through the device's RsSet (a texture stage).
    inline void RsSet(EGxRenderState which, void* value) { draw::gx::Bind(which, value); }

    /// A render state set through the device's cache: nothing without a context or when its first 32 bits already hold
    /// `value`; else the state is marked dirty (IRsDirty) and `value` written.
    inline void SetState(EGxRenderState which, int32_t value)
    {
        CGxDevice* device = Device();
        if (!device->m_context)
            return;
        CGxStateBom& held = device->m_appRenderStates.m_data[which].m_value;
        if (held.m_data.i[0] == value)
            return;
        At<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(off::CGxDevice::IRsDirty)(device, nullptr, which);
        held.m_data.i[0] = value;
    }

    /// A float render state set through the client's own cached setter.
    inline void SetStateFloat(EGxRenderState which, float value)
    {
        At<void(__cdecl*)(EGxRenderState, float)>(off::GxRsSet_763C70)(which, value);
    }

    /// The device's draw of one batch.
    inline void DrawBatch(const CGxBatch& batch)
    {
        draw::gx::Slot<void(__fastcall*)(CGxDevice*, void*, const CGxBatch*, uint32_t)>(kDrawSlot)(Device(), nullptr, &batch, 1);
    }

    inline CGxBatch Triangles(uint32_t start, uint32_t count, uint16_t minIndex, uint16_t maxIndex)
    {
        CGxBatch batch{};
        batch.m_primType = GxPrim_Triangles;
        batch.m_start = start;
        batch.m_count = count;
        batch.m_minIndex = minIndex;
        batch.m_maxIndex = maxIndex;
        return batch;
    }

    // Textures.
    inline CGxTex* TextureGetGxTex(CTexture* texture, int32_t flag)
    {
        return At<CGxTex*(__cdecl*)(CTexture*, int32_t, CStatus*)>(off::TextureGetGxTex)(texture, flag, nullptr);
    }
    inline bool TextureIsOpaque(CTexture* texture) { return At<int32_t(__cdecl*)(CTexture*)>(off::TextureIsOpaque)(texture) != 0; }

    // The world shaders and their constants.
    inline void SetEffect(void* effect) { At<void(__fastcall*)(void*, void*)>(off::CShaderEffect::SetCurrent)(effect, nullptr); }
    inline void SetAlphaRefDefault() { At<void(__cdecl*)()>(off::CShaderEffect::SetAlphaRefDefault)(); }
    inline void SelectWorldShaders() { At<void(__cdecl*)()>(off::CMapObj::SelectWorldShaders)(); }
    inline void SetEmissiveColor(CImVector color) { At<void(__cdecl*)(CImVector)>(off::CMapObj::SetEmissiveColor)(color); }
    inline void SetFog(int32_t mode) { At<void(__cdecl*)(int32_t)>(off::SetShaderFogFromDayNight)(mode); }
    inline void SetLighting(CMapObjGroup* group, uint32_t mode)
    {
        At<void(__cdecl*)(CMapObjGroup*, uint32_t)>(off::CMapObjGroup::SetLighting_)(group, mode);
    }
    inline void SetShadowMapGenericInterior(int32_t interior)
    {
        At<void(__cdecl*)(int32_t)>(off::CShadowCache::SetShadowMapGenericInterior)(interior);
    }
    inline uint32_t GetShadowValue() { return At<uint32_t(__cdecl*)()>(off::CShadowCache::GetShadowValue)(); }

    // The globals.
    inline int32_t& FogMode() { return Global<int32_t>(off::s_fogMode); }
    inline int32_t& LightingMode() { return Global<int32_t>(off::CMapObj::s_lightingMode); }
    inline uint32_t& LastSidnColor() { return Global<uint32_t>(off::s_lastSidnColor); }
    inline int32_t& ShadowInterior() { return Global<int32_t>(off::s_shadowInterior); }
    inline uint32_t& ShadowValue() { return Global<uint32_t>(off::CShaderEffect::s_shadowValue); }
    inline bool ShadersOn() { return Global<int32_t>(off::CShaderEffect::s_enableShaders) != 0; }
    inline bool GroupIsInterior() { return Global<int32_t>(off::s_curGroupIsInterior) != 0; }
    inline bool StreamingMode() { return Global<int32_t>(off::CMap::s_isStreamingMode) != 0; }
    inline CTexture* DefaultTexture() { return Global<CTexture*>(off::CWorldScene::s_defaultTexture); }
    inline CImVector EmissiveAmbient() { return Global<CImVector>(off::s_emissiveAmbient); }
    /// The unified pass's effects by client shader id (7 of them; a larger id reads past them, as the client does).
    inline void* UnifiedShader(uint32_t id) { return At<void* const*>(off::CMapObj::s_unifiedShaders)[id]; }
}

namespace wxl_modern_wmo::native::shadow
{
    /// Whether the shadow pass draws consecutive batches that cut no texel as one (on by default). Off: each batch drawn
    /// alone, as the client draws it; for the side-by-side test with Wow.exe only.
    void SetMerge(bool merge);
}
