// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UnifiedRender replaced whole: the colour pass of a group of a unified map object root. The group's timer is
// set back, its buffers set, its render states framed by a push and a pop of the device, the client's fog, lighting,
// emissive and shadow caches reset, then each batch not yet drawn this frame and inside the view is marked drawn and
// drawn by its material (UnifiedRenderBatch.hpp). Ours: the wide batch material, the batches without a box tested by
// the box of their vertices, a group with no batch left to draw given back before its buffers (SkipEmptyGroups), a newer
// root's blended batches drawn last without writing depth, the decals' bias, our programs, statistics and trace.

#include "bind/Batches.hpp"
#include "bind/RootSide.hpp"
#include "client/Types.hpp"
#include "draw/BatchCull.hpp"
#include "draw/BlendOrder.hpp"
#include "draw/Config.hpp"
#include "draw/DecalCache.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/DrawStats.hpp"
#include "draw/PassTrace.hpp"
#include "lod/Draw.hpp"
#include "lod/Fade.hpp"
#include "native/Natives.hpp"
#include "native/UnifiedRenderBatch.hpp"
#include "native/UnifiedRenderStock.hpp"

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace stats = ::wxl_modern_wmo::draw::stats;
        namespace trace = ::wxl_modern_wmo::draw::trace;

        /// A batch's marks of a draw this frame (SMOBatch::m_flags), and the bits a new frame keeps.
        constexpr uint8_t kDrawnMarks = 0xF0;
        constexpr uint8_t kFileFlags = 0x0F;
        /// A batch without a box of its own (its wide material where the box was).
        constexpr uint8_t kNoBox = 0x2;

        /// The interior and exterior fog modes of a group.
        constexpr int32_t kInteriorFog = 1;
        constexpr int32_t kExteriorFog = 2;

        /// A part of the group's draw timed for the statistics on a measured frame.
        class Timer
        {
        public:
            explicit Timer(bool on) : m_at(on ? stats::Now() : 0), m_on(on) {}
            uint64_t Took() const { return m_on ? stats::Now() - m_at : 0; }

        private:
            uint64_t m_at;
            bool m_on;
        };

        /// The batch tests of one group's draw.
        struct Tests
        {
            CMapObjGroup* group;
            const draw::batchbox::Box* boxes;
            bool firstDraw;   // index 0: the batches' marks of earlier frames are cleared
            bool sample;

            /// Whether batch `i` is to be drawn: not drawn already and inside the view; marked drawn when it is.
            bool Accept(uint32_t i) const
            {
                SMOBatch& batch = group->m_batchList[i];
                if (firstDraw)
                    batch.m_flags = static_cast<uint8_t>(batch.m_flags & kFileFlags);
                if (batch.m_flags & kDrawnMarks)
                {
                    if (sample)
                        stats::LeftOut(stats::Left::kDrawnAlready);
                    return false;
                }
                const bool transition = i < uint32_t{group->m_transparencyBatchesCount};
                const uint32_t draws = transition ? (calls::ShadersOn() ? 2u : 3u) : 1u;
                const Timer timer(sample);
                const bool culled = draw::CullBatch(batch, boxes, i, draws);
                if (sample)
                    stats::AddCull(timer.Took());
                if (culled)
                {
                    if (sample)
                        stats::LeftOut((batch.m_flags & kNoBox) && boxes ? stats::Left::kOurBox : stats::Left::kClientBox);
                    return false;
                }
                batch.m_flags = static_cast<uint8_t>(batch.m_flags | kDrawnMarks);
                return true;
            }
        };

        /// The batches accepted by the tests made before the buffers (SkipEmptyGroups), by index; kept between calls.
        std::vector<uint8_t> g_accepted;
    }

    // CMapObj::UnifiedRender (wxl::offsets::CMapObj::UnifiedRender, thiscall).
    void __fastcall CMapObj_UnifiedRender(CMapObj* self, void* edx, CMapObjGroup* group, uint32_t index)
    {
        (void)edx;
        group->m_timer = 0.0f;
        const bool sample = stats::Sampling();
        const Timer whole(sample);
        if (sample)
            stats::GroupBegin(group, lod::fade::CurrentRole() != lod::fade::Role::kNone);

        const Timer boxesTimer(sample);
        const draw::batchbox::Box* const boxes = draw::BatchBoxes(group);
        if (sample)
            stats::AddRest(stats::Rest::kBoxes, boxesTimer.Took());

        // A negative count is outside the contract: no batch.
        const uint32_t count = group->m_batchListCount > 0 ? static_cast<uint32_t>(group->m_batchListCount) : 0u;
        const Tests tests{group, boxes, index == 0, sample};

        // SkipEmptyGroups: every batch tested first, the group given back when none is left to draw.
        const ModernWmoDrawSettings* live = draw::Live();
        const bool testFirst = live && live->SkipEmptyGroups;
        if (testFirst)
        {
            g_accepted.assign(count, 0);
            bool any = false;
            for (uint32_t i = 0; i < count; ++i)
            {
                g_accepted[i] = tests.Accept(i) ? 1 : 0;
                any = any || g_accepted[i];
            }
            if (!any)
            {
                draw::NoteGroupDraws(0, true);
                if (sample)
                    stats::GroupEnd(whole.Took());
                return;
            }
        }

        // The buffers (a group drawn for the first time is traced apart) and the device's states saved.
        const bool fresh = trace::On() && group->m_vertsBlock == nullptr;
        const uint64_t allocAt = fresh ? trace::Now() : 0;
        Timer part(sample);
        calls::AllocVB(group);
        if (sample)
            stats::AddRest(stats::Rest::kAllocVB, part.Took());
        const uint64_t buffersAt = fresh ? trace::Now() : 0;
        if (fresh)
            trace::Add(trace::Part::kAllocVB, buffersAt - allocAt);
        part = Timer(sample);
        calls::SetIndexVB(group);
        if (sample)
            stats::AddRest(stats::Rest::kIndexVB, part.Took());
        part = Timer(sample);
        calls::SetVertexVB(group);
        if (sample)
            stats::AddRest(stats::Rest::kVertexVB, part.Took());
        if (fresh)
        {
            const uint64_t took = trace::Now() - buffersAt;
            trace::Add(trace::Part::kBuffersSet, took);
            if (lod::g_drawLevel != 0)
                trace::Add(trace::Part::kLevelBuffers, took);
        }
        part = Timer(sample);
        calls::RsPush();
        if (sample)
            stats::AddRest(stats::Rest::kPush, part.Took());

        // The client's caches of the group's states.
        part = Timer(sample);
        calls::FogMode() = -1;
        calls::LightingMode() = -1;
        calls::LastSidnColor() = 0xFFFFFFFFu;
        calls::ShadowInterior() = -1;
        if (!calls::ShadersOn())
            calls::SetState(GxRs_ColorMaterial, 2);
        const int32_t fogMode = calls::GroupIsInterior() ? kInteriorFog : kExteriorFog;
        CGxTex* const defaultTexture = calls::StreamingMode() ? calls::TextureGetGxTex(calls::DefaultTexture(), 1) : nullptr;
        if (sample)
            stats::AddRest(stats::Rest::kLookups, part.Took());

        // Ours: the decals (a NaN bias is not positive: none), the root's side, our programs' group.
        const uint8_t* decals = nullptr;
        if (draw::g_config.decalBias > 0.0f)
        {
            part = Timer(sample);
            decals = draw::DecalFlags(self, group);
            if (sample)
                stats::AddRest(stats::Rest::kDecals, part.Took());
        }
        part = Timer(sample);
        const bind::RootSide* const side = bind::SideOf(self);
        const bool newerRoot = side && side->textureIds;
        draw::blend::Later later(newerRoot);
        unified::GroupDraw batches(self, group, side, sample, fresh, decals, fogMode, defaultTexture);
        if (sample)
            stats::AddRest(stats::Rest::kLookups, part.Took());

        // The batches in their file's order; a newer root's blended batches set aside.
        const uint64_t batchesAt = fresh ? trace::Now() : 0;
        for (uint32_t i = 0; i < count; ++i)
        {
            if (testFirst ? !g_accepted[i] : !tests.Accept(i))
                continue;
            const bool transition = i < uint32_t{group->m_transparencyBatchesCount};
            if (newerRoot && !transition)
            {
                const SMOMaterial& material = self->m_materialList[bind::BatchMaterial(group->m_batchList[i], self)];
                if (later.Defer(i, material.m_blendMode))
                    continue;
            }
            const Timer batchTimer(sample);
            batches.Batch(i);
            if (sample)
                stats::AddBatch(batchTimer.Took());
        }
        if (later.Count() != 0)
        {
            calls::SetState(GxRs_DepthWrite, 0);
            batches.BeginDeferred();
            for (uint32_t k = 0; k < later.Count(); ++k)
            {
                const Timer batchTimer(sample);
                batches.Batch(later.At(k));
                if (sample)
                    stats::AddBatch(batchTimer.Took());
            }
        }
        batches.Finish();
        if (fresh)
            trace::Add(trace::Part::kFreshBatches, trace::Now() - batchesAt);

        if (batches.SlopeSet())
            draw::gx::SlopeScaleDepthBias(0.0f);
        part = Timer(sample);
        calls::RsPop();
        if (sample)
            stats::AddRest(stats::Rest::kPop, part.Took());
        draw::NoteGroupDraws(batches.Draws(), false);
        if (sample)
            stats::GroupEnd(whole.Took());
    }
}
