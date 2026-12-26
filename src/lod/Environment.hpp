// SPDX-License-Identifier: GPL-3.0-or-later
// What the level store needs from the code above it, so that it includes none of it: the installer (and the tests) set
// it. It makes a level's group from its read file and brackets the level file opens for the pass trace.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod
{
    class Environment
    {
    public:
        virtual ~Environment() = default;

        /// The read file of a level group made into the group: the client's Create in its render-only mode.
        virtual void CreateGroup(client::CMapObjGroup* group) = 0;

        /// A base group read is given back to the client unread (CMapObjGroup::Clear): what is kept of its file goes.
        virtual void GroupCleared(client::CMapObjGroup* group) { (void)group; }

        /// A level file's open begins; the value returned goes to OpenEnd (0: not timed).
        virtual uint64_t OpenBegin() { return 0; }
        virtual void OpenEnd(uint64_t begun) { (void)begun; }
    };

    /// The environment in use (null: none; no level group can be made).
    void SetEnvironment(Environment* environment);
    Environment* GetEnvironment();
}
