// SPDX-License-Identifier: GPL-3.0-or-later
// A newer root's ambient colour: its global ambient volume (MAVG) in place of the header's, as newer clients take it.

#pragma once

#include "client/Types.hpp"

namespace wxl_modern_wmo::bind
{
    /// After the client has set the root's ambient colour from its header: the MAVG entry of the default doodad set
    /// (else the first) gives it instead. Nothing for a root without MAVG.
    void ApplyGlobalAmbient(client::CMapObj* root);
}
