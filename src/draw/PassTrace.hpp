// SPDX-License-Identifier: GPL-3.0-or-later
// Where the world's map object pass (CWorldScene::RenderMapObjDefGroups, 0x007964A0) spends its processor time, every
// frame (PassTrace): the client's own setup of each group, our level choice, the occlusion, the client's RenderGroup
// with our draw in it; and the work done once for a group, timed where it is done (its transition vertices attenuated,
// its vertex buffers made and filled, its batches' boxes, its decals, a level file opened), with the batches of the
// groups drawn for the first time (no vertex buffer yet) timed apart: their states, the device's draw calls and the
// textures the device had yet to make at each.
// `map object pass:` in the log once a minute; `map object slow pass:` for each pass past SlowPassMs, with its parts.
// The time stamp counter is read (some 8 ns a read, six a group): nothing drawn changes.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>
#include <intrin.h>

namespace wxl_modern_wmo::draw::trace
{
    enum class Part : uint8_t
    {
        kGroupHook,      ///< our hook of CMapObj::RenderGroup, whole (level choice, occlusion, the client's RenderGroup)
        kOcclusion,      ///< occlusion::Hidden
        kClientGroup,    ///< the client's RenderGroup with our draws of the group in it
        kAtten,          ///< CMapObj::AttenTransVerts (once a group)
        kLevelOpen,      ///< a level group's file opened and its read started
        kAllocVB,        ///< a first-drawn group's CMapObjGroup::AllocVB
        kBuffersSet,     ///< a first-drawn group's SetIndexVB and SetVertexVB (the buffers filled)
        kLevelBuffers,   ///< of those: the level groups' (a level of detail's group, made by lod/Store.cpp)
        kBoxes,          ///< a group's batch boxes made (BatchCull)
        kDecals,         ///< a group's decal batches found
        kFreshBatches,   ///< the batch loop of the groups drawn for the first time, whole
        kFreshDraw,      ///< of it: the device's draw calls (state sync and Direct3D)
        kFreshPending,   ///< of those: the draws with a texture the device had yet to make or fill
        kPrograms,       ///< a family of our programs made on the device (ShaderCreate)
        kStream,         ///< our second vertex stream's block made or filled
        kCount
    };

    inline bool g_on = false;
    inline uint64_t g_ticks[static_cast<size_t>(Part::kCount)] = {};
    inline uint64_t g_calls[static_cast<size_t>(Part::kCount)] = {};

    /// The pass in progress is traced (PassTrace on).
    inline bool On() { return g_on; }
    inline uint64_t Now() { return __rdtsc(); }
    inline void Add(Part part, uint64_t ticks)
    {
        g_ticks[static_cast<size_t>(part)] += ticks;
        ++g_calls[static_cast<size_t>(part)];
    }

    /// A part timed from here to the end of the scope (nothing when the trace is off).
    struct Scope
    {
        Part part;
        uint64_t start;
        explicit Scope(Part p) : part(p), start(g_on ? __rdtsc() : 0) {}
        ~Scope()
        {
            if (start)
                Add(part, __rdtsc() - start);
        }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };

    /// The textures on the device's stages that it has yet to make or fill (CGxTex::m_needsCreation, m_needsUpdate):
    /// the next draw's state sync makes them.
    uint32_t PendingTextures();

    /// A group's draw through our hook took `ticks` (the slowest of the pass is named).
    void Group(const gen::CMapObj* root, uint32_t index, uint64_t ticks);

    /// The pass begins (the setting read) and ends: `ticks` its whole time. The lines are written here.
    void PassBegin();
    void PassEnd(uint64_t ticks);
}
