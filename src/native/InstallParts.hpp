// SPDX-License-Identifier: GPL-3.0-or-later
// What the installer's parts share: a whole replacement attached or logged, and the parts' own installers.

#pragma once

#include "wxl/Log.hpp"

#include <cstdint>

namespace wxl_modern_wmo::install
{
    template <class H, class F>
    bool Replace(H& hook, const char* name, uintptr_t address, F* with)
    {
        if (hook.Attach(name, address, with))
            return true;
        wxl::Log::Warn("{}: not replaced", name);
        return false;
    }

    /// The client's BSP queries at a group's face size (InstallQueries.cpp); false when a part is missing.
    bool InstallWidePolys();

    /// The minimap drawn black inside a map object with no minimap tile around the player (MinimapInside.cpp).
    void InstallMinimapInside(bool on);
}
