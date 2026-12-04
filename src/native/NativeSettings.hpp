// SPDX-License-Identifier: GPL-3.0-or-later
// The setting of the native path as a whole: its master switch. Read once at start: a change takes effect on the next launch.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoNativeSettings
{
    /// Read map object files of newer clients natively. Off: the client's own path, every other setting is off.
    WXL_SETTING() bool Enabled = true;
};
