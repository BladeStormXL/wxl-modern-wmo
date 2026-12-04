// SPDX-License-Identifier: GPL-3.0-or-later
// GFID read level-major: entry level x groups + group.

#include "lod/Levels.hpp"

#include "bind/FileCheck.hpp"

namespace wxl_modern_wmo::lod
{
    uint32_t FileId(const bind::RootSide& side, uint32_t group, uint32_t level)
    {
        if (!side.groupIds || group >= side.groups || level >= side.levels)
            return 0;
        const uint64_t at = uint64_t{level} * side.groups + group;
        return at < side.groupIdCount ? side.groupIds[at] : 0;
    }

    uint32_t FileMask(const bind::RootSide& side, uint32_t group)
    {
        uint32_t mask = 0;
        for (uint32_t level = 0; level < side.levels && level < 32; ++level)
            if (FileId(side, group, level))
                mask |= 1u << level;
        return mask;
    }

    const char* StateName(FileState state)
    {
        switch (state)
        {
        case FileState::kNone: return "no file at that level";
        case FileState::kPresent: return "present";
        case FileState::kUnnamed: return "its FileDataID names no file";
        case FileState::kAbsent: return "not in the archives";
        }
        return "?";
    }

    FileState Resolve(const bind::RootSide& side, uint32_t group, uint32_t level, char (&name)[bind::kNameSize])
    {
        name[0] = '\0';
        const uint32_t id = FileId(side, group, level);
        if (!id)
            return FileState::kNone;
        if (!bind::NameOf(id, "wmo", name))
            return FileState::kUnnamed;
        bool firstMiss = false;
        return bind::FileThere(name, firstMiss) ? FileState::kPresent : FileState::kAbsent;
    }
}
