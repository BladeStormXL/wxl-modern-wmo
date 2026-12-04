// SPDX-License-Identifier: GPL-3.0-or-later
// The map object pass's parts summed each frame; the minute's line and the slow passes' lines.

#include "draw/PassTrace.hpp"

#include "draw/Config.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "draw/Gx.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <string>

namespace wxl_modern_wmo::draw::trace
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        constexpr size_t kParts = static_cast<size_t>(Part::kCount);
        constexpr uint32_t kSlowLinesAMinute = 40;   // Guessed: enough to see a load's passes, not a flood

        // The minute.
        uint64_t g_minuteTicks[kParts] = {}, g_minuteCalls[kParts] = {};
        uint64_t g_minutePass = 0, g_minuteFrames = 0, g_minuteGroups = 0, g_minuteSlow = 0, g_minuteSlowTicks = 0, g_minuteWorst = 0;
        uint32_t g_slowLines = 0;
        uint64_t g_logAt = 0;

        // The pass: its slowest group.
        uint64_t g_slowestTicks = 0;
        uint32_t g_slowestIndex = 0, g_groups = 0;
        char g_slowestRoot[260] = "";

        // The counter's ticks a millisecond, from the performance counter since the first pass.
        uint64_t g_qpc0 = 0, g_tsc0 = 0;
        double g_ticksPerMs = 0.0;

        bool g_told = false, g_toldOn = false;

        void Calibrate()
        {
            LARGE_INTEGER q, f;
            QueryPerformanceCounter(&q);
            const uint64_t tsc = __rdtsc();
            if (!g_qpc0) {
                g_qpc0 = static_cast<uint64_t>(q.QuadPart), g_tsc0 = tsc;
                return;
            }
            QueryPerformanceFrequency(&f);
            const double seconds = f.QuadPart ? static_cast<double>(static_cast<uint64_t>(q.QuadPart) - g_qpc0) / static_cast<double>(f.QuadPart) : 0.0;
            if (seconds > 0.2)
                g_ticksPerMs = static_cast<double>(tsc - g_tsc0) / (seconds * 1000.0);
        }

        double Ms(uint64_t ticks) { return g_ticksPerMs > 0.0 ? static_cast<double>(ticks) / g_ticksPerMs : 0.0; }

        uint64_t T(const uint64_t* ticks, Part p) { return ticks[static_cast<size_t>(p)]; }

        /// The parts of a pass (or of a minute's passes, `frames` of them) as text: milliseconds a pass, calls in brackets.
        std::string Parts(uint64_t pass, const uint64_t* ticks, const uint64_t* calls, uint64_t groups, double frames)
        {
            const auto ms = [&](Part p) { return Ms(T(ticks, p)) / frames; };
            const auto n = [&](Part p) { return static_cast<double>(calls[static_cast<size_t>(p)]) / frames; };
            const uint64_t hook = T(ticks, Part::kGroupHook), occlusion = T(ticks, Part::kOcclusion), client = T(ticks, Part::kClientGroup);
            const uint64_t setup = pass > hook ? pass - hook : 0;
            const uint64_t level = hook > occlusion + client ? hook - occlusion - client : 0;
            // What the client's RenderGroup holds beside the parts named: the batches of the groups drawn before, the
            // client's own work around our draw.
            const uint64_t named = T(ticks, Part::kAtten) + T(ticks, Part::kAllocVB) + T(ticks, Part::kBuffersSet) + T(ticks, Part::kBoxes) +
                                   T(ticks, Part::kDecals) + T(ticks, Part::kFreshBatches);
            const uint64_t others = client > named ? client - named : 0;
            const uint64_t freshBatches = T(ticks, Part::kFreshBatches), freshDraw = T(ticks, Part::kFreshDraw);
            const uint64_t freshStates = freshBatches > freshDraw ? freshBatches - freshDraw : 0;
            return std::format(
                "{:.1f} groups; the client's setup of each group before its draw (its lights chosen, with the other extensions' "
                "hooks) {:.3f}; our level choice {:.3f} (level files opened {:.3f} [{:.2f}]); the occlusion {:.3f}; the client's RenderGroup "
                "with our draws {:.3f}, of it: transition vertices attenuated {:.3f} [{:.2f}], groups drawn for the first time (no "
                "vertex buffer yet) [{:.2f}]: their buffers allocated {:.3f}, set and filled {:.3f} (the level groups among them {:.3f} "
                "[{:.2f}]), their batches {:.3f} (the client's "
                "states and textures {:.3f}, their draw calls {:.3f} [{:.1f}], of them with a texture the device had "
                "yet to make {:.3f} [{:.1f}]); batch boxes made {:.3f} [{:.2f}], decals found {:.3f} [{:.2f}], "
                "the groups drawn before and the rest {:.3f}",
                static_cast<double>(groups) / frames, Ms(setup) / frames, Ms(level) / frames, ms(Part::kLevelOpen), n(Part::kLevelOpen),
                ms(Part::kOcclusion), ms(Part::kClientGroup), ms(Part::kAtten), n(Part::kAtten), n(Part::kAllocVB), ms(Part::kAllocVB),
                ms(Part::kBuffersSet), ms(Part::kLevelBuffers), n(Part::kLevelBuffers), ms(Part::kFreshBatches), Ms(freshStates) / frames, ms(Part::kFreshDraw),
                n(Part::kFreshDraw), ms(Part::kFreshPending), n(Part::kFreshPending), ms(Part::kBoxes), n(Part::kBoxes), ms(Part::kDecals),
                n(Part::kDecals), Ms(others) / frames);
        }
    }

    uint32_t PendingTextures()
    {
        const CGxDevice* d = gx::Device();
        if (!d || !d->m_appRenderStates.m_data)
            return 0;
        uint32_t pending = 0;
        for (uint32_t s = 0; s < 16; ++s) {
            const auto* tex = static_cast<const CGxTex*>(d->m_appRenderStates.m_data[GxRs_Texture0 + s].m_value.m_data.p);
            pending += tex && (tex->m_needsCreation || tex->m_needsUpdate);
        }
        return pending;
    }

    void Group(const CMapObj* root, uint32_t index, uint64_t ticks)
    {
        ++g_groups;
        if (ticks <= g_slowestTicks || !root)
            return;
        g_slowestTicks = ticks, g_slowestIndex = index;
        std::memcpy(g_slowestRoot, root->m_wmoName, sizeof g_slowestRoot);
        g_slowestRoot[sizeof g_slowestRoot - 1] = 0;
    }

    void PassBegin()
    {
        const ModernWmoDiagnosticsSettings* s = LiveDiagnostics();
        const bool on = s && s->PassTrace;
        if (on != g_toldOn || !g_told) {
            g_told = true, g_toldOn = on;
            if (s)
                wxl::Log::Info("map object pass: PassTrace {} ({}); a pass past SlowPassMs {} ms is told with its parts, {} lines a minute at most",
                               on ? "on" : "off",
                               on ? "the pass's parts timed each frame by the time stamp counter, the line once a minute"
                                  : "not timed", s->SlowPassMs, kSlowLinesAMinute);
        }
        g_on = on;
        if (!on)
            return;
        std::memset(g_ticks, 0, sizeof g_ticks);
        std::memset(g_calls, 0, sizeof g_calls);
        g_slowestTicks = 0, g_groups = 0, g_slowestRoot[0] = 0;
    }

    void PassEnd(uint64_t ticks)
    {
        if (!g_on)
            return;
        g_on = false;
        Calibrate();
        for (size_t p = 0; p < kParts; ++p)
            g_minuteTicks[p] += g_ticks[p], g_minuteCalls[p] += g_calls[p];
        g_minutePass += ticks, ++g_minuteFrames, g_minuteGroups += g_groups;
        g_minuteWorst = std::max(g_minuteWorst, ticks);

        const ModernWmoDiagnosticsSettings* s = LiveDiagnostics();
        const double slowMs = s ? s->SlowPassMs : 0.0;
        if (g_ticksPerMs > 0.0 && slowMs > 0.0 && Ms(ticks) > slowMs) {
            ++g_minuteSlow, g_minuteSlowTicks += ticks;
            if (g_slowLines++ < kSlowLinesAMinute)
                wxl::Log::Info("map object slow pass: {:.1f} ms (past SlowPassMs {}); ms: {}; slowest group: {} group {}, {:.1f} ms",
                               Ms(ticks), slowMs, Parts(ticks, g_ticks, g_calls, g_groups, 1.0), g_slowestRoot, g_slowestIndex,
                               Ms(g_slowestTicks));
        }

        const uint64_t now = GetTickCount64();
        if (!g_logAt)
            g_logAt = now + 60000;
        if (now < g_logAt)
            return;
        g_logAt = now + 60000;
        if (g_minuteFrames && g_ticksPerMs > 0.0) {
            const double frames = static_cast<double>(g_minuteFrames);
            wxl::Log::Info("map object pass (the last minute, {} frames, every frame): {:.3f} ms a frame, worst {:.1f}; {} passes past "
                           "SlowPassMs {} ({:.1f} ms in all, {:.1f}% of the minute's passes{}); a frame, ms [calls]: {}",
                           g_minuteFrames, Ms(g_minutePass) / frames, Ms(g_minuteWorst), g_minuteSlow, slowMs, Ms(g_minuteSlowTicks),
                           g_minutePass ? 100.0 * static_cast<double>(g_minuteSlowTicks) / static_cast<double>(g_minutePass) : 0.0,
                           g_slowLines > kSlowLinesAMinute ? std::format(", {} of them not told", g_slowLines - kSlowLinesAMinute) : std::string(),
                           Parts(g_minutePass, g_minuteTicks, g_minuteCalls, g_minuteGroups, frames));
        }
        std::memset(g_minuteTicks, 0, sizeof g_minuteTicks);
        std::memset(g_minuteCalls, 0, sizeof g_minuteCalls);
        g_minutePass = g_minuteFrames = g_minuteGroups = g_minuteSlow = g_minuteSlowTicks = g_minuteWorst = 0;
        g_slowLines = 0;
    }
}
