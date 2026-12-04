// SPDX-License-Identifier: GPL-3.0-or-later
// A batch's material: newer files keep it as a u16 where the client's box ended (flag 0x2), the client's own in
// the byte after the flags.

#pragma once

#include "gen/Types.gen.hpp"

#include "wxl/formats/WmoFormat.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    inline uint32_t MaterialOf(const gen::SMOBatch& batch)
    {
        return (batch.m_flags & wxl::formats::wmo::kBatchFlagWideMaterial) ? static_cast<uint16_t>(batch.m_tz) : batch.m_texture;
    }
}
