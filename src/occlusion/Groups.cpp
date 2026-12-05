// SPDX-License-Identifier: GPL-3.0-or-later

#include "occlusion/Groups.hpp"

#include "occlusion/Decide.hpp"
#include "occlusion/GroupsParts.hpp"
#include "occlusion/OcclusionSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/SceneOcclusion.hpp"
#include "wxl/game/Gx.hpp"
#include "wxl/game/GxDevice.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace wxl_modern_wmo::occlusion
{
    using namespace wxl_modern_wmo::client;

    const ModernWmoOcclusionSettings* g_settings = nullptr;
    wxl::Service<wxl::SceneOcclusion> g_scene;
    bool                            g_inPass = false, g_ready = false;
    bool                            g_tellPass = false;   // this pass's groups not drawn are told at its end (one frame in eight)
    bool                            g_naming = false;     // off: this pass names the boxes that must not occlude (the scene takes the depth)
    uint32_t                        g_frame = 0;
    Missed                          g_missed;

    Counters g_period;

    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uint32_t kViewXform = 10;     ///< GxXform_View
        constexpr double   kLogSeconds = 15.0;

        // The scene's lists of def groups (TSExplicitList: the link offset, then the terminator whose next is the head):
        // the exterior candidates CWorldScene::CullMapObjGroupsAndInteriors (0x00799F80) walks and frustum-tests, and the
        // groups CWorldScene::RenderMapObjDefGroups draws.
        constexpr uintptr_t kCandidates = off::CWorldScene::s_exteriorMapObjDefGroups;
        constexpr uintptr_t kRenderList = off::CWorldScene::s_sortedMapObjDefGroups;

        bool                            g_testedAny = false;  // a box was tested through the scene (any consumer)
        bool                            g_timerOn = false;    // this pass's GPU timer started (the occlusion on)
        float                           g_view[16], g_projection[16];
        uint64_t                        g_lastLog = 0;
        uint32_t                        g_testedTotal = 0, g_testedFrame = 0, g_lastTaken = 0;
        uint32_t                        g_lastVerified = 0, g_lastMisses = 0, g_lastReadings = 0;
        float                           g_lastGpu = 0.0f;

        Counters g_total;
    }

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

    namespace
    {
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
