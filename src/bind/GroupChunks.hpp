// SPDX-License-Identifier: GPL-3.0-or-later
// A group file's MOGP sub-chunks by tag (the SDK's index, wxl/formats/WmoFormat.hpp), as the writable slots the client's
// data pointers take.

#pragma once

#include "gen/Types.gen.hpp"

#include "wxl/formats/WmoFormat.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// One sub-chunk: its data in the file's buffer (null when the group has none) and its size.
    struct Slot
    {
        uint8_t* data = nullptr;
        uint32_t size = 0;
        explicit operator bool() const { return data != nullptr; }
    };

    /// The sub-chunks the client reads, the repeated ones (texture coordinates, vertex colours) in file order.
    struct GroupChunks
    {
        Slot mopy, mpy2, movi, movx, movt, monr, moba, molr, modr, mobn, mobr, mliq, mori, morb, mogx, moqg, moc2;
        Slot motv[4];
        uint32_t motvCount = 0;
        Slot mocv[2];
        uint32_t mocvCount = 0;
        bool cut = false; ///< a sub-chunk runs past MOGP: the slots before it only
    };

    /// The span of a group file's MOGP data after its header, or false (no MOGP, or one too short).
    bool MogpData(uint8_t* file, uint32_t size, uint8_t*& begin, uint8_t*& end);

    /// Indexes the sub-chunks of [begin, end).
    void IndexGroup(uint8_t* begin, uint8_t* end, GroupChunks& out);

    /// A zero block a slot the group lacks points at, so a read of its first record finds zeros.
    uint8_t* EmptySlot();
}
