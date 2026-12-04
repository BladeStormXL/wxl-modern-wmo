// SPDX-License-Identifier: GPL-3.0-or-later
// The colour pass's draws counted and timed one frame in eight; the log line once a minute.

#include "draw/DrawStats.hpp"

#include "draw/Gx.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"
#include "native/Switches.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <string>
#include <vector>

namespace wxl_modern_wmo::draw::stats
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        constexpr uint32_t kSlots = 16;
        constexpr uint32_t kTexBuckets = 11;   // 0 to 9 texture changes, 10 or more

        /// What a draw finds on the device: its programs and textures (the application's states the sync sends).
        struct Key
        {
            void* pixel;
            void* vertex;
            void* tex[kSlots];
            Place place;
        };

        bool g_sampling = false;
        uint64_t g_frameNo = 0;

        // The group in progress.
        std::vector<Key> g_keys;
        Key g_before{};            // the device's states before the group's first draw
        bool g_haveBefore = false;
        uint32_t g_lastTexChanges = 0;
        bool g_lastProgramChange = false;
        uint64_t g_groupBatchTicks = 0;

        struct Totals
        {
            uint64_t frames = 0, groups = 0, fadingGroups = 0, fileBatches = 0, left[static_cast<size_t>(Left::kCount)] = {};
            uint64_t draws = 0, drawsTransition = 0, drawsBlendedLast = 0;
            uint64_t texChanges = 0, texToNothing = 0, vertexChanges = 0, pixelChanges = 0, otherStates = 0;
            uint64_t sortedTexChanges = 0, sortedProgramChanges = 0, orderTexChanges = 0, orderProgramChanges = 0;
            uint64_t ticksGroup = 0, ticksBatch = 0, ticksDraw = 0, ticksCull = 0, ticksSelf = 0;
            uint64_t ticksGreen = 0;
            uint64_t bucketTicks[2][kTexBuckets] = {}, bucketCount[2][kTexBuckets] = {};
            uint64_t restTicks[static_cast<size_t>(Rest::kCount)] = {};
        } g_t;

        uint64_t g_logAt = 0, g_qpc0 = 0, g_tsc0 = 0;
        uint64_t g_levelsSeen[9] = {};   // the LOD path's picks by level (lod::Draws), at the last line: base, then levels 1 to 7

        CGxDevice* Dev() { return gx::Device(); }

        bool Differs(const CGxStateBom& a, const CGxStateBom& b) { return std::memcmp(&a, &b, sizeof(CGxStateBom)) != 0; }

        uint32_t TexDiff(const Key& a, const Key& b)
        {
            uint32_t n = 0;
            for (uint32_t s = 0; s < kSlots; ++s)
                n += a.tex[s] != b.tex[s];
            return n;
        }

        uint32_t ProgramDiff(const Key& a, const Key& b) { return (a.pixel != b.pixel) + (a.vertex != b.vertex); }

        bool Before(const Key& a, const Key& b)
        {
            if (a.pixel != b.pixel)
                return a.pixel < b.pixel;
            if (a.vertex != b.vertex)
                return a.vertex < b.vertex;
            for (uint32_t s = 0; s < kSlots; ++s)
                if (a.tex[s] != b.tex[s])
                    return a.tex[s] < b.tex[s];
            return false;
        }

        /// The changes of a draw order from the device's states before the group.
        void Changes(const std::vector<Key>& keys, uint64_t& tex, uint64_t& programs)
        {
            const Key* prev = &g_before;
            for (const Key& k : keys) {
                tex += TexDiff(*prev, k);
                programs += ProgramDiff(*prev, k);
                prev = &k;
            }
        }

        double Ms(uint64_t ticks, double ticksPerMs) { return ticksPerMs > 0.0 ? double(ticks) / ticksPerMs : 0.0; }

        void Log()
        {
            LARGE_INTEGER q, f;
            QueryPerformanceCounter(&q);
            QueryPerformanceFrequency(&f);
            const uint64_t tsc = __rdtsc();
            const uint64_t now = GetTickCount64();
            if (!g_logAt) {
                g_logAt = now + 60000, g_qpc0 = uint64_t(q.QuadPart), g_tsc0 = tsc;
                return;
            }
            if (now < g_logAt)
                return;
            const double seconds = f.QuadPart ? double(uint64_t(q.QuadPart) - g_qpc0) / double(f.QuadPart) : 0.0;
            const double ticksPerMs = seconds > 0.0 ? double(tsc - g_tsc0) / (seconds * 1000.0) : 0.0;
            g_logAt = now + 60000, g_qpc0 = uint64_t(q.QuadPart), g_tsc0 = tsc;
            const Totals t = g_t;
            g_t = {};
            // The share of the def groups drawn at each level since the last line (every frame, the LOD path's own counts).
            const lod::DrawCounters& d = lod::Draws();
            uint64_t now9[9] = {d.base};   // lod::DrawCounters::levels is indexed by the level (1 to 7)
            for (uint32_t l = 1; l < 8; ++l)
                now9[l] = d.levels[l];
            uint64_t delta[9] = {}, picks = 0;
            for (uint32_t l = 0; l < 9; ++l) {
                delta[l] = now9[l] >= g_levelsSeen[l] ? now9[l] - g_levelsSeen[l] : now9[l];   // counts reset at a session's end
                g_levelsSeen[l] = now9[l], picks += delta[l];
            }
            if (!t.frames || !t.groups)
                return;
            if (picks) {
                const double pc = 100.0 / double(picks);
                uint64_t past3 = 0;
                for (uint32_t l = 4; l < 9; ++l)
                    past3 += delta[l];
                wxl::Log::Info("map object draws, levels (the last minute, every frame): group draws at the base {:.1f}%, level 1 {:.1f}%, "
                               "level 2 {:.1f}%, level 3 or past {:.1f}% ({} in all); a small group's levels from {:.0f} / {:.0f} / {:.0f} yd ({}, "
                               "LodDistanceScale {}); colour pass draws a frame {:.0f}",
                               pc * double(delta[0]), pc * double(delta[1]), pc * double(delta[2]), pc * double(delta[3] + past3), picks,
                               lod::Start(lod::Current().thresholds, 1, 0.0f), lod::Start(lod::Current().thresholds, 2, 0.0f),
                               lod::Start(lod::Current().thresholds, 3, 0.0f),
                               lod::Current().thresholds.fog > 0.0f ? "by the view's fog" : "fixed yards", lod::Current().thresholds.scale,
                               t.frames ? double(t.draws) / double(t.frames) : 0.0);
            }
            const double fr = double(t.frames);
            auto per = [&](uint64_t v) { return double(v) / fr; };
            const double draws = double(std::max<uint64_t>(t.draws, 1));
            // Batches drawn: a transition batch's two passes are one batch.
            const uint64_t twice = t.drawsTransition / 2;
            const uint64_t drawn = t.draws - twice;
            wxl::Log::Info("map object draws (the last minute, {} frames measured, one in eight; a frame): groups drawn {:.1f} ({:.1f} of them "
                           "one level of a cross-fade), their file's batches {:.1f} ({:.2f} a group); no draw: drawn already this frame {:.1f}, "
                           "the client's box test {:.1f}, BatchCull {:.1f}, no texture yet {:.1f}; "
                           "batches drawn {:.1f}, of them transition batches {:.1f} (in two passes: +{:.1f} draws) and blended drawn "
                           "last {:.1f}; "
                           "draws {:.1f} ({:.2f} a group, {:.2f} a file batch)",
                           t.frames, per(t.groups), per(t.fadingGroups), per(t.fileBatches), double(t.fileBatches) / double(t.groups),
                           per(t.left[0]), per(t.left[1]), per(t.left[2]), per(t.left[3]), per(drawn),
                           per(twice), per(twice), per(t.drawsBlendedLast), per(t.draws),
                           double(t.draws) / double(t.groups), t.fileBatches ? double(t.draws) / double(t.fileBatches) : 0.0);
            const double sortGain = t.orderTexChanges ? 100.0 * (double(t.sortedTexChanges) - double(t.orderTexChanges)) / double(t.orderTexChanges) : 0.0;
            wxl::Log::Info("map object draws, the device a draw (what reaches Direct3D): SetTexture {:.2f} (to no texture {:.2f}), program changes "
                           "{:.2f} (vertex {:.2f}, pixel {:.2f}), the client's other render states changed {:.2f}; each group's opaque batches "
                           "sorted by pixel program, vertex program then textures (transition and blended-last batches in place): SetTexture "
                           "{:.2f} a draw where this order makes {:.2f} ({:+.1f}%), program changes {:.2f} where it makes {:.2f}",
                           double(t.texChanges) / draws, double(t.texToNothing) / draws, double(t.vertexChanges + t.pixelChanges) / draws,
                           double(t.vertexChanges) / draws, double(t.pixelChanges) / draws, double(t.otherStates) / draws,
                           double(t.sortedTexChanges) / draws, double(t.orderTexChanges) / draws, sortGain,
                           double(t.sortedProgramChanges) / draws, double(t.orderProgramChanges) / draws);
            // The measure's own reading of the device at each draw is taken out of the batches' time and the group's.
            const uint64_t group = t.ticksGroup > t.ticksSelf ? t.ticksGroup - t.ticksSelf : 0;
            const uint64_t batch = t.ticksBatch > t.ticksSelf ? t.ticksBatch - t.ticksSelf : 0;
            const uint64_t parts = t.ticksDraw + t.ticksGreen;
            const uint64_t client = batch > parts ? batch - parts : 0;
            const uint64_t rest = group > batch + t.ticksCull ? group - batch - t.ticksCull : 0;
            std::string buckets;
            for (uint32_t b = 0; b < kTexBuckets; ++b) {
                if (!t.bucketCount[0][b] && !t.bucketCount[1][b])
                    continue;
                auto us = [&](uint32_t p) {
                    return t.bucketCount[p][b] ? std::format("{:.2f} ({})", 1000.0 * Ms(t.bucketTicks[p][b], ticksPerMs) / double(t.bucketCount[p][b]),
                                                             t.bucketCount[p][b]) : std::string("-");
                };
                buckets += std::format("{}{}{}: {} | {}", buckets.empty() ? "" : ", ", b, b + 1 == kTexBuckets ? "+" : "", us(0), us(1));
            }
            wxl::Log::Info("map object draws, processor time a frame: {:.3f} ms in all ({:.2f} us a draw, {:.2f} us a group): the client's "
                           "states {:.3f}, draw calls (the device's state sync and Direct3D) {:.3f}, the green placeholder's watch {:.3f}, "
                           "the batch tests {:.3f}, the rest of the group (buffers, "
                           "push and pop, boxes) {:.3f} (the measure's own {:.3f} taken out); a draw call's microseconds by the SetTexture "
                           "it makes (without | with a program change; draws): {}",
                           Ms(group, ticksPerMs) / fr, 1000.0 * Ms(group, ticksPerMs) / draws,
                           1000.0 * Ms(group, ticksPerMs) / double(t.groups), Ms(client, ticksPerMs) / fr,
                           Ms(t.ticksDraw, ticksPerMs) / fr, Ms(t.ticksGreen, ticksPerMs) / fr,
                           Ms(t.ticksCull, ticksPerMs) / fr, Ms(rest, ticksPerMs) / fr, Ms(t.ticksSelf, ticksPerMs) / fr, buckets);
            uint64_t named = 0;
            for (uint64_t r : t.restTicks)
                named += r;
            auto restMs = [&](Rest r) { return Ms(t.restTicks[static_cast<size_t>(r)], ticksPerMs) / fr; };
            wxl::Log::Info("map object draws, the rest of the group a frame: {:.3f} ms: its vertex buffers made (AllocVB) {:.3f}, its index "
                           "buffer set {:.3f}, its vertex buffers set {:.3f}, the states pushed {:.3f} and popped {:.3f}, "
                           "its batches' boxes {:.3f}, its decals {:.3f}, its states reset, the root's side and the blended list {:.3f}, "
                           "the batch loop's own and the rest {:.3f}",
                           Ms(rest, ticksPerMs) / fr, restMs(Rest::kAllocVB), restMs(Rest::kIndexVB), restMs(Rest::kVertexVB), restMs(Rest::kPush),
                           restMs(Rest::kPop), restMs(Rest::kBoxes), restMs(Rest::kDecals), restMs(Rest::kLookups),
                           rest > named ? Ms(rest - named, ticksPerMs) / fr : 0.0);
        }
    }

    bool Sampling() { return g_sampling; }

    void GroupBegin(const CMapObjGroup* group, bool fading)
    {
        ++g_t.groups;
        g_t.fadingGroups += fading;
        g_t.fileBatches += group->m_batchListCount > 0 ? uint32_t(group->m_batchListCount) : 0u;
        g_keys.clear();
        g_haveBefore = false;
        g_groupBatchTicks = 0;
    }

    void LeftOut(Left why) { ++g_t.left[static_cast<size_t>(why)]; }

    void AddCull(uint64_t ticks) { g_t.ticksCull += ticks; }

    void BeforeDraw(Place place)
    {
        const uint64_t selfStart = Now();
        struct Self { uint64_t start; ~Self() { g_t.ticksSelf += Now() - start; } } self{selfStart};
        const CGxDevice* d = Dev();
        const CGxAppRenderState* app = d->m_appRenderStates.m_data;
        const CGxStateBom* hw = d->m_hwRenderStates.m_data;
        if (!app || !hw)
            return;
        Key k;
        k.pixel = app[GxRs_PixelShader].m_value.m_data.p;
        k.vertex = app[GxRs_VertexShader].m_value.m_data.p;
        for (uint32_t s = 0; s < kSlots; ++s)
            k.tex[s] = app[GxRs_Texture0 + s].m_value.m_data.p;
        k.place = place;
        if (!g_haveBefore) {
            g_before.pixel = hw[GxRs_PixelShader].m_data.p;
            g_before.vertex = hw[GxRs_VertexShader].m_data.p;
            for (uint32_t s = 0; s < kSlots; ++s)
                g_before.tex[s] = hw[GxRs_Texture0 + s].m_data.p;
            g_haveBefore = true;
        }
        uint32_t tex = 0, toNothing = 0;
        for (uint32_t s = 0; s < kSlots; ++s)
            if (Differs(app[GxRs_Texture0 + s].m_value, hw[GxRs_Texture0 + s])) {
                ++tex;
                toNothing += app[GxRs_Texture0 + s].m_value.m_data.p == nullptr;
            }
        const bool vs = Differs(app[GxRs_VertexShader].m_value, hw[GxRs_VertexShader]);
        const bool ps = Differs(app[GxRs_PixelShader].m_value, hw[GxRs_PixelShader]);
        uint32_t other = 0;
        const uint32_t count = std::min<uint32_t>(d->m_appRenderStates.m_count, GxRenderStates_Last);
        for (uint32_t i = 0; i < count; ++i) {
            if ((i >= GxRs_Texture0 && i <= GxRs_Texture15) || i == GxRs_VertexShader || i == GxRs_PixelShader)
                continue;
            other += Differs(app[i].m_value, hw[i]);
        }
        g_t.texChanges += tex, g_t.texToNothing += toNothing, g_t.vertexChanges += vs, g_t.pixelChanges += ps, g_t.otherStates += other;
        ++g_t.draws;
        g_t.drawsTransition += place == Place::kTransition;
        g_t.drawsBlendedLast += place == Place::kBlendedLast;
        g_lastTexChanges = tex, g_lastProgramChange = vs || ps;
        if (g_keys.size() < 1024)
            g_keys.push_back(k);
    }

    void AfterDraw(uint64_t ticks)
    {
        g_t.ticksDraw += ticks;
        const uint32_t b = std::min(g_lastTexChanges, kTexBuckets - 1);
        g_t.bucketTicks[g_lastProgramChange][b] += ticks;
        ++g_t.bucketCount[g_lastProgramChange][b];
    }

    void AddGreen(uint64_t ticks) { g_t.ticksGreen += ticks; }
    void AddBatch(uint64_t ticks) { g_t.ticksBatch += ticks; }
    void AddRest(Rest part, uint64_t ticks) { g_t.restTicks[static_cast<size_t>(part)] += ticks; }

    void GroupEnd(uint64_t ticks)
    {
        g_t.ticksGroup += ticks;
        if (g_keys.empty())
            return;
        Changes(g_keys, g_t.orderTexChanges, g_t.orderProgramChanges);
        // The opaque draws sorted in place, between the transition batches before them and the blended ones after.
        std::vector<Key> sorted = g_keys;
        const auto first = std::find_if(sorted.begin(), sorted.end(), [](const Key& k) { return k.place == Place::kOpaque; });
        const auto last = std::find_if(first, sorted.end(), [](const Key& k) { return k.place != Place::kOpaque; });
        std::stable_sort(first, last, Before);
        Changes(sorted, g_t.sortedTexChanges, g_t.sortedProgramChanges);
    }

    void Frame()
    {
        if (native::g_switches.drawStats)
            Log();
        ++g_frameNo;
        g_sampling = native::g_switches.drawStats && (g_frameNo & 7) == 0;
        g_t.frames += g_sampling;
    }
}
