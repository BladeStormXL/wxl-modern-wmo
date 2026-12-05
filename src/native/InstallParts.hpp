// SPDX-License-Identifier: GPL-3.0-or-later
// What the installer's parts share: a whole replacement or a wrap attached or logged, and the parts' own installers.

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

    /// A wrap attached with its trampoline: `original`, the client's function the wrap passes on to, becomes the
    /// hook's original.
    template <class H, class F>
    bool Wrap(H& hook, const char* name, uintptr_t address, F* with, F*& original)
    {
        if (!hook.Attach(name, address, with)) {
            wxl::Log::Warn("{}: not wrapped", name);
            return false;
        }
        original = hook.Original();
        return true;
    }

    /// The client's BSP queries at a group's face size (InstallQueries.cpp); false when a part is missing.
    bool InstallWidePolys();
}
