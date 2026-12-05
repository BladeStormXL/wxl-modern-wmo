// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderMapObjGroupsShadowMap replaced whole: the depth of a list of map object groups drawn into a shadow map.
// For each group the device's world matrix is set (the group's matrix times the translation given) and the group's box
// tested in the frustum given; a visible group with batches has its buffers set and is drawn, in one untextured draw
// when all its batches are opaque, else batch by batch with its first texture and an alpha threshold of 224/255 for
// the alpha-keyed ones. Ours: the wide batch material; consecutive batches in the index buffer that cut no texel drawn
// as one (draw/ShadowMerge.hpp); that merge's line in the log once a minute.

#include "bind/Batches.hpp"
#include "client/Types.hpp"
#include "draw/Gx.hpp"
#include "draw/ShadowMerge.hpp"
#include "native/Natives.hpp"
#include "native/UnifiedRenderStock.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CFrustum.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldMath.hpp"
#include "wxl/offsets/free/O.hpp"

#include <windows.h>

#include <bit>
#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        using calls::At;

        /// The alpha threshold of an alpha-keyed batch, 224/255.
        constexpr float kAlphaKeyRef = std::bit_cast<float>(0x3F60E0E1u);
        /// The pixel register of the shadow pass's constants (1, 0, 0, the alpha threshold).
        constexpr uint32_t kConstantsRegister = 2;
        /// A group all of whose batches are opaque (CMapObjGroup::m_unkLoadedFlag).
        constexpr uint32_t kAllOpaque = 0x4;
        /// The blend mode of an alpha-keyed batch: its texture cuts texels.
        constexpr uint32_t kAlphaKey = 1;
        /// CFrustum::Cull's answer for a box wholly outside.
        constexpr int32_t kOutside = 0;
        constexpr uint64_t kMinute = 60000;

        bool g_merge = true;

        // The minute's counters.
        uint64_t g_groups = 0;         // groups drawn batch by batch
        uint64_t g_batches = 0;        // batches drawn
        uint64_t g_draws = 0;          // draws made for them
        uint64_t g_opaqueGroups = 0;   // groups drawn in one draw by the client's own rule
        uint64_t g_logAt = 0;

        void LogMinute()
        {
            const uint64_t now = GetTickCount64();
            if (!g_logAt)
                g_logAt = now + kMinute;
            if (now < g_logAt)
                return;
            g_logAt += kMinute;
            if (g_batches || g_opaqueGroups)
            {
                const uint64_t fewer = g_batches ? (100 * (g_batches - g_draws) + g_batches / 2) / g_batches : 0;
                wxl::Log::Info("shadow merge: map object groups drawn batch by batch into the shadow maps in the last minute: {} groups, "
                               "{} batch draws made as {} ({}% fewer: batches that cut no texel and follow each other in the index "
                               "buffer drawn as one); {} groups drawn in one draw by the client itself",
                               g_groups, g_batches, g_draws, fewer, g_opaqueGroups);
            }
            g_groups = g_batches = g_draws = g_opaqueGroups = 0;
        }

        void PixelConstants(float alphaRef)
        {
            const float row[4] = {1.0f, 0.0f, 0.0f, alphaRef};
            draw::gx::PixelConstants(kConstantsRegister, row, 1);
        }

        /// The device's world matrix: the group's times the translation, copied bit for bit.
        void SetWorld(const C44Matrix* groupMatrix, const C44Matrix& translation)
        {
            C44Matrix product;
            At<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix*, const C44Matrix*)>(off::operator_mul_4C1F00)(&product, groupMatrix,
                                                                                                                &translation);
            CGxMatrixStack& world = calls::Device()->m_xforms[GxXform_World];
            world.m_dirty = 1;
            world.m_flags[world.m_level] &= ~static_cast<uint32_t>(F_Identity);
            std::memcpy(&world.m_mtx[world.m_level], &product, sizeof product);
        }

        void DrawRun(const draw::ShadowRun& run, CGxTex* texture)
        {
            calls::RsSet(GxRs_Texture0, texture);
            PixelConstants(run.cuts ? kAlphaKeyRef : 0.0f);
            calls::DrawBatch(calls::Triangles(run.start, run.count, run.minVertex, run.maxVertex));
            g_batches += run.batches;
            ++g_draws;
        }

        /// A group of opaque batches: one untextured draw of its whole index range.
        void DrawOpaque(const CMapObjGroup* group)
        {
            At<void(__cdecl*)(float)>(off::CShaderEffect::SetAlphaRef)(0.0f);
            At<void(__cdecl*)(uint32_t)>(off::CShaderEffect::SetDefaultShaders)(0);
            calls::SetState(GxRs_Texture0, 0);
            PixelConstants(0.0f);
            // The count wraps as the client's does when the range is reversed.
            calls::DrawBatch(calls::Triangles(group->m_indexMin, group->m_indexMax - group->m_indexMin + 1, group->m_vertexMin,
                                              group->m_vertexMax));
            ++g_opaqueGroups;
        }

        /// Another group: batch by batch with its first texture, consecutive ones that cut no texel as one draw.
        void DrawBatches(const CMapObjGroup* group)
        {
            At<void(__cdecl*)(float)>(off::CShaderEffect::SetAlphaRef)(kAlphaKeyRef);
            At<void(__cdecl*)(uint32_t)>(off::CShaderEffect::SetDefaultShaders)(0);
            ++g_groups;
            const CMapObj* root = group->m_parent;
            const uint32_t count = group->m_batchListCount > 0 ? static_cast<uint32_t>(group->m_batchListCount) : 0u;
            draw::ShadowRuns runs(g_merge);
            draw::ShadowRun done{};
            CGxTex* runTexture = nullptr;
            for (uint32_t i = 0; i < count; ++i)
            {
                const SMOBatch& batch = group->m_batchList[i];
                const SMOMaterial& material = root->m_materialList[bind::BatchMaterial(batch, root)];
                CGxTex* const texture =
                    calls::TextureGetGxTex(reinterpret_cast<CTexture*>(static_cast<uintptr_t>(material.m_runTimeData[2])), 0);
                if (!texture)
                    continue;
                const draw::ShadowBatch shadowBatch{batch.m_indexStart, batch.m_indexCount, batch.m_vertexStart, batch.m_vertexEnd,
                                                    material.m_blendMode == kAlphaKey};
                switch (runs.Add(i, shadowBatch, done))
                {
                case draw::Step::Joined:
                    break;
                case draw::Step::Closed:
                    DrawRun(done, runTexture);
                    runTexture = texture;
                    break;
                case draw::Step::Started:
                    runTexture = texture;
                    break;
                }
            }
            if (runs.Finish(done))
                DrawRun(done, runTexture);
        }
    }

    void shadow::SetMerge(bool merge) { g_merge = merge; }

    // CMapObj::RenderMapObjGroupsShadowMap (wxl::offsets::CMapObj::RenderMapObjGroupsShadowMap, cdecl).
    void __cdecl CMapObj_RenderMapObjGroupsShadowMap(void* groups, uint32_t count, void* groupData, const C44Matrix& translation,
                                                     CFrustum& frustum)
    {
        LogMinute();
        calls::RsPush();
        CMapObjGroup* const* const list = static_cast<CMapObjGroup* const*>(groups);
        const C44Matrix* const* const matrices = static_cast<const C44Matrix* const*>(groupData);
        for (uint32_t i = 0; i < count; ++i)
        {
            CMapObjGroup* const group = list[i];
            const C44Matrix* const groupMatrix = matrices[i];
            SetWorld(groupMatrix, translation);
            CAaBox box;
            At<void(__cdecl*)(const C44Matrix*, const CAaBox*, CAaBox*)>(off::CWorldMath::TransformAABox_7F9430)(groupMatrix, &group->m_bbox,
                                                                                                                 &box);
            if (group->m_batchListCount == 0)
                continue;
            if (At<int32_t(__fastcall*)(CFrustum*, void*, const CAaBox*)>(off::CFrustum::Cull)(&frustum, nullptr, &box) == kOutside)
                continue;
            group->m_timer = 0.0f;
            calls::AllocVB(group);
            calls::SetIndexVB(group);
            calls::SetVertexVB(group);
            At<void(__cdecl*)()>(off::CShaderEffect::UpdateWorldViewMatrix)();
            if (group->m_unkLoadedFlag & kAllOpaque)
                DrawOpaque(group);
            else
                DrawBatches(group);
        }
        calls::RsPop();
    }
}
