// SPDX-License-Identifier: GPL-3.0-or-later
// What the native UnifiedRender shares between its files: the client's functions and statics it calls, and the helpers
// Wow.exe inlines into it, each a function of its own here.

#pragma once

#include "client/Types.hpp"

#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShadowCache.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native::unified
{
    using namespace wxl_modern_wmo::client;

    namespace stock
    {
        inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
        inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        inline const auto CShaderEffect_SetFogEnabled = reinterpret_cast<void(__cdecl*)(int32_t)>(::wxl::offsets::CShaderEffect::SetFogEnabled);
        inline const auto DayNight_GetInfo = reinterpret_cast<DayNight::DNInfo *(__cdecl*)()>(::wxl::offsets::DayNight::GetInfo);
        inline const auto CShaderEffect_SetFogParams = reinterpret_cast<void(__cdecl*)(float, float, float, const CImVector &)>(::wxl::offsets::CShaderEffect::SetFogParams);
        inline auto& s_fogMode = *reinterpret_cast<int32_t*>(::wxl::offsets::s_fogMode);
        inline const auto CMapObjGroup_AllocVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::AllocVB);
        inline const auto CMapObjGroup_SetIndexVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::SetIndexVB);
        inline const auto CMapObjGroup_SetVertexVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::SetVertexVB);
        inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
        inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
        inline const auto CMapObj_CullBatch = reinterpret_cast<bool(__cdecl*)(SMOBatch *)>(::wxl::offsets::CMapObj::CullBatch);
        inline const auto TextureIsOpaque = reinterpret_cast<int32_t(__cdecl*)(CTexture *)>(::wxl::offsets::TextureIsOpaque);
        inline const auto CMapObj_SetEmissiveColor = reinterpret_cast<void(__cdecl*)(CImVector)>(::wxl::offsets::CMapObj::SetEmissiveColor);
        inline const auto GxTexSetWrap = reinterpret_cast<void(__cdecl*)(CGxTex *, EGxTexWrapMode, EGxTexWrapMode)>(::wxl::offsets::GxTexSetWrap);
        inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
        inline const auto CShaderEffect_SetCurrent = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*)>(::wxl::offsets::CShaderEffect::SetCurrent);
        inline const auto CMapObjGroup_SetLighting = reinterpret_cast<void(__cdecl*)(CMapObjGroup *, uint32_t)>(::wxl::offsets::CMapObjGroup::SetLighting_);
        inline const auto CShadowCache_SetShadowMapGenericInterior = reinterpret_cast<void(__cdecl*)(int32_t)>(::wxl::offsets::CShadowCache::SetShadowMapGenericInterior);
        inline const auto CShadowCache_GetShadowValue = reinterpret_cast<uint32_t(__cdecl*)()>(::wxl::offsets::CShadowCache::GetShadowValue);
        inline const auto SetShaderFogFromDayNight = reinterpret_cast<void(__cdecl*)(int32_t)>(::wxl::offsets::SetShaderFogFromDayNight);
        inline const auto CShaderEffect_SetAlphaRefDefault = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CShaderEffect::SetAlphaRefDefault);
        inline const auto CMapObj_SelectWorldShaders = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CMapObj::SelectWorldShaders);
        inline const auto CMapObjGroup_SetTransparencyVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::SetTransparencyVB);
        inline const auto GxRsSet = reinterpret_cast<void(__cdecl*)(EGxRenderState, int32_t)>(::wxl::offsets::GxRsSet_408BF0);
        inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
        inline auto& CMapObj_s_lightingMode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMapObj::s_lightingMode);
        inline auto& s_lastSidnColor = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_lastSidnColor);
        inline auto& s_shadowInterior = *reinterpret_cast<int32_t*>(::wxl::offsets::s_shadowInterior);
        inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
        inline auto& s_curGroupIsInterior = *reinterpret_cast<int32_t*>(::wxl::offsets::s_curGroupIsInterior);
        inline auto& CMap_s_isStreamingMode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMap::s_isStreamingMode);
        inline auto& CWorldScene_s_defaultTexture = *reinterpret_cast<CTexture **>(::wxl::offsets::CWorldScene::s_defaultTexture);
        inline auto& s_emissiveAmbient = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_emissiveAmbient);
        inline CShaderEffect ** const CMapObj_s_unifiedShaders = reinterpret_cast<CShaderEffect **>(::wxl::offsets::CMapObj::s_unifiedShaders);
        inline auto& CShaderEffect_s_shadowValue = *reinterpret_cast<uint32_t*>(::wxl::offsets::CShaderEffect::s_shadowValue);
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    inline CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    inline CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    inline void __cdecl GxRsSet(EGxRenderState which, int32_t value)
    {
        if (!stock::g_theGxDevicePtr->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), which);

        if (state.m_value.m_data.p != reinterpret_cast<void*>(static_cast<intptr_t>(value))) {
            stock::CGxDevice_IRsDirty(stock::g_theGxDevicePtr, nullptr, which);
            state.m_value.m_data.p = reinterpret_cast<void*>(static_cast<intptr_t>(value));
        }
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    inline void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // SetShaderFogFromDayNight, inlined in Wow.exe: a function of its own here.
    inline void __cdecl SetShaderFogFromDayNight(int32_t mode)
    {
        if (stock::s_fogMode == mode) {
            return;
        }

        stock::s_fogMode = mode;

        if (!mode) {
            stock::CShaderEffect_SetFogEnabled(0);
            return;
        }

        DayNight::DNInfo* info = stock::DayNight_GetInfo();
        DNFogInfo* fog = (mode & 0x2) ? &info->m_fog : &info->m_fogInterior;
        CImVector black = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
        *reinterpret_cast<uint32_t*>(&black) = 0xFF000000;
        CImVector color = (mode & 0x4) ? black : fog->m_color;
        stock::CShaderEffect_SetFogParams(fog->m_start, fog->m_end, fog->m_density, color);
        stock::CShaderEffect_SetFogEnabled(1);
    }
}
