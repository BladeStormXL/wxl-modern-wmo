// SPDX-License-Identifier: GPL-3.0-or-later
// The ambient colour of a room's far level whose file has none (MDAL): that of the group it stands for, so that the room keeps
// its colour as its level changes. The group's file is fixed, so the answer is too: it is looked up once a room, in the group
// when it is in memory, else in its file, of which only the heads of the chunks are read (a far building's groups may never be).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::building::levels
{
    /// A far level of the group at `index` of its root is made; the group or its root is freed.
    void Made(const client::CMapObjGroup* level, uint32_t index);
    void GroupFreed(const client::CMapObjGroup* group);
    void RootFreed(const client::CMapObj* root);

    /// The four bytes for a group whose file has none; null: it is no far level, no room (MOGP 0x8 or 0x40, lit as the outside),
    /// or the group it stands for has none either. `later`: that group's file is to be opened, and this frame has opened enough.
    const uint8_t* AmbientOf(const client::CMapObjGroup* group, const client::CMapObj* root, bool& later);

    /// A frame begins: it may open kOpens files.
    inline constexpr uint32_t kOpens = 2;
    void NewFrame();
}
