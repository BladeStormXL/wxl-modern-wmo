// SPDX-License-Identifier: GPL-3.0-or-later
// The setting of the minimap drawn inside a map object. Read once at start: a change takes effect on the next launch.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoMinimapSettings
{
    /// Inside a map object with no minimap tile around the player (no tile named for its groups in the minimap translate
    /// tables), the minimap is drawn black: the client's indoor minimap is its render target cleared to black with the
    /// tiles drawn over it (wxl::offsets::CGMinimapFrame::MinimapTextureCallback), so with no tile it is meant black, yet
    /// nothing showed in Direct3D 9 and noise in the GX switch. A solid black texture is drawn in place of that target,
    /// masked and turned as the client draws its own. Off: the client's render target as it is. The log tells each map
    /// object and area group entered, with how many times the client wrote its target (`minimap inside a map object`).
    /// Read at start.
    WXL_SETTING() bool MinimapBlackInside = true;
};
