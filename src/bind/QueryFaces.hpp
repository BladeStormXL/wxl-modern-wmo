// SPDX-License-Identifier: GPL-3.0-or-later
// The faces a BSP query tests and hits, in arrays of ours: every face a group's leaves give (MOBR's u16 indices: 65,536
// at most), where the client's hold 8,192 and stop testing past them. The client's counters stay theirs, and the first
// 8,192 hits are mirrored into its array for the readers of the result we do not replace (CMapObjGroup::Intersect).

#pragma once

#include "bind/Features.hpp"

#include "wxl/offsets/BspQuery.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    inline constexpr uint32_t kClientQueryFaces = 0x2000;
    inline constexpr uint32_t kQueryFaces = 0x10000;

    inline uint16_t g_testFaces[kQueryFaces];
    inline uint16_t g_hitFaces[kQueryFaces];

    /// The faces a query may test (the client's 8,192 with LargeLeaves off).
    inline uint32_t TestLimit() { return g_features.largeLeaves ? kQueryFaces : kClientQueryFaces; }

    /// The hits CMapObjGroup::GetTrisFromQuery makes a batch of, more giving none: as many as the collision pools hold
    /// faces (16,384) with LargeLeaves, the client's 8,192 without.
    inline constexpr uint32_t kPoolFaces = 0x4000;
    inline uint32_t HitLimit() { return g_features.largeLeaves ? kPoolFaces : kClientQueryFaces; }

    /// A hit recorded at `at`, mirrored into the client's array while it has room.
    inline void RecordHit(uint32_t at, uint16_t face)
    {
        g_hitFaces[at] = face;
        if (at < kClientQueryFaces)
            reinterpret_cast<uint16_t*>(::wxl::offsets::BspQuery::hitFaces)[at] = face;
    }
}
