// SPDX-License-Identifier: GPL-3.0-or-later
// A group's vertex data past the client's two-layer format (MOTV 3 and 4, MOC2), as a second vertex stream of ours:
// read in place from the group's file, put in a block of the client's own vertex buffer list when a program needs it.

#pragma once

#include "bind/GroupChunks.hpp"
#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw::streams
{
    /// Bytes of one vertex in our stream: MOTV 3 (u, v), MOTV 4 (u, v), MOC2 (as the client's colours).
    inline constexpr uint32_t kVertexBytes = 20;

    /// What a group's file gives past the client's format (kept or dropped as the client creates the group).
    void Record(const client::CMapObjGroup* group, const bind::GroupChunks& chunks);
    void Drop(const client::CMapObjGroup* group);

    /// The group's stream filled (zeros where the file lacks a set), bound beside the client's buffer for the next
    /// draws; false when it cannot be had.
    bool Bind(client::CMapObjGroup* group);

    /// The client freed the group's vertex buffers: ours goes with them.
    void FreeBlock(const client::CMapObjGroup* group);

    /// Groups recorded, with each set (the tests and the log).
    struct Counters
    {
        uint32_t groups = 0, filled = 0;
    };
    Counters Now();
}
