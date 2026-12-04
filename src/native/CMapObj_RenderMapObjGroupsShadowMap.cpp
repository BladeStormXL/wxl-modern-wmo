// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderMapObjGroupsShadowMap: a batch's material by its wide id where a newer file keeps it there, and
// (ShadowMerge) a group's batches that cut no texel and follow each other in the index buffer drawn as one.

// baseline: gen/CMapObj_RenderMapObjGroupsShadowMap.gen.cpp 0xa5ceb9963ca5e6d4

#include "draw/ShadowMerge.hpp"
#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "bind/Batches.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <new>
#include <typeinfo>
#include "wxl/offsets/CFrustum.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldMath.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/O.hpp"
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
            inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
            inline const auto op_mul_004C1F00 = reinterpret_cast<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C1F00);
            inline const auto CWorldMath_TransformAABox = reinterpret_cast<void(__cdecl*)(C44Matrix &, CAaBox &, CAaBox &)>(::wxl::offsets::CWorldMath::TransformAABox_7F9430);
            inline const auto CFrustum_Cull = reinterpret_cast<uint32_t(__fastcall*)(CFrustum*, void*, const CAaBox &)>(::wxl::offsets::CFrustum::Cull);
            inline const auto CMapObjGroup_AllocVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::AllocVB);
            inline const auto CMapObjGroup_SetIndexVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::SetIndexVB);
            inline const auto CMapObjGroup_SetVertexVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::SetVertexVB);
            inline const auto CShaderEffect_UpdateWorldViewMatrix = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CShaderEffect::UpdateWorldViewMatrix);
            inline const auto CShaderEffect_SetAlphaRef = reinterpret_cast<void(__cdecl*)(float)>(::wxl::offsets::CShaderEffect::SetAlphaRef);
            inline const auto CShaderEffect_SetDefaultShaders = reinterpret_cast<void(__cdecl*)(uint32_t)>(::wxl::offsets::CShaderEffect::SetDefaultShaders);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // C44Matrix::operator=, inlined in Wow.exe: a function of its own here.
    static C44Matrix & __cdecl C44Matrix_op_set(C44Matrix* self, const C44Matrix & m)
    {
        self->a0 = m.a0;
        self->a1 = m.a1;
        self->a2 = m.a2;
        self->a3 = m.a3;
        self->b0 = m.b0;
        self->b1 = m.b1;
        self->b2 = m.b2;
        self->b3 = m.b3;
        self->c0 = m.c0;
        self->c1 = m.c1;
        self->c2 = m.c2;
        self->c3 = m.c3;
        self->d0 = m.d0;
        self->d1 = m.d1;
        self->d2 = m.d2;
        self->d3 = m.d3;
        return *self;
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
        // The shadow draws of the map object groups drawn batch by batch, before and after the merge, logged each minute.
        uint64_t g_batchesDrawn = 0;
        uint64_t g_drawsMade    = 0;
        uint64_t g_groupsDrawn  = 0;
        uint64_t g_oneDrawGroups = 0; ///< the client's own one-draw groups (all their batches cut no texel)
        uint64_t g_logAt        = 0;

        void LogMerge()
        {
            const uint64_t now = GetTickCount64();
            if (!g_logAt) g_logAt = now + 60000;
            if (now < g_logAt) return;
            g_logAt = now + 60000;
            if (!g_batchesDrawn && !g_oneDrawGroups) return;
            wxl::Log::Info("shadow merge: map object groups drawn batch by batch into the shadow maps in the last minute: {} "
                           "groups, {} batch draws made as {} ({:.0f}% fewer: batches that cut no texel and follow each "
                           "other in the index buffer drawn as one); {} groups drawn in one draw by the client itself",
                           g_groupsDrawn, g_batchesDrawn, g_drawsMade,
                           g_batchesDrawn ? 100.0 * double(g_batchesDrawn - g_drawsMade) / double(g_batchesDrawn) : 0.0,
                           g_oneDrawGroups);
            g_batchesDrawn = g_drawsMade = g_groupsDrawn = g_oneDrawGroups = 0;
        }
    }

    // CMapObj::RenderMapObjGroupsShadowMap (wxl::offsets::CMapObj::RenderMapObjGroupsShadowMap, cdecl).
    void __cdecl CMapObj_RenderMapObjGroupsShadowMap(void * groups, uint32_t count, void * groupData, const C44Matrix & translation, CFrustum & frustum)
    {
        CAaBox box;
        box.b.x = 0.0f;
        box.b.y = 0.0f;
        box.b.z = 0.0f;
        box.t.x = 0.0f;
        box.t.y = 0.0f;
        box.t.z = 0.0f;
        LogMerge();
        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        float constants[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        CMapObjGroup** groupList = static_cast<CMapObjGroup**>(groups);
        C44Matrix** matrices = static_cast<C44Matrix**>(groupData);

        for (uint32_t i = 0; i < count; i++) {
            C44Matrix* matrix = matrices[i];
            CMapObjGroup* group = groupList[i];
            CMapObj* mapObj = group->m_parent;
            C44Matrix world = [&] { C44Matrix wxl_r; stock::op_mul_004C1F00(&wxl_r, *matrix, translation); return wxl_r; }();
            CGxMatrixStack& stack = stock::g_theGxDevicePtr->m_xforms[GxXform_World];
            stack.m_dirty = 1;
            stack.m_flags[stack.m_level] &= ~F_Identity;
            C44Matrix_op_set(&(stack.m_mtx[stack.m_level]), world);
            stock::CWorldMath_TransformAABox(*matrix, group->m_bbox, box);

            if (!group->m_batchListCount || !stock::CFrustum_Cull(&(frustum), nullptr, box)) {
                continue;
            }

            group->m_timer = 0.0f;
            stock::CMapObjGroup_AllocVB(group, nullptr);
            stock::CMapObjGroup_SetIndexVB(group, nullptr);
            stock::CMapObjGroup_SetVertexVB(group, nullptr);
            stock::CShaderEffect_UpdateWorldViewMatrix();

            if (group->m_unkLoadedFlag & 0x4) {
                ++g_oneDrawGroups;
                stock::CShaderEffect_SetAlphaRef(0.0f);
                stock::CShaderEffect_SetDefaultShaders(0);
                GxRsSet(GxRs_Texture0, 0);
                constants[3] = 0.0f;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[70])(wxl_o, nullptr, GxSh_Pixel, 2, constants, 1); }(stock::g_theGxDevicePtr);
                CGxBatch batch;
                batch.m_primType = GxPrim_Triangles;
                batch.m_start = group->m_indexMin;
                batch.m_count = group->m_indexMax - group->m_indexMin + 1;
                batch.m_minIndex = group->m_vertexMin;
                batch.m_maxIndex = group->m_vertexMax;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
                continue;
            }

            stock::CShaderEffect_SetAlphaRef(0.87843138f);
            stock::CShaderEffect_SetDefaultShaders(0);

            // A run is drawn with its first batch's texture. The batches that cut no texel draw with an alpha
            // reference of 0, which keeps every texel whatever the texture holds: the client's own one-draw path for a
            // group of such batches binds no texture at all.
            const auto drawRun = [&](const draw::ShadowRun& run, CGxTex* gxTex) {
                stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex);
                constants[3] = run.cuts ? 0.87843138f : 0.0f;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[70])(wxl_o, nullptr, GxSh_Pixel, 2, constants, 1); }(stock::g_theGxDevicePtr);
                CGxBatch batch;
                batch.m_primType = GxPrim_Triangles;
                batch.m_start = run.start;
                batch.m_count = run.count;
                batch.m_minIndex = run.minVertex;
                batch.m_maxIndex = run.maxVertex;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
                g_batchesDrawn += run.batches;
                ++g_drawsMade;
            };

            ++g_groupsDrawn;
            draw::ShadowRuns runs(true);
            draw::ShadowRun done{};
            CGxTex* runTex = nullptr;

            for (int32_t j = 0; j < group->m_batchListCount; j++) {
                SMOBatch& smoBatch = group->m_batchList[j];
                SMOMaterial& material = mapObj->m_materialList[bind::BatchMaterial(smoBatch, mapObj)];
                CGxTex* gxTex = stock::TextureGetGxTex(SMOMaterial_Textures(&(material))[0], 0, nullptr);

                // A batch whose texture is not there yet is left out, as by the client; its gap ends the run.
                if (!gxTex) {
                    continue;
                }

                const draw::ShadowBatch shadow{ smoBatch.m_indexStart, smoBatch.m_indexCount, smoBatch.m_vertexStart,
                                                smoBatch.m_vertexEnd, material.m_blendMode == 1 };
                switch (runs.Add(static_cast<uint32_t>(j), shadow, done)) {
                case draw::Step::Joined:
                    break;
                case draw::Step::Closed:
                    drawRun(done, runTex);
                    runTex = gxTex;
                    break;
                case draw::Step::Started:
                    runTex = gxTex;
                    break;
                }
            }

            if (runs.Finish(done)) drawRun(done, runTex);
        }

        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
    }
}
