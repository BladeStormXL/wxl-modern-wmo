// SPDX-License-Identifier: GPL-3.0-or-later
// Whether the client's draw of a map object group may be left out: the group's def group, its box and whether it is
// seen through, read for the scene's box test and the rule of Decide.hpp, the boxes that must not occlude named to the
// scene, and every group asked about counted.

#include "occlusion/Groups.hpp"

#include "bind/Batches.hpp"
#include "occlusion/Decide.hpp"
#include "occlusion/GroupsParts.hpp"
#include "occlusion/OcclusionSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/SceneOcclusion.hpp"
#include "wxl/offsets/CMapObjDef.hpp"

namespace wxl_modern_wmo::occlusion
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr float    kMargin = 0.25f;     ///< yards around a group's box

        constexpr uintptr_t kInvMatAt = off::CMapObjDef::fields::m_invMat;

        bool                            g_toldOff = false;

        bool Leaves() { return Mode() == 2; }

        CMapObjDefGroup* DefGroupOf(CMapObjDef* def, uint32_t index)
        {
            auto& groups = def->m_defGroups;
            const bool dynamic = groups.m_count == 0xFFFFFFFFu;
            const uint32_t count = dynamic ? groups.m_dynamic.m_count : groups.m_count;
            if (index < count)
                if (CMapObjDefGroup* g = dynamic ? groups.m_dynamic.m_data[index] : groups.m_inline[index]; g && g->m_groupNum == index)
                    return g;
            for (uint32_t i = 0; i < count; ++i)
                if (CMapObjDefGroup* g = dynamic ? groups.m_dynamic.m_data[i] : groups.m_inline[i]; g && g->m_groupNum == index)
                    return g;
            return nullptr;
        }

        /// Whether a group draws a batch blended over what is behind it (blend mode 2 and up; 1 is alpha-tested). The client
        /// writes the depth of such batches as of any other (CMapObj's draws set no GxRs_DepthWrite; CGxDeviceD3d::
        /// IRsSendToHw 0x006A4C30 maps GxRs_BlendingMode to the blend states alone): seen through, they must not occlude.
        bool Translucent(const CMapObj* root, const CMapObjGroup* g)
        {
            if (!g || !g->m_batchList || !root->m_materialList) return false;
            const uint32_t count = static_cast<uint32_t>(g->m_transparencyBatchesCount) + g->m_intBatchCount + g->m_extBatchCount;
            for (uint32_t k = 0; k < count; ++k)
            {
                const uint32_t material = bind::MaterialOf(g->m_batchList[k]);
                if (material < static_cast<uint32_t>(root->m_materialsCount) && root->m_materialList[material].m_blendMode >= 2) return true;
            }
            return false;
        }

        uint32_t Batches(const CMapObjGroup* g)
        {
            return g ? static_cast<uint32_t>(g->m_transparencyBatchesCount) + g->m_intBatchCount + g->m_extBatchCount : 0u;
        }

        /// The box a group is tested by and named by: its own, the boxes of the level groups drawn in its place, a margin around.
        Box GroupBox(const CMapObjDef* def, const CMapObjDefGroup* defGroup, const lod::Pick& pick)
        {
            Box box = FromAaBox(defGroup->m_bbox);
            // A level group's own box too: its shape is not the base's.
            if (pick.kind == lod::Pick::kLevel && pick.group) box = Union(box, WorldBox(pick.group->m_bbox, def->m_mat));
            if (pick.fading && pick.leaving) box = Union(box, WorldBox(pick.leaving->m_bbox, def->m_mat));
            return Inflate(box, kMargin);
        }

        /// Whether what is drawn of the group (its level, the base, both levels in a cross-fade) is seen through.
        bool SeenThrough(const CMapObj* root, const CMapObjGroup* base, const lod::Pick& pick)
        {
            const CMapObjGroup* drawn = pick.kind == lod::Pick::kLevel && pick.group ? pick.group : base;
            return Translucent(root, drawn) || (pick.fading && Translucent(root, pick.leaving ? pick.leaving : base));
        }

        /// What may move, and what is seen through, occludes nothing: the box is named to the scene, which leaves it out of
        /// the depth it takes when this pass returns (named after that, a box would come too late).
        void NameToScene(const Box& box)
        {
            if (!g_scene) return;
            const float named[6] = { box.min[0], box.min[1], box.min[2], box.max[0], box.max[1], box.max[2] };
            g_scene->Exclude(named, 1);
        }
    }

    bool Hidden(CMapObj* root, uint32_t index, const C44Matrix* invMat, const lod::Pick& pick)
    {
        if (!g_inPass) return false;
        // Off (Occlusion 0, no debug boxes): no box is tested, so nothing of the group is read but what the minute's line
        // counts, what the log of the groups not drawn needs, on the passes it is written (one in eight) and for a group its
        // level leaves out, and, while the scene takes the depth for another consumer, what names the groups that must not occlude.
        if (Mode() == 0 && !(g_settings && g_settings->OcclusionDebug))
        {
            if (!g_toldOff)
            {
                g_toldOff = true;
                wxl::Log::Info("map object occlusion: off (Occlusion 0): a group's draw reads its box, its batches' blends and the "
                               "clock no more, but for the boxes it names to the scene while a consumer tests boxes; no GPU timer; "
                               "the client's lists counted one pass in eight; the lines every {:.0f} s; the groups not drawn told {}",
                               kLogSecondsOff,
                               g_settings && g_settings->LogUndrawnGroups ? "from one pass in eight (LogUndrawnGroups)" : "not (LogUndrawnGroups off)");
            }
            const bool skip = pick.kind == lod::Pick::kSkip;
            const bool telling = (skip || g_tellPass) && g_settings && g_settings->LogUndrawnGroups;
            CMapObjGroup* base = root && index < 512 ? root->m_mapObjGroupArray[index] : nullptr;
            if (telling || (g_naming && !skip))
            {
                auto* def = invMat ? reinterpret_cast<CMapObjDef*>(reinterpret_cast<uintptr_t>(invMat) - kInvMatAt) : nullptr;
                CMapObjDefGroup* defGroup = root && def && def->m_owner == root && index < 512 ? DefGroupOf(def, index) : nullptr;
                if (defGroup)
                {
                    if (telling && g_tellPass)
                    {
                        g_seenGroups.insert(defGroup);
                        g_seenDefs.emplace(def, root);
                    }
                    if (telling && skip) Tell(root, def, index, defGroup, Why::Level);
                    if (g_naming && !skip && (def->m_objectGuid.m_guid != 0 || SeenThrough(root, base, pick)))
                        NameToScene(GroupBox(def, defGroup, pick));
                }
            }
            if (skip) return true;
            ++g_period.groups;
            g_period.batches += Batches(pick.kind == lod::Pick::kLevel && pick.group ? pick.group : base);
            if (pick.fading) g_period.batches += Batches(pick.leaving ? pick.leaving : base);
            return false;
        }
        const uint64_t t0 = Ticks();
        Inputs in;
        in.enabled   = Wanted() && g_scene;
        in.ready     = g_ready;
        in.fading    = pick.fading;
        in.interiors = g_settings && g_settings->OcclusionInteriors;
        auto* def = invMat ? reinterpret_cast<CMapObjDef*>(reinterpret_cast<uintptr_t>(invMat) - kInvMatAt) : nullptr;
        const bool known = root && def && def->m_owner == root && index < 512;
        CMapObjDefGroup* defGroup = known ? DefGroupOf(def, index) : nullptr;
        if (defGroup)
        {
            g_seenGroups.insert(defGroup);
            g_seenDefs.emplace(def, root);
        }
        if (pick.kind == lod::Pick::kSkip)
        {
            // Not drawn by its level: named, not counted as ours.
            if (defGroup)
            {
                Tell(root, def, index, defGroup, Why::Level);
                if (g_settings && g_settings->OcclusionDebug == 4 && g_scene)
                {
                    const Box b = FromAaBox(defGroup->m_bbox);
                    g_scene->DebugBox(b.min, b.max, 0xFFFF20FFu);
                }
            }
            g_period.ownMicroseconds += Seconds(Ticks() - t0) * 1e6;
            return true;
        }
        CMapObjGroup* base = known ? root->m_mapObjGroupArray[index] : nullptr;
        // The batches the client's draw takes: the group drawn (its level, or the base), both levels in a cross-fade.
        uint32_t batches = Batches(pick.kind == lod::Pick::kLevel && pick.group ? pick.group : base);
        if (pick.fading) batches += Batches(pick.leaving ? pick.leaving : base);
        if (!known || !defGroup)
            in.ready = false; // a draw we cannot place: drawn
        else
        {
            in.moving   = def->m_objectGuid.m_guid != 0;
            in.interior = index < static_cast<uint32_t>(root->m_groupInfoCount) && (root->m_groupInfo[index].m_flags & 0x2000);
            in.missed   = g_missed.Has(reinterpret_cast<uintptr_t>(defGroup), g_frame);
        }
        Box box;
        if (defGroup)
        {
            box = GroupBox(def, defGroup, pick);
            const bool see = !in.moving && SeenThrough(root, base, pick);
            g_period.translucent += see;
            if (in.moving || see) NameToScene(box);
        }
        if (Testable(in)) {
            ++g_period.boxTests;
            in.hidden = g_scene->Hidden(box.min, box.max, kChannel, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(defGroup)));
        }
        const Verdict verdict = Decide(in);
        ++g_period.verdicts[static_cast<int>(verdict)];
        ++g_period.groups;
        g_period.batches += batches;
        if (verdict == Verdict::Hidden)
        {
            ++g_period.hidden;
            g_period.batchesHidden += batches;
            if (g_settings && (g_settings->OcclusionDebug == 2 || g_settings->OcclusionDebug == 4)) g_scene->DebugBox(box.min, box.max, 0xFFFF2020u);
            if (Leaves() && defGroup) Tell(root, def, index, defGroup, Why::Occlusion);
        }
        else if (g_settings && g_settings->OcclusionDebug == 3 && verdict == Verdict::Missed && defGroup)
            g_scene->DebugBox(box.min, box.max, 0xFF20FF20u);
        g_period.ownMicroseconds += Seconds(Ticks() - t0) * 1e6;
        return verdict == Verdict::Hidden && Leaves();
    }
}
