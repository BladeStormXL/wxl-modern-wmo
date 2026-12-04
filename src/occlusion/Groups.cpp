// SPDX-License-Identifier: GPL-3.0-or-later

#include "occlusion/Groups.hpp"

#include "bind/Batches.hpp"
#include "bind/RootSide.hpp"
#include "occlusion/Decide.hpp"
#include "occlusion/OcclusionSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/SceneOcclusion.hpp"
#include "wxl/game/Gx.hpp"
#include "wxl/game/GxDevice.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace wxl_modern_wmo::occlusion
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uint32_t kChannel = 0;        ///< the scene's channel of the map object groups
        constexpr uint32_t kViewXform = 10;     ///< GxXform_View
        constexpr float    kMargin = 0.25f;     ///< yards around a group's box
        constexpr double   kLogSeconds = 15.0;
        /// Off (Occlusion 0): nothing of ours to follow but the client's pass, told once a minute.
        constexpr double   kLogSecondsOff = 60.0;

        // The scene's lists of def groups (TSExplicitList: the link offset, then the terminator whose next is the head):
        // the exterior candidates CWorldScene::CullMapObjGroupsAndInteriors (0x00799F80) walks and frustum-tests, and the
        // groups CWorldScene::RenderMapObjDefGroups draws.
        constexpr uintptr_t kCandidates = off::CWorldScene::s_exteriorMapObjDefGroups;
        constexpr uintptr_t kRenderList = off::CWorldScene::s_sortedMapObjDefGroups;

        constexpr uintptr_t kInvMatAt = off::CMapObjDef::fields::m_invMat;

        const ModernWmoOcclusionSettings* g_settings = nullptr;
        wxl::Service<wxl::SceneOcclusion> g_scene;
        bool                            g_inPass = false, g_ready = false;
        bool                            g_tellPass = false;   // this pass's groups not drawn are told at its end (one frame in eight)
        bool                            g_naming = false;     // off: this pass names the boxes that must not occlude (the scene takes the depth)
        bool                            g_testedAny = false;  // a box was tested through the scene (any consumer)
        bool                            g_toldOff = false;
        bool                            g_timerOn = false;    // this pass's GPU timer started (the occlusion on)
        uint32_t                        g_frame = 0;
        float                           g_view[16], g_projection[16];
        Missed                          g_missed;
        uint64_t                        g_lastLog = 0;
        uint32_t                        g_testedTotal = 0, g_testedFrame = 0, g_lastTaken = 0;
        uint32_t                        g_lastVerified = 0, g_lastMisses = 0, g_lastReadings = 0;
        float                           g_lastGpu = 0.0f;

        struct Counters
        {
            uint64_t frames = 0, listFrames = 0, readyFrames = 0, groups = 0, hidden = 0, batches = 0, batchesHidden = 0;
            uint64_t verdicts[static_cast<int>(Verdict::Count)] = {};
            uint64_t candidates = 0, renderList = 0, clientOccluders = 0, missesTaken = 0, verified = 0, missed = 0, translucent = 0;
            uint64_t boxTests = 0, captures = 0;   // our box tests, the depth snapshots the scene took
            double   seconds = 0.0, passMicroseconds = 0.0, ownMicroseconds = 0.0, buildMicroseconds = 0.0, captureMicroseconds = 0.0;
            double   gpuMilliseconds = 0.0;
            uint64_t gpuReadings = 0;
            void Add(const Counters& o)
            {
                frames += o.frames, listFrames += o.listFrames, readyFrames += o.readyFrames, groups += o.groups, hidden += o.hidden, batches += o.batches;
                batchesHidden += o.batchesHidden;
                for (int k = 0; k < static_cast<int>(Verdict::Count); ++k) verdicts[k] += o.verdicts[k];
                candidates += o.candidates, renderList += o.renderList, clientOccluders += o.clientOccluders;
                missesTaken += o.missesTaken, verified += o.verified, missed += o.missed, translucent += o.translucent;
                boxTests += o.boxTests, captures += o.captures;
                seconds += o.seconds, passMicroseconds += o.passMicroseconds, ownMicroseconds += o.ownMicroseconds;
                buildMicroseconds += o.buildMicroseconds, captureMicroseconds += o.captureMicroseconds;
                gpuMilliseconds += o.gpuMilliseconds, gpuReadings += o.gpuReadings;
            }
        };
        Counters g_period, g_total;

        // Why a group of a placement seen this frame is not drawn: the def groups the pass drew or decided, the defs they
        // belong to (and the one the camera is in), each (def group, reason) logged once.
        enum class Why : uint8_t { Frustum, Portals, Level, Occlusion };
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
        std::unordered_set<const CMapObjDefGroup*> g_seenGroups;   // reached the client's draw this pass
        std::unordered_map<CMapObjDef*, CMapObj*>  g_seenDefs;
        std::unordered_set<uint64_t>               g_told;         // (def group, reason) already logged
        uint32_t                                   g_toldLines = 0;
        constexpr uint32_t                         kMaxToldLines = 4000;
        double                                     g_worldToClip[16];

        uint64_t Ticks()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }

        double Seconds(uint64_t ticks)
        {
            static LARGE_INTEGER f{};   // the counter's frequency does not change while the system runs
            if (!f.QuadPart)
                QueryPerformanceFrequency(&f);
            return f.QuadPart ? static_cast<double>(ticks) / static_cast<double>(f.QuadPart) : 0.0;
        }

        int Mode() { return g_settings ? g_settings->Occlusion : 0; }
        bool Leaves() { return Mode() == 2; }

        /// Whether a consumer tested boxes through the scene in the last frames, so that the scene takes the depth of this
        /// pass: read from the scene's counters, once a pass. The window is the scene's (WXL_OCCLUSION_DEMAND_FRAMES), counted
        /// from the pass that first sees the counters move, one frame after the test: the naming outlasts the snapshots.
        bool BoxesTestedRecently()
        {
            if (!g_scene) return false;
            const WXL_OcclusionStats s = g_scene->Stats();
            uint32_t total = 0;
            for (const WXL_OcclusionChannelStats& channel : s.channels) total += channel.tested;
            if (total != g_testedTotal)
            {
                g_testedTotal = total;
                g_testedFrame = g_frame;
                g_testedAny   = true;
            }
            return g_testedAny && g_frame - g_testedFrame <= WXL_OCCLUSION_DEMAND_FRAMES + 1;
        }

        uint32_t CountList(uintptr_t list)
        {
            const ptrdiff_t link = *reinterpret_cast<const ptrdiff_t*>(list);
            uintptr_t node = *reinterpret_cast<const uintptr_t*>(list + 8);
            uint32_t  n = 0;
            while (node && !(node & 1) && n < 1000000)
            {
                ++n;
                node = *reinterpret_cast<const uintptr_t*>(node + link + 4);
            }
            return n;
        }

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

        uint64_t Key(const void* group, Why why) { return (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(group)) << 3) | static_cast<uint64_t>(why); }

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

        const char* ModeName(int mode)
        {
            return mode == 2 ? "groups left undrawn" : mode == 1 ? "counted only, every group drawn" : "off";
        }

        void Write(const char* what, const Counters& c)
        {
            const double seconds = c.seconds;
            if (!c.frames) return;
            const double f = static_cast<double>(c.frames);
            const auto per = [&](uint64_t v) { return static_cast<double>(v) / f; };
            // The client's two lists are walked one pass in eight (CountList): their counts are a frame of those.
            const auto perList = [&](uint64_t v) { return c.listFrames ? static_cast<double>(v) / static_cast<double>(c.listFrames) : 0.0; };
            const auto v = [&](Verdict k) { return per(c.verdicts[static_cast<int>(k)]); };
            const WXL_OcclusionStats s = g_scene ? g_scene->Stats() : WXL_OcclusionStats{};
            wxl::Log::Info("map object occlusion ({}, {:.0f} s, {} frames; {}): groups drawn by the client's pass {:.1f} a frame "
                           "(exterior groups in the scene's list {:.1f}, in its render list after the frustum and the portals {:.1f}; "
                           "antiportal segments {:.1f}; groups with blended batches, left out of the occluders, {:.1f}); hidden {:.1f} a frame, {:.0f} of {:.0f} batches a frame; drawn because: "
                           "seen {:.1f}, in a cross-fade {:.1f}, moving {:.1f}, interior {:.1f}, found seen not long ago {:.1f}, "
                           "nothing known {:.1f} ({} of the frames with an occlusion)",
                           what, seconds, c.frames, ModeName(Mode()), per(c.groups), perList(c.candidates), perList(c.renderList),
                           per(c.clientOccluders), per(c.translucent), per(c.hidden), per(c.batchesHidden), per(c.batches), v(Verdict::Seen),
                           v(Verdict::Fading), v(Verdict::Moving), v(Verdict::Interior), v(Verdict::Missed), v(Verdict::Unknown),
                           c.readyFrames);
            wxl::Log::Info("map object occlusion ({}): the pass takes {:.3f} ms of CPU a frame, of it the occlusion {:.1f} us "
                           "(the scene's build {:.1f} us, its capture {:.1f} us); GPU time of the pass {} ({} readings); snapshot "
                           "age {} frames, readbacks pending {}, queries pending {}; hidden boxes checked {}, found seen {} "
                           "(misses handed back {}); the scene's status {}",
                           what, c.passMicroseconds / f / 1000.0, c.ownMicroseconds / f, c.buildMicroseconds / f,
                           c.captureMicroseconds / f,
                           c.gpuReadings ? std::to_string(c.gpuMilliseconds / static_cast<double>(c.gpuReadings)) + " ms" : std::string("not measured"),
                           c.gpuReadings, s.snapshotAge, s.pendingReadbacks, s.pendingQueries, c.verified, c.missed, c.missesTaken,
                           s.status);
            // Off: no box tested, the scene's channels untouched by us.
            if (!Wanted()) return;
            wxl::Log::Info("map object occlusion ({}): Occlusion {} ({}); our box tests {:.1f} a frame, depth snapshots the scene took "
                           "{} ({:.2f} a frame); the scene's channels since the start, boxes tested / hidden: map objects {} / {}, doodads "
                           "{} / {}, others {} / {}",
                           what, Mode(), ModeName(Mode()), per(c.boxTests), c.captures, per(c.captures), s.channels[0].tested,
                           s.channels[0].hidden, s.channels[1].tested, s.channels[1].hidden, s.channels[2].tested + s.channels[3].tested,
                           s.channels[2].hidden + s.channels[3].hidden);
        }
    }

    void Configure(const ModernWmoOcclusionSettings* settings)
    {
        g_settings = settings;
        wxl::Log::Info("map object occlusion: Occlusion {} at start ({}; followed at once)", Mode(), ModeName(Mode()));
    }

    bool Wanted() { return Mode() > 0; }

    void NoteClientOccluder() { ++g_period.clientOccluders; }

    void BeginPass()
    {
        const uint64_t t0 = Ticks();
        g_inPass = true;
        g_ready  = false;
        const int debug = g_settings ? g_settings->OcclusionDebug : 0;
        // The groups not drawn are told from one pass in eight (every pass for the debug boxes of mode 4), and only when
        // something reads them: the log (LogUndrawnGroups) or the boxes.
        const bool telling = g_settings && (g_settings->LogUndrawnGroups || debug == 4);
        g_tellPass = telling && ((g_frame & 7) == 0 || debug == 4);
        ++g_period.frames;
        // The client's lists are counted for the log only: one pass in eight is enough for a frame's average.
        if ((g_frame & 7) == 0)
        {
            ++g_period.listFrames;
            g_period.candidates += CountList(kCandidates);
            g_period.renderList += CountList(kRenderList);
        }
        // Off: no group is tested, but while a consumer tests boxes the scene takes the depth of this pass when it returns,
        // and the boxes of the groups that may move or are seen through are named to it.
        g_naming = !Wanted() && BoxesTestedRecently();
        // The camera of the frame: for the occlusion, and for the reasons of the groups not drawn (a pass that tells them).
        if (!Wanted() && !debug && !g_tellPass) return;
        void* device = wxl::game::gx::RawGraphicsDevice();
        if (!device) return;
        WorldToView(wxl::game::gxdevice::XformTop(device, kViewXform), reinterpret_cast<const float*>(off::CWorldScene::s_camPos), g_view);
        const float* projection = wxl::game::gxdevice::ApiProjection(device);
        std::copy(projection, projection + 16, g_projection);
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
            {
                double v = 0;
                for (int k = 0; k < 4; ++k) v += static_cast<double>(g_view[r * 4 + k]) * g_projection[k * 4 + c];
                g_worldToClip[r * 4 + c] = v;
            }
        // Off: no GPU timer of the pass (its line says "not measured"), no box test, nothing asked of the scene but its counters.
        if (!g_scene || !Wanted()) return;
        g_scene->GpuTimerBegin(0);
        g_timerOn = true;
        uint32_t keys[64];
        while (const uint32_t n = g_scene->TakeMissed(kChannel, keys, 64))
        {
            for (uint32_t k = 0; k < n; ++k) g_missed.Note(keys[k], g_frame);
            g_period.missesTaken += n;
            if (n < 64) break;
        }
        if ((g_frame & 255) == 0) g_missed.Expire(g_frame);
        g_ready = g_scene->BeginFrame(g_view, g_projection);
        g_period.readyFrames += g_ready;
        g_period.ownMicroseconds += Seconds(Ticks() - t0) * 1e6;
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

    void EndPass(double passMicroseconds)
    {
        const uint64_t t0 = Ticks();
        if (g_scene && g_timerOn)
        {
            g_scene->GpuTimerEnd(0);
            g_timerOn = false;
        }
        // What the client left out: one frame in eight for the log, every frame for the debug boxes.
        if (g_inPass && g_tellPass) TellUndrawn();
        g_seenGroups.clear();
        g_seenDefs.clear();
        g_inPass = false;
        ++g_frame;
        g_period.passMicroseconds += passMicroseconds;
        g_period.ownMicroseconds += Seconds(Ticks() - t0) * 1e6;
        if (g_scene && Wanted())
        {
            const WXL_OcclusionStats s = g_scene->Stats();
            g_period.buildMicroseconds += s.buildMicroseconds;
            // The scene takes the depth itself when the pass returns, and not every frame: its own count of snapshots.
            if (s.snapshotsTaken != g_lastTaken)
            {
                g_period.captures += s.snapshotsTaken - g_lastTaken;
                g_period.captureMicroseconds += s.captureMicroseconds;
                g_lastTaken = s.snapshotsTaken;
            }
        }

        const uint64_t now = Ticks();
        if (!g_lastLog) g_lastLog = now;
        const double seconds = Seconds(now - g_lastLog);
        if (seconds < (Wanted() ? kLogSeconds : kLogSecondsOff)) return;
        if (g_scene)
        {
            const WXL_OcclusionStats s = g_scene->Stats();
            g_period.verified        = s.channels[kChannel].verified - g_lastVerified;
            g_period.missed          = s.channels[kChannel].missed - g_lastMisses;
            g_period.gpuMilliseconds = s.gpuMilliseconds[0] - g_lastGpu;
            g_period.gpuReadings     = s.gpuReadings[0] - g_lastReadings;
            g_lastVerified = s.channels[kChannel].verified, g_lastMisses = s.channels[kChannel].missed;
            g_lastGpu = s.gpuMilliseconds[0], g_lastReadings = s.gpuReadings[0];
        }
        g_period.seconds = seconds;
        Write("the last seconds", g_period);
        g_total.Add(g_period);
        g_period = Counters{};
        g_lastLog = now;
    }

    void Summary()
    {
        g_total.Add(g_period);
        g_period = Counters{};
        Write("the session", g_total);
        g_total = Counters{};
    }
}
