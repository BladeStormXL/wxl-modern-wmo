// SPDX-License-Identifier: GPL-3.0-or-later
// The level store's environment in the tests: a level group made by the native Create, no timing.

#pragma once

#include "lod/Environment.hpp"
#include "native/Natives.hpp"

namespace lodenv
{
    class Native final : public wxl_modern_wmo::lod::Environment
    {
    public:
        void CreateGroup(wxl_modern_wmo::client::CMapObjGroup* group) override { wxl_modern_wmo::native::CMapObjGroup_Create(group, nullptr); }
    };

    inline void Install()
    {
        static Native environment;
        wxl_modern_wmo::lod::SetEnvironment(&environment);
    }
}
