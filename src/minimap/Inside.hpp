// SPDX-License-Identifier: GPL-3.0-or-later
// The minimap drawn black inside a map object with no minimap tile around the player.

#pragma once

namespace wxl_modern_wmo::minimap
{
    /// Observes the client's indoor minimap draw (MinimapBlackInside on); logs only when off.
    void Install(bool on);
}
