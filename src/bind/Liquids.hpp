// SPDX-License-Identifier: GPL-3.0-or-later
// Whether the client's liquid tables hold a liquid type: what a group's liquid needs before the client reads it.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// A LiquidType row and its LiquidMaterial row in the client's tables.
    bool KnownLiquidType(uint32_t type);

    /// Replaces the check (tests, where the client's tables are not loaded); null: the client's tables.
    using LiquidCheck = bool (*)(uint32_t type);
    void SetLiquidCheck(LiquidCheck check);
}
