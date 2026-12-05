// SPDX-License-Identifier: GPL-3.0-or-later
// What the occlusion's parts share (Groups.cpp, Hidden.cpp, Undrawn.cpp): the settings and the scene, the state of the
// map object pass, its counters and clock, and the groups seen this pass with the reasons a group is not drawn.

#pragma once

#include "client/Types.hpp"
#include "occlusion/Decide.hpp"

#include "wxl/SceneOcclusion.hpp"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>

struct ModernWmoOcclusionSettings;

namespace wxl_modern_wmo::occlusion
{
    inline constexpr uint32_t kChannel = 0;        ///< the scene's channel of the map object groups
    /// Off (Occlusion 0): nothing of ours to follow but the client's pass, told once a minute.
    inline constexpr double   kLogSecondsOff = 60.0;

    // The state of the map object pass (Groups.cpp): the settings, the scene, whether the pass is on and the scene
    // ready, whether this pass tells the groups not drawn or names boxes to the scene, the frame, the misses the scene
    // handed back.
    extern const ModernWmoOcclusionSettings* g_settings;
    extern wxl::Service<wxl::SceneOcclusion> g_scene;
    extern bool g_inPass, g_ready;
    extern bool g_tellPass;
    extern bool g_naming;
    extern uint32_t g_frame;
    extern Missed g_missed;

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
    extern Counters g_period;

    /// The performance counter and its seconds; the Occlusion setting (0 when there are no settings).
    uint64_t Ticks();
    double Seconds(uint64_t ticks);
    int Mode();

    // Why a group of a placement seen this frame is not drawn: the def groups the pass drew or decided, the defs they
    // belong to (and the one the camera is in), each (def group, reason) logged once.
    enum class Why : uint8_t { Frustum, Portals, Level, Occlusion };
    extern std::unordered_set<const client::CMapObjDefGroup*> g_seenGroups;
    extern std::unordered_map<client::CMapObjDef*, client::CMapObj*> g_seenDefs;
    extern double g_worldToClip[16];   // this frame's camera, written as the pass begins

    /// Undrawn.cpp: a group not drawn, logged once for its reason; at the end of a pass that tells them, the groups of
    /// every placement seen this pass that did not reach the client's draw.
    void Tell(client::CMapObj* root, client::CMapObjDef* def, uint32_t index, const client::CMapObjDefGroup* defGroup, Why why);
    void TellUndrawn();
}
