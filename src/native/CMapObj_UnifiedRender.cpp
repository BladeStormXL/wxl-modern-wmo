// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UnifiedRender: a batch's material by its wide id where a newer file keeps it there, the batches of a newer
// shader drawn by its stock family (CreateMaterial).

// baseline: gen/CMapObj_UnifiedRender.gen.cpp 0x21803e42ed85d5b4

#include "ModernWmoSettings.hpp"
#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "native/Switches.hpp"
#include "draw/BatchCull.hpp"
#include "bind/Counts.hpp"
#include "bind/RootSide.hpp"
#include "draw/DecalCache.hpp"
#include "draw/Gx.hpp"
#include "draw/BlendOrder.hpp"
#include "draw/DrawStats.hpp"
#include "draw/GreenWatch.hpp"
#include "draw/PassTrace.hpp"
#include "lod/Draw.hpp"
#include "lod/Fade.hpp"

#include <new>
#include <vector>
#include <windows.h>
#include <typeinfo>
#include "wxl/Log.hpp"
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

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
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

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    static void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // SetShaderFogFromDayNight, inlined in Wow.exe: a function of its own here.
    static void __cdecl SetShaderFogFromDayNight(int32_t mode)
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

    // CMapObj::UnifiedRender, Wow.exe 0x007A9380 (thiscall).
    void __fastcall CMapObj_UnifiedRender(CMapObj* self, void* /* edx */, CMapObjGroup * group, uint32_t index)
    {
        // DrawStats: one frame in eight, what the group's batches draw and what each part costs (draw/DrawStats.hpp).
        namespace stats = ::wxl_modern_wmo::draw::stats;
        namespace trace = ::wxl_modern_wmo::draw::trace;
        const bool sample = stats::Sampling();
        const uint64_t groupStart = sample ? stats::Now() : 0;
        if (sample)
            stats::GroupBegin(group, ::wxl_modern_wmo::lod::fade::CurrentRole() != ::wxl_modern_wmo::lod::fade::Role::kNone);
        // The settings followed at once (null in the tests: the client's order of work).
        const ::ModernWmoSettings* live = ::wxl_modern_wmo::native::g_live;
        const bool skipEmpty = live && live->SkipEmptyGroups;

        group->m_timer = 0.0f;
        // A part of the group's draw outside its batches, timed on a measured frame (DrawStats, "the rest of the group").
        uint64_t restAt = sample ? stats::Now() : 0;
        auto rest = [&](stats::Rest part) {
            if (!sample)
                return;
            const uint64_t now = stats::Now();
            stats::AddRest(part, now - restAt);
            restAt = now;
        };

        // Each batch's own box where its file gives none (newer files), for the client's frustum test of each batch.
        const ::wxl_modern_wmo::draw::batchbox::Box* boxes = ::wxl_modern_wmo::draw::BatchBoxes(group);
        rest(stats::Rest::kBoxes);

        // Whether a batch is left to draw: not drawn already this frame (the group reached through another portal), not
        // outside the view; it is then marked drawn.
        auto leftToDraw = [&](uint32_t i) {
            SMOBatch& batch = group->m_batchList[i];

            if (!index) {
                batch.m_flags &= 0xF;
            }

            // A transition batch is drawn twice (three times without programs), the others once.
            const uint32_t batchDraws = i < group->m_transparencyBatchesCount ? (stock::CShaderEffect_s_enableShaders ? 2u : 3u) : 1u;
            if (batch.m_flags & 0xF0) {
                if (sample)
                    stats::LeftOut(stats::Left::kDrawnAlready);
                return false;
            }
            const uint64_t cullStart = sample ? stats::Now() : 0;
            const bool culled = ::wxl_modern_wmo::draw::CullBatch(batch, boxes, i, batchDraws);
            if (sample) {
                stats::AddCull(stats::Now() - cullStart);
                if (culled)
                    stats::LeftOut((batch.m_flags & 0x2) && boxes ? stats::Left::kOurBox : stats::Left::kClientBox);
            }
            if (culled) {
                return false;
            }

            batch.m_flags |= 0xF0;
            return true;
        };

        // SkipEmptyGroups: the tests read the client's frustum alone (set by CMapObj::RenderGroup before this call), so
        // they are made before the group's buffers and states are set, and a group none of whose batches is left to draw
        // is given back at once, as its batches' loop would have left it. Off: tested in the loop, as the client does.
        static std::vector<uint32_t> toDraw;
        toDraw.clear();
        if (skipEmpty) {
            for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_batchListCount); i++)
                if (leftToDraw(i))
                    toDraw.push_back(i);
            if (toDraw.empty()) {
                ::wxl_modern_wmo::draw::NoteGroupDraws(0, true);
                if (sample)
                    stats::GroupEnd(stats::Now() - groupStart);
                return;
            }
            if (sample)
                restAt = stats::Now();   // the batch tests are counted apart
        }

        // PassTrace: a group drawn for the first time (no vertex buffer yet, or freed since) has its buffers and batches timed.
        const bool fresh = trace::On() && !group->m_vertsBlock;
        const uint64_t freshStart = fresh ? trace::Now() : 0;
        stock::CMapObjGroup_AllocVB(group, nullptr);
        const uint64_t freshAllocated = fresh ? trace::Now() : 0;
        rest(stats::Rest::kAllocVB);
        stock::CMapObjGroup_SetIndexVB(group, nullptr);
        rest(stats::Rest::kIndexVB);
        stock::CMapObjGroup_SetVertexVB(group, nullptr);
        rest(stats::Rest::kVertexVB);
        if (fresh) {
            const uint64_t filled = trace::Now() - freshAllocated;
            trace::Add(trace::Part::kAllocVB, freshAllocated - freshStart);
            trace::Add(trace::Part::kBuffersSet, filled);
            if (::wxl_modern_wmo::lod::g_drawLevel)
                trace::Add(trace::Part::kLevelBuffers, filled);
        }
        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        rest(stats::Rest::kPush);

        stock::s_fogMode = -1;
        stock::CMapObj_s_lightingMode = -1;
        stock::s_lastSidnColor = 0xFFFFFFFF;
        stock::s_shadowInterior = -1;

        if (!stock::CShaderEffect_s_enableShaders) {
            GxRsSet(GxRs_ColorMaterial, static_cast<int32_t>(2));
        }

        int32_t fogMode = 2 - (stock::s_curGroupIsInterior != 0);
        CGxTex* defaultTex = nullptr;

        if (stock::CMap_s_isStreamingMode) {
            defaultTex = stock::TextureGetGxTex(stock::CWorldScene_s_defaultTexture, 1, nullptr);
        }

        // The batches lying on another's surface (a decal over a floor): drawn with a depth bias, found from the geometry once.
        const ::wxl_modern_wmo::native::Switches& switches = ::wxl_modern_wmo::native::g_switches;
        const uint8_t* decals = switches.decalBias > 0.0f ? ::wxl_modern_wmo::draw::DecalFlags(self, group) : nullptr;
        rest(stats::Rest::kDecals);
        bool slopeSet = false;
        uint32_t draws = 0;

        // A newer root's blended batches drawn after the group's others, without writing depth (draw/BlendOrder.hpp).
        const ::wxl_modern_wmo::bind::RootSide* side = ::wxl_modern_wmo::bind::SideOf(self);
        ::wxl_modern_wmo::draw::blend::Later later(side && side->textureIds);
        rest(stats::Rest::kLookups);   // the group's states, the root's side and the blended list

        // The device's draw of a batch (its slot 42): counted and timed on a measured frame.
        bool drawingLater = false;
        ::wxl_modern_wmo::draw::green::Batch greenBatch;   // the batch in progress, for the green placeholder's watch
        greenBatch.root = self, greenBatch.group = group;
        auto issue = [&](CGxBatch& gxBatch, uint32_t i) {
            greenBatch.transition = i < static_cast<uint32_t>(group->m_transparencyBatchesCount);
            greenBatch.sample = sample;
            const uint64_t greenStart = sample ? stats::Now() : 0;
            ::wxl_modern_wmo::draw::green::BeforeDraw(greenBatch);
            uint64_t t = 0;
            if (sample) {
                stats::AddGreen(stats::Now() - greenStart);
                stats::BeforeDraw(i < static_cast<uint32_t>(group->m_transparencyBatchesCount) ? stats::Place::kTransition
                                  : drawingLater ? stats::Place::kBlendedLast : stats::Place::kOpaque);
                t = stats::Now();
            }
            const uint32_t pending = fresh ? trace::PendingTextures() : 0;
            const uint64_t freshDraw = fresh ? trace::Now() : 0;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &gxBatch, 1); }(stock::g_theGxDevicePtr);
            if (fresh) {
                const uint64_t ticks = trace::Now() - freshDraw;
                trace::Add(trace::Part::kFreshDraw, ticks);
                if (pending)
                    trace::Add(trace::Part::kFreshPending, ticks);
            }
            if (sample)
                stats::AfterDraw(stats::Now() - t);
            ++draws;
        };
        auto drawBatch = [&](uint32_t i, SMOBatch& batch) {
            const uint32_t materialIndex = BatchMaterial(batch, self);
            SMOMaterial& material = self->m_materialList[materialIndex];
            greenBatch.material = materialIndex, greenBatch.clientShader = material.m_shader, greenBatch.texture1 = material.m_texture1;
            greenBatch.fileShader = side && side->savedMaterials && materialIndex < side->materialCount ? side->materials[materialIndex].shader
                                                                                                      : material.m_shader;
            greenBatch.client = &material;
            CTexture* texture = SMOMaterial_Textures(&(material))[0];
            CGxTex* gxTex0 = stock::TextureGetGxTex(texture, 0, nullptr);

            if (!gxTex0) {
                if (!defaultTex) {
                    if (sample)
                        stats::LeftOut(stats::Left::kNoTexture);
                    return;
                }

                gxTex0 = defaultTex;
            }

            CGxTex* gxTex1 = nullptr;

            if (SMOMaterial_Textures(&(material))[1]) {
                gxTex1 = stock::TextureGetGxTex(SMOMaterial_Textures(&(material))[1], 0, nullptr);

                if (!gxTex1) {
                    if (!defaultTex) {
                        if (sample)
                            stats::LeftOut(stats::Left::kNoTexture);
                        return;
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
            CShaderEffect* effect = stock::CMapObj_s_unifiedShaders[shader];
            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex0);
            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture1, gxTex1);
            stock::CShaderEffect_SetCurrent(effect, nullptr);

            if (decals || slopeSet) {
                const bool decal = decals && decals[i];
                reinterpret_cast<::wxl::offsets::GxRsSet_763C70Fn>(::wxl::offsets::GxRsSet_763C70)(GxRs_PolygonOffset, decal ? switches.decalBias : 0.0f);
                if (decal != slopeSet && switches.decalSlope > 0.0f) {
                    ::wxl_modern_wmo::draw::gx::SlopeScaleDepthBias(decal ? -switches.decalSlope : 0.0f);
                    slopeSet = decal;
                }
            }

            if (i >= group->m_transparencyBatchesCount) {
                if (group->m_flags & 0x48) {
                    stock::CMapObjGroup_SetLighting(group, (material.m_flags & 0x1) == 0);
                    if (stock::s_shadowInterior) {
                        stock::s_shadowInterior = 0;
                        stock::CShadowCache_SetShadowMapGenericInterior(0);
                        stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue();
                    }

                    stock::SetShaderFogFromDayNight(2);
                } else {
                    if (material.m_flags & 0x20) {
                        stock::CMapObjGroup_SetLighting(group, 2);
                    } else {
                        stock::CMapObjGroup_SetLighting(group, 3);
                    }

                    if (stock::s_shadowInterior != 1) {
                        stock::s_shadowInterior = 1;
                        stock::CShadowCache_SetShadowMapGenericInterior(1);
                        stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
                    }

                    SetShaderFogFromDayNight(fogMode);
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
                issue(draw, i);
                return;
            }

            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? fogMode : 0);
            if (stock::s_shadowInterior) {
                stock::s_shadowInterior = 0;
                stock::CShadowCache_SetShadowMapGenericInterior(0);
                stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue();
            }

            if (stock::CShaderEffect_s_enableShaders) {
                stock::CMapObjGroup_SetLighting(group, (material.m_flags & 0x1) ? 0 : ((material.m_flags & 0x20) != 0) + 1);
                stock::SetShaderFogFromDayNight(~material.m_flags & 0x2);
                GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(9));
                stock::CShaderEffect_SetAlphaRefDefault();
                stock::CMapObj_SelectWorldShaders();
                CGxBatch draw;
                draw.m_primType = GxPrim_Triangles;
                draw.m_start = batch.m_indexStart;
                draw.m_count = batch.m_indexCount;
                draw.m_minIndex = batch.m_vertexStart;
                draw.m_maxIndex = batch.m_vertexEnd;
                issue(draw, i);

                stock::CMapObjGroup_SetLighting(group, 3);
                stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? fogMode : 0);
                if (stock::s_shadowInterior != 1) {
                    stock::s_shadowInterior = 1;
                    stock::CShadowCache_SetShadowMapGenericInterior(1);
                    stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
                }

                GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(7));
                stock::CShaderEffect_SetAlphaRefDefault();
                stock::CMapObj_SelectWorldShaders();
                CGxBatch draw2;
                draw2.m_primType = GxPrim_Triangles;
                draw2.m_start = batch.m_indexStart;
                draw2.m_count = batch.m_indexCount;
                draw2.m_minIndex = batch.m_vertexStart;
                draw2.m_maxIndex = batch.m_vertexEnd;
                issue(draw2, i);
                return;
            }

            GxRsSet(GxRs_ColorMaterial, static_cast<int32_t>(0));
            stock::CMapObjGroup_SetTransparencyVB(group, nullptr);
            stock::CMapObjGroup_SetLighting(group, (material.m_flags & 0x1) ? 0 : ((material.m_flags & 0x20) != 0) + 1);
            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) ? 0 : 6);
            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(9));
            stock::CShaderEffect_SetAlphaRefDefault();
            CGxBatch draw;
            draw.m_primType = GxPrim_Triangles;
            draw.m_start = batch.m_indexStart;
            draw.m_count = batch.m_indexCount;
            draw.m_minIndex = batch.m_vertexStart;
            draw.m_maxIndex = batch.m_vertexEnd;
            issue(draw, i);

            stock::CMapObjGroup_SetLighting(group, 3);
            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) ? 0 : (fogMode | 4));
            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(7));
            stock::CShaderEffect_SetAlphaRefDefault();
            CGxBatch draw2;
            draw2.m_primType = GxPrim_Triangles;
            draw2.m_start = batch.m_indexStart;
            draw2.m_count = batch.m_indexCount;
            draw2.m_minIndex = batch.m_vertexStart;
            draw2.m_maxIndex = batch.m_vertexEnd;
            issue(draw2, i);

            stock::CMapObjGroup_SetVertexVB(group, nullptr);
            stock::CMapObjGroup_SetLighting(group, 0);
            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? fogMode : 0);
            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(10));
            stock::CShaderEffect_SetAlphaRefDefault();
            CGxBatch draw3;
            draw3.m_primType = GxPrim_Triangles;
            draw3.m_start = batch.m_indexStart;
            draw3.m_count = batch.m_indexCount;
            draw3.m_minIndex = batch.m_vertexStart;
            draw3.m_maxIndex = batch.m_vertexEnd;
            issue(draw3, i);

            stock::GxRsSet(GxRs_ColorMaterial, static_cast<int32_t>(2));
        };

        const uint64_t freshBatches = fresh ? trace::Now() : 0;
        const uint32_t listed = skipEmpty ? static_cast<uint32_t>(toDraw.size()) : static_cast<uint32_t>(group->m_batchListCount);
        for (uint32_t k = 0; k < listed; ++k) {
            const uint32_t i = skipEmpty ? toDraw[k] : k;
            if (!skipEmpty && !leftToDraw(i))
                continue;
            SMOBatch& batch = group->m_batchList[i];

            if (i >= static_cast<uint32_t>(group->m_transparencyBatchesCount) &&
                later.Defer(i, self->m_materialList[BatchMaterial(batch, self)].m_blendMode)) {
                continue;
            }

            const uint64_t batchStart = sample ? stats::Now() : 0;
            drawBatch(i, batch);
            if (sample)
                stats::AddBatch(stats::Now() - batchStart);
        }

        if (later.Count()) {
            GxRsSet(GxRs_DepthWrite, 0);
            drawingLater = true;
            for (uint32_t k = 0; k < later.Count(); ++k) {
                const uint64_t batchStart = sample ? stats::Now() : 0;
                drawBatch(later.At(k), group->m_batchList[later.At(k)]);
                if (sample)
                    stats::AddBatch(stats::Now() - batchStart);
            }
            ::wxl_modern_wmo::bind::GetCounts().blendedLast += later.Count();
        }

        if (fresh)
            trace::Add(trace::Part::kFreshBatches, trace::Now() - freshBatches);
        if (slopeSet)
            ::wxl_modern_wmo::draw::gx::SlopeScaleDepthBias(0.0f);
        const uint64_t popAt = sample ? stats::Now() : 0;
        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
        if (sample)
            stats::AddRest(stats::Rest::kPop, stats::Now() - popAt);
        ::wxl_modern_wmo::draw::NoteGroupDraws(draws, false);
        if (sample)
            stats::GroupEnd(stats::Now() - groupStart);
    }
}
