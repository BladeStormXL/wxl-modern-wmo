// SPDX-License-Identifier: GPL-3.0-or-later
// What the colour pass of the map object groups draws and what it costs, measured one frame in eight (DrawStats):
// for each group drawn, its file's batches and why each batch makes no draw, one draw or more than one; at each draw,
// the device states that change (the textures, the programs, the other render states, read from the client's own
// application and hardware copies just before its state sync, so exactly what reaches Direct3D); the processor time
// of each part of a batch's draw (the client's states, the device's draw call with its state sync) and of the group
// around them; and what a sort of each group's opaque batches by program and
// textures would leave of the texture changes. `map object draws:` in the log once a minute.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <intrin.h>

namespace wxl_modern_wmo::draw::stats
{
    /// The frame being drawn is measured (DrawStats on, one frame in eight).
    bool Sampling();

    inline uint64_t Now() { return __rdtsc(); }

    /// Why a batch of the group makes no draw.
    enum class Left : uint8_t
    {
        kDrawnAlready,   ///< already drawn this frame (the client's 0xF0 flags: the group reached by another portal)
        kClientBox,      ///< the client's own frustum test of the batch's box (stock batches)
        kOurBox,         ///< BatchCull's test of the box of its vertices (newer batches)
        kNoTexture,      ///< its first texture not loaded yet (and no default texture)
        kCount
    };

    /// How a draw stands in its group's order: the only draws a sort may move are the opaque ones.
    enum class Place : uint8_t
    {
        kOpaque,        ///< a batch past the transition batches, not set aside for after the others
        kTransition,    ///< one of a transition batch's passes (their order is the blend's)
        kBlendedLast,   ///< a blended batch drawn after the group's others (BlendedLast: their file's order kept)
    };

    /// A group's draw begins (the colour pass, CMapObj::UnifiedRender), its file's batches given.
    void GroupBegin(const client::CMapObjGroup* group, bool fading);
    /// A batch makes no draw.
    void LeftOut(Left why);
    /// The time of the batch tests (the client's and BatchCull's), of one batch.
    void AddCull(uint64_t ticks);
    /// Just before the device's draw call: the states about to reach Direct3D are read and the draw's key kept.
    void BeforeDraw(Place place);
    /// Just after it: the call's time (state sync and Direct3D), classed by the texture changes it made.
    void AfterDraw(uint64_t ticks);
    /// The time of the green placeholder's watch before a draw (draw/GreenWatch.hpp).
    void AddGreen(uint64_t ticks);
    /// A whole batch's draw (its states and draws).
    void AddBatch(uint64_t ticks);
    /// The parts of a group's draw outside its batches, timed apart (the "rest of the group").
    enum class Rest : uint8_t
    {
        kAllocVB,     ///< CMapObjGroup::AllocVB
        kIndexVB,     ///< CMapObjGroup::SetIndexVB
        kVertexVB,    ///< CMapObjGroup::SetVertexVB
        kPush,        ///< CGxDevice::RsPush
        kPop,         ///< CGxDevice::RsPop
        kLookups,     ///< the group's states reset, the root's side, the blended batches' list
        kBoxes,       ///< the batches' boxes looked up (made the first time)
        kDecals,      ///< the decals' flags looked up (found the first time)
        kCount
    };
    void AddRest(Rest part, uint64_t ticks);

    /// The group's draw ends.
    void GroupEnd(uint64_t ticks);

    /// A frame passed (CMapObj::PrepareUpdate): the next frame's sampling chosen, the log line once a minute.
    void Frame();
}
