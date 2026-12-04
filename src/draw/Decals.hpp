// SPDX-License-Identifier: GPL-3.0-or-later
// The batches of a map object group that lie on another batch's surface (a crack or stain laid a hair over a floor,
// two floor layers a centimetre apart): the ones the client's depth buffer cannot tell apart from what they lie on, which
// are drawn with a depth bias so that they win. Found from the group's geometry, once, device-free.

#pragma once

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::draw::decals
{
    /// A batch: its indices (start, count) and whether its material blends (blend mode other than 0).
    struct Batch
    {
        uint32_t start = 0, count = 0;
        bool blended = false;
    };

    inline constexpr float kTolerance = 0.02f;   ///< yards between two surfaces still taken as one (about 2 cm)
    inline constexpr uint32_t kMinPairs = 2;     ///< overlapping triangle pairs for a batch to count (a lone seam is not a decal)
    inline constexpr float kFlat = 0.9f;         ///< |normal z| from which a triangle is looked at (floors, roofs, shelves)

    /// For each batch, whether it is to be drawn nearer: a triangle of one batch lies on one of another within kTolerance
    /// (centroid inside the other, same normal), and the batch is the one that should show: the blended one of the two, else
    /// the higher (else the later). `xyz` are the vertices (3 floats each), `indices` the group's 16-bit triangle list.
    /// The triangles are laid in a grid of 2-yard cells by their centroid and each is looked at with those of the other
    /// batches in its cell and the eight around; the cells are a table over the group's extent, and of a cell's
    /// triangles only those facing the same way and at a height the tolerance can reach are looked at (the others can
    /// never count).
    std::vector<uint8_t> Detect(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount, const Batch* batches,
                                uint32_t count);

    /// The same answer with the cells looked up by key and every triangle of each cell looked at (the first way, some ten
    /// times slower on a large group): what Detect falls back to for an extent past its table, and what the tests hold
    /// it to.
    std::vector<uint8_t> DetectByHash(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount, const Batch* batches,
                                      uint32_t count);
}
