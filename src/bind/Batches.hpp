// SPDX-License-Identifier: GPL-3.0-or-later
// A batch's material: newer files keep it as a u16 where the client's box ended (flag 0x2), the client's own in
// the byte after the flags.

#pragma once

#include "client/Types.hpp"

#include "wxl/formats/WmoFormat.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    inline uint32_t MaterialOf(const client::SMOBatch& batch)
    {
        return (batch.m_flags & wxl::formats::wmo::kBatchFlagWideMaterial) ? static_cast<uint16_t>(batch.m_tz) : batch.m_texture;
    }

    /// The material a batch draws with: its wide id where a newer file keeps it (one its root lacks reads the first), else
    /// the client's byte.
    inline uint32_t BatchMaterial(const client::SMOBatch& batch, const client::CMapObj* root)
    {
        if (!(batch.m_flags & wxl::formats::wmo::kBatchFlagWideMaterial))
            return batch.m_texture;
        const uint32_t material = MaterialOf(batch);
        return material < static_cast<uint32_t>(root->m_materialsCount) ? material : 0;
    }
}
