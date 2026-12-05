// SPDX-License-Identifier: GPL-3.0-or-later
// The map object groups not drawn, each told once with its reason: a group of a placement seen this pass left out by
// the client's frustum or portals, by its level of detail or by the occlusion, logged (LogUndrawnGroups) or boxed in
// the view (OcclusionDebug 4).

#include "occlusion/GroupsParts.hpp"

#include "bind/RootSide.hpp"
#include "occlusion/OcclusionSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/SceneOcclusion.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <cstdio>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_wmo::occlusion
{
    using namespace wxl_modern_wmo::client;

    std::unordered_set<const CMapObjDefGroup*> g_seenGroups;   // reached the client's draw this pass
    std::unordered_map<CMapObjDef*, CMapObj*>  g_seenDefs;
    double                                     g_worldToClip[16];

    namespace
    {
        namespace off = ::wxl::offsets;

        const char* WhyName(Why w)
        {
            switch (w)
            {
                case Why::Frustum: return "outside the view (the client's frustum)";
                case Why::Portals: return "in the view, left out by the client's portals (never given to the draw)";
                case Why::Level: return "left out by its level of detail (an interior group without a file at its level, LodDropInteriors)";
                default: return "left out by the occlusion (surely hidden behind what was drawn before)";
            }
        }
        std::unordered_set<uint64_t>               g_told;         // (def group, reason) already logged
        uint32_t                                   g_toldLines = 0;
        constexpr uint32_t                         kMaxToldLines = 4000;

        uint64_t Key(const void* group, Why why) { return (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(group)) << 3) | static_cast<uint64_t>(why); }
    }

    void Tell(CMapObj* root, CMapObjDef* def, uint32_t index, const CMapObjDefGroup* defGroup, Why why)
    {
        if (!g_settings || !g_settings->LogUndrawnGroups || g_toldLines >= kMaxToldLines) return;
        if (!g_told.insert(Key(defGroup, why)).second) return;
        ++g_toldLines;
        const CMapObjGroup* group = index < 512 ? root->m_mapObjGroupArray[index] : nullptr;
        const uint32_t flags = index < static_cast<uint32_t>(root->m_groupInfoCount) ? root->m_groupInfo[index].m_flags : 0u;
        const float* cam = reinterpret_cast<const float*>(off::CWorldScene::s_camPos);
        const bool viewer = *reinterpret_cast<CMapObjDef* const*>(off::CWorldScene::s_viewerMapObjDef) == def;
        const bind::RootSide* side = bind::SideOf(root);
        char split[64] = "";
        if (side && index < 512 && side->splitParentPlus1[index])
            std::snprintf(split, sizeof split, ", split child of group %u", side->splitParentPlus1[index] - 1u);
        wxl::Log::Info("map object group not drawn: {} group {} '{}' ({}, flags 0x{:X}, box {:.0f} {:.0f} {:.0f} .. {:.0f} {:.0f} {:.0f}{}{}): {}; "
                       "first seen so with the camera at {:.1f} {:.1f} {:.1f}",
                       root->m_wmoName, index, group && group->m_groupName ? group->m_groupName : "?",
                       (flags & 0x2000) ? "interior" : "exterior", flags, defGroup->m_bbox.b.x, defGroup->m_bbox.b.y,
                       defGroup->m_bbox.b.z, defGroup->m_bbox.t.x, defGroup->m_bbox.t.y, defGroup->m_bbox.t.z,
                       viewer ? ", the placement the camera is in" : "", split, WhyName(why), cam[0], cam[1], cam[2]);
        if (g_toldLines == kMaxToldLines) wxl::Log::Info("map object group not drawn: {} lines written, no more this session", kMaxToldLines);
    }

    namespace
    {
        /// Whether the box is outside the view of this frame's camera (all eight corners beyond one clip plane).
        bool OutsideView(const CAaBox& b)
        {
            int out[6] = {};
            for (int c = 0; c < 8; ++c)
            {
                const double x = (c & 1) ? b.t.x : b.b.x, y = (c & 2) ? b.t.y : b.b.y, z = (c & 4) ? b.t.z : b.b.z;
                const double* m = g_worldToClip;
                const double cx = x * m[0] + y * m[4] + z * m[8] + m[12], cy = x * m[1] + y * m[5] + z * m[9] + m[13];
                const double cz = x * m[2] + y * m[6] + z * m[10] + m[14], cw = x * m[3] + y * m[7] + z * m[11] + m[15];
                out[0] += cx < -cw, out[1] += cx > cw, out[2] += cy < -cw, out[3] += cy > cw, out[4] += cz < 0, out[5] += cz > cw;
            }
            for (int k = 0; k < 6; ++k)
                if (out[k] == 8) return true;
            return false;
        }
    }

    /// The groups of every placement seen this pass that did not reach the client's draw, named with their reason.
    void TellUndrawn()
    {
        const int debug = g_settings ? g_settings->OcclusionDebug : 0;
        if (!g_settings || (!g_settings->LogUndrawnGroups && debug != 4)) return;
        if (auto* viewer = *reinterpret_cast<CMapObjDef* const*>(off::CWorldScene::s_viewerMapObjDef); viewer && viewer->m_owner)
            g_seenDefs.emplace(viewer, viewer->m_owner);
        for (const auto& [def, root] : g_seenDefs)
        {
            if (!def || def->m_owner != root) continue;
            auto& groups = def->m_defGroups;
            const bool dynamic = groups.m_count == 0xFFFFFFFFu;
            const uint32_t count = dynamic ? groups.m_dynamic.m_count : groups.m_count;
            for (uint32_t i = 0; i < count && i < 4096; ++i)
            {
                const CMapObjDefGroup* g = dynamic ? groups.m_dynamic.m_data[i] : groups.m_inline[i];
                if (!g || g_seenGroups.count(g)) continue;
                const bool outside = OutsideView(g->m_bbox);
                if (!outside && debug == 4 && g_scene)
                {
                    const Box b = FromAaBox(g->m_bbox);
                    g_scene->DebugBox(b.min, b.max, 0xFFFFE020u);
                }
                Tell(root, def, g->m_groupNum, g, outside ? Why::Frustum : Why::Portals);
            }
        }
    }
}
