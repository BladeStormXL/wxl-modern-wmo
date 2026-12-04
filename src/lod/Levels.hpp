// SPDX-License-Identifier: GPL-3.0-or-later
// A newer root's LOD levels as its files give them: MOHD numLod (the base included) and GFID's level-major ids (the
// base groups' ids, then each level's, a zero id where a group has no file at that level).

#pragma once

#include "bind/Names.hpp"
#include "bind/RootSide.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod
{
    /// The levels a root has (1: the base only).
    inline uint32_t LevelCount(const bind::RootSide& side) { return side.levels; }

    /// A group's file at a level (0 the base): its FileDataID, 0 when it has none there.
    uint32_t FileId(const bind::RootSide& side, uint32_t group, uint32_t level);

    /// The levels a group has a file at: bit L for level L (bit 0, the base, when GFID names it).
    uint32_t FileMask(const bind::RootSide& side, uint32_t group);

    /// What a level's file is: absent from GFID (zero id), named and in the archives, named by nothing, or not in the
    /// archives.
    enum class FileState : uint8_t
    {
        kNone,
        kPresent,
        kUnnamed,
        kAbsent,
    };
    const char* StateName(FileState state);

    /// A group's file at a level, its name (the name of its id, or the fallback name) and whether it is there.
    FileState Resolve(const bind::RootSide& side, uint32_t group, uint32_t level, char (&name)[bind::kNameSize]);
}
