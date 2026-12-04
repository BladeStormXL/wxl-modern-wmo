// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UnifiedRender: a batch's material by its wide id where a newer file keeps it there, the batches of a newer
// shader drawn by its stock family (CreateMaterial).

// baseline: gen/CMapObj_UnifiedRender.gen.cpp 0x21803e42ed85d5b4

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "native/UnifiedRenderBatch.hpp"
#include "native/UnifiedRenderStock.hpp"
#include "bind/Batches.hpp"
#include "bind/RootSide.hpp"
#include "draw/BatchCull.hpp"
#include "draw/BlendOrder.hpp"
#include "draw/Config.hpp"
#include "draw/DecalCache.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/DrawStats.hpp"
#include "draw/Gx.hpp"
#include "draw/PassTrace.hpp"
#include "lod/Draw.hpp"
#include "lod/Fade.hpp"

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;
    using namespace unified;

    // CMapObj::UnifiedRender (wxl::offsets::CMapObj::UnifiedRender, thiscall).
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
        const ::ModernWmoDrawSettings* live = ::wxl_modern_wmo::draw::Live();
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
        const ::wxl_modern_wmo::draw::Config& config = ::wxl_modern_wmo::draw::g_config;
        const uint8_t* decals = config.decalBias > 0.0f ? ::wxl_modern_wmo::draw::DecalFlags(self, group) : nullptr;
        rest(stats::Rest::kDecals);

        // A newer root's blended batches drawn after the group's others, without writing depth (draw/BlendOrder.hpp).
        const ::wxl_modern_wmo::bind::RootSide* side = ::wxl_modern_wmo::bind::SideOf(self);
        ::wxl_modern_wmo::draw::blend::Later later(side && side->textureIds);
        rest(stats::Rest::kLookups);   // the group's states, the root's side and the blended list

        // The batches' draw: the group's state its batches share, and the draw of one batch (UnifiedRenderBatch.cpp).
        GroupDraw batches(self, group, side, sample, fresh, decals, fogMode, defaultTex);

        const uint64_t freshBatches = fresh ? trace::Now() : 0;
        const uint32_t listed = skipEmpty ? static_cast<uint32_t>(toDraw.size()) : static_cast<uint32_t>(group->m_batchListCount);
        for (uint32_t k = 0; k < listed; ++k) {
            const uint32_t i = skipEmpty ? toDraw[k] : k;
            if (!skipEmpty && !leftToDraw(i))
                continue;
            SMOBatch& batch = group->m_batchList[i];

            if (i >= static_cast<uint32_t>(group->m_transparencyBatchesCount) &&
                later.Defer(i, self->m_materialList[bind::BatchMaterial(batch, self)].m_blendMode)) {
                continue;
            }

            const uint64_t batchStart = sample ? stats::Now() : 0;
            batches.DrawBatch(i, batch);
            if (sample)
                stats::AddBatch(stats::Now() - batchStart);
        }

        if (later.Count()) {
            GxRsSet(GxRs_DepthWrite, 0);
            batches.drawingLater = true;
            for (uint32_t k = 0; k < later.Count(); ++k) {
                const uint64_t batchStart = sample ? stats::Now() : 0;
                batches.DrawBatch(later.At(k), group->m_batchList[later.At(k)]);
                if (sample)
                    stats::AddBatch(stats::Now() - batchStart);
            }
        }

        batches.End();
        if (fresh)
            trace::Add(trace::Part::kFreshBatches, trace::Now() - freshBatches);
        if (batches.slopeSet)
            ::wxl_modern_wmo::draw::gx::SlopeScaleDepthBias(0.0f);
        const uint64_t popAt = sample ? stats::Now() : 0;
        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
        if (sample)
            stats::AddRest(stats::Rest::kPop, stats::Now() - popAt);
        ::wxl_modern_wmo::draw::NoteGroupDraws(batches.draws, false);
        if (sample)
            stats::GroupEnd(stats::Now() - groupStart);
    }
}
