// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::InteriorRender: a batch's material by its wide id, SetLighting(group, 0) made as Wow.exe folds it.

// baseline: gen/CMapObj_InteriorRender.gen.cpp 0x0357db65a1e7591a

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "bind/Batches.hpp"

#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "wxl/offsets/free/G.hpp"

#include <new>
#include <typeinfo>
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

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CMapObj_UnifiedRender = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CMapObjGroup *, uint32_t)>(::wxl::offsets::CMapObj::UnifiedRender);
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
            inline const auto SetShaderFogFromDayNight = reinterpret_cast<void(__cdecl*)(int32_t)>(::wxl::offsets::SetShaderFogFromDayNight);
            inline const auto CMapObjGroup_SetLighting = reinterpret_cast<void(__cdecl*)(CMapObjGroup *, uint32_t)>(::wxl::offsets::CMapObjGroup::SetLighting_);
            inline const auto CShadowCache_SetShadowMapGenericInterior = reinterpret_cast<void(__cdecl*)(int32_t)>(::wxl::offsets::CShadowCache::SetShadowMapGenericInterior);
            inline const auto CShadowCache_GetShadowValue = reinterpret_cast<uint32_t(__cdecl*)()>(::wxl::offsets::CShadowCache::GetShadowValue);
            inline const auto CShaderEffect_SetAlphaRefDefault = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CShaderEffect::SetAlphaRefDefault);
            inline const auto CMapObj_SelectWorldShaders = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CMapObj::SelectWorldShaders);
            inline const auto GxRsSet = reinterpret_cast<void(__cdecl*)(EGxRenderState, int32_t)>(::wxl::offsets::GxRsSet_408BF0);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
            inline auto& s_fogMode = *reinterpret_cast<int32_t*>(::wxl::offsets::s_fogMode);
            inline auto& CMapObj_s_lightingMode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMapObj::s_lightingMode);
            inline auto& s_lastSidnColor = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_lastSidnColor);
            inline auto& s_shadowInterior = *reinterpret_cast<int32_t*>(::wxl::offsets::s_shadowInterior);
            inline auto& s_curGroupIsInterior = *reinterpret_cast<int32_t*>(::wxl::offsets::s_curGroupIsInterior);
            inline auto& CMap_s_isStreamingMode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMap::s_isStreamingMode);
            inline auto& CWorldScene_s_defaultTexture = *reinterpret_cast<CTexture **>(::wxl::offsets::CWorldScene::s_defaultTexture);
            inline auto& s_emissiveAmbient = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_emissiveAmbient);
            inline CShaderEffect ** const CMapObj_s_classicShaders = reinterpret_cast<CShaderEffect **>(::wxl::offsets::CMapObj::s_classicShaders);
            inline auto& CShaderEffect_s_shadowValue = *reinterpret_cast<uint32_t*>(::wxl::offsets::CShaderEffect::s_shadowValue);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    static CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, int32_t value)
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

    namespace
    {
        /// CMapObjGroup::SetLighting(group, 0) as Wow.exe folds it into this function's two constant calls: lighting
        /// off once, the unlit vertex constant (its function static, built once) through the device's slot 0x118 when
        /// shaders are on, else the fixed-function lighting state off.
        void SetLightingOff()
        {
            auto& mode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMapObj::s_lightingMode);
            if (mode == 0)
                return;
            mode = 0;
            reinterpret_cast<void*(__cdecl*)()>(::wxl::offsets::DayNight::GetInfo)();
            if (*reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders)) {
                auto& guard = *reinterpret_cast<uint32_t*>(::wxl::offsets::CMapObjGroup::SetLighting::s_unlitGuard);
                auto* unlit = reinterpret_cast<float*>(::wxl::offsets::CMapObjGroup::SetLighting::s_unlit);
                if (!(guard & 1)) {
                    guard |= 1;
                    unlit[0] = 0.0f, unlit[1] = 0.0f, unlit[2] = 0.0f, unlit[3] = 0.5f;
                }
                void* device = *reinterpret_cast<void**>(::wxl::offsets::g_theGxDevicePtr);
                using ShaderConstantsSet = void(__fastcall*)(void* self, void* edx, int32_t target, uint32_t index,
                                                              const float* constants, uint32_t count);
                const auto set = reinterpret_cast<ShaderConstantsSet>((*reinterpret_cast<void***>(device))[0x118 / 4]);
                set(device, nullptr, 0, 11, unlit, 1);
            } else {
                reinterpret_cast<void(__cdecl*)(uint32_t, int32_t)>(::wxl::offsets::GxRsSet_408BF0)(11, 0);
            }
        }
    }

    // CMapObj::InteriorRender (wxl::offsets::CMapObj::InteriorRender, thiscall).
    void __fastcall CMapObj_InteriorRender(CMapObj* self, void* /* edx */, CMapObjGroup * group, uint32_t index)
    {
        if (group->m_parent->m_header->m_flags & 0x2) {
            stock::CMapObj_UnifiedRender(self, nullptr, group, index);
            return;
        }

        group->m_timer = 0.0f;
        stock::CMapObjGroup_AllocVB(group, nullptr);
        stock::CMapObjGroup_SetIndexVB(group, nullptr);
        stock::CMapObjGroup_SetVertexVB(group, nullptr);
        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);

        stock::s_fogMode = -1;
        stock::CMapObj_s_lightingMode = -1;
        stock::s_lastSidnColor = 0xFFFFFFFF;
        stock::s_shadowInterior = -1;

        int32_t fogMode = 2 - (stock::s_curGroupIsInterior != 0);
        CGxTex* defaultTex = nullptr;

        if (stock::CMap_s_isStreamingMode) {
            defaultTex = stock::TextureGetGxTex(stock::CWorldScene_s_defaultTexture, 1, nullptr);
        }

        for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_batchListCount); i++) {
            SMOBatch& batch = group->m_batchList[i];

            if (!index) {
                batch.m_flags &= 0xF;
            }

            if ((batch.m_flags & 0xF0) || stock::CMapObj_CullBatch(&batch)) {
                continue;
            }

            batch.m_flags |= 0xF0;
            SMOMaterial& material = self->m_materialList[bind::BatchMaterial(batch, self)];
            CTexture* texture = SMOMaterial_Textures(&(material))[0];
            CGxTex* gxTex0 = stock::TextureGetGxTex(texture, 0, nullptr);

            if (!gxTex0) {
                if (!defaultTex) {
                    continue;
                }

                gxTex0 = defaultTex;
            }

            CGxTex* gxTex1 = nullptr;

            if (SMOMaterial_Textures(&(material))[1]) {
                gxTex1 = stock::TextureGetGxTex(SMOMaterial_Textures(&(material))[1], 0, nullptr);

                if (!gxTex1) {
                    if (!defaultTex) {
                        continue;
                    }

                    gxTex1 = defaultTex;
                }
            }

            uint32_t shader = material.m_shader;

            if (!shader && !material.m_blendMode && !stock::TextureIsOpaque(texture)) {
                shader = 4;
            }

            GxRsSet(GxRs_Culling, static_cast<int32_t>((material.m_flags & 0x4) == 0));

            uint32_t sidn = (material.m_flags & 0x10) ? *reinterpret_cast<uint32_t*>(&material.m_frameSidnColor) : 0;
            uint32_t sum = stock::s_emissiveAmbient + sidn;
            uint32_t carry = (sum ^ stock::s_emissiveAmbient ^ sidn) & 0x1010100;
            uint32_t saturated = (carry - (carry >> 8)) | (sum - carry);
            CImVector emissive = *reinterpret_cast<CImVector*>(&saturated);
            emissive.g >>= 1;
            emissive.b >>= 1;
            emissive.r >>= 1;
            stock::CMapObj_SetEmissiveColor(emissive);

            stock::GxTexSetWrap(gxTex0, static_cast<EGxTexWrapMode>((material.m_flags & 0x40) == 0), static_cast<EGxTexWrapMode>((material.m_flags & 0x80) == 0));
            CShaderEffect* effect = stock::CMapObj_s_classicShaders[shader];
            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex0);
            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture1, gxTex1);
            stock::CShaderEffect_SetCurrent(effect, nullptr);

            if (i >= group->m_transparencyBatchesCount) {
                bool interiorBatch = i < static_cast<uint32_t>(group->m_transparencyBatchesCount + group->m_intBatchCount);
                stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? fogMode : 0);

                if (interiorBatch) {
                    SetLightingOff();
                } else {
                    stock::CMapObjGroup_SetLighting(group, ((material.m_flags & 0x20) != 0) + 1);
                }

                if (stock::s_shadowInterior != 1) {
                    stock::s_shadowInterior = 1;
                    stock::CShadowCache_SetShadowMapGenericInterior(1);
                    stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
                }

                GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(material.m_blendMode));
                stock::CShaderEffect_SetAlphaRefDefault();
                stock::CMapObj_SelectWorldShaders();
                CGxBatch draw;
                draw.m_primType = GxPrim_Triangles;
                draw.m_start = batch.m_indexStart;
                draw.m_count = batch.m_indexCount;
                draw.m_minIndex = batch.m_vertexStart;
                draw.m_maxIndex = batch.m_vertexEnd;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &draw, 1); }(stock::g_theGxDevicePtr);
                continue;
            }

            if (stock::s_shadowInterior) {
                stock::s_shadowInterior = 0;
                stock::CShadowCache_SetShadowMapGenericInterior(0);
                stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue();
            }

            stock::CMapObjGroup_SetLighting(group, ((material.m_flags & 0x20) != 0) + 1);
            stock::SetShaderFogFromDayNight(~material.m_flags & 0x2);
            stock::GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(9));
            stock::CShaderEffect_SetAlphaRefDefault();
            stock::CMapObj_SelectWorldShaders();
            CGxBatch draw;
            draw.m_primType = GxPrim_Triangles;
            draw.m_start = batch.m_indexStart;
            draw.m_count = batch.m_indexCount;
            draw.m_minIndex = batch.m_vertexStart;
            draw.m_maxIndex = batch.m_vertexEnd;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &draw, 1); }(stock::g_theGxDevicePtr);

            SetLightingOff();
            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? fogMode : 0);
            if (stock::s_shadowInterior != 1) {
                stock::s_shadowInterior = 1;
                stock::CShadowCache_SetShadowMapGenericInterior(1);
                stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
            }

            stock::GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(7));
            stock::CShaderEffect_SetAlphaRefDefault();
            stock::CMapObj_SelectWorldShaders();
            CGxBatch draw2;
            draw2.m_primType = GxPrim_Triangles;
            draw2.m_start = batch.m_indexStart;
            draw2.m_count = batch.m_indexCount;
            draw2.m_minIndex = batch.m_vertexStart;
            draw2.m_maxIndex = batch.m_vertexEnd;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &draw2, 1); }(stock::g_theGxDevicePtr);
        }

        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
    }
}
