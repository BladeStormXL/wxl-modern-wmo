// SPDX-License-Identifier: GPL-3.0-or-later
// The lights a building's files give, as lamps of wxl.gxlamps in the building's own axes: a root's MNLD, a list for the whole
// building, or without it the MOLP of its groups, where a light stands in each group it reaches under one number. Device-free.
//
// The older MOLT is not read: newer clients keep it beside the others as what the vertex colours were made from, and those
// colours, drawn with the building, have its light already.

#pragma once

#include "wxl/GxLamps.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace wxl_modern_wmo::building::lamps
{
    /// A record of a file.
    struct FileLamp
    {
        uint32_t number = 0;   ///< its own in the building
        uint32_t set = 0;      ///< the doodad set it belongs to; 0: every placement's
        bool good = false;     ///< a lamp can be told of it; else `lamp` is not made
        WXL_GxLamp lamp;
    };

    /// The records of a root's file in `out`. False: the file has no such list, its groups' are to be read.
    bool RootLamps(std::span<const uint8_t> file, std::vector<FileLamp>& out);

    /// Those of a group (`body`: its MOGP after the header) whose number `out` has not yet. False: nothing was added.
    bool GroupLamps(std::span<const uint8_t> body, std::vector<FileLamp>& out);

    /// `lamp` through a placement's matrix (16 floats, a row each four: p' = p * m) of the scale `scale`. False: it cannot be told.
    bool Place(const WXL_GxLamp& lamp, const float* m, float scale, WXL_GxLamp& out);
}
