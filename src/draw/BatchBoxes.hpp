// SPDX-License-Identifier: GPL-3.0-or-later
// A batch's own box, for the frustum test the client makes of each batch (CMapObj::CullBatch). A newer file's batch
// carries no box: MOBA's first 10 bytes are zero from Legion on and the last of its six box values holds the wide
// material id (MOBA; measured: every batch of the 351 roots staged for the goblin city and its
// neighbours). The client's test then lets every such batch through. The box made here from the vertices the batch's
// indices draw holds every triangle of it, so a batch it leaves out is outside the view: nothing of what is drawn changes.
// Device-free.

#pragma once

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::draw::batchbox
{
    struct Box
    {
        float min[3];
        float max[3];
        /// false: no box (indices past the vertices, or none): the batch is never left out by it.
        bool valid;
    };

    /// A batch's indices in the group's index list.
    struct Range
    {
        uint32_t start = 0, count = 0;
    };

    /// One box per batch: the extent of the vertices its indices name (`xyz`: 3 floats a vertex).
    inline std::vector<Box> Make(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount,
                                 const Range* batches, uint32_t count)
    {
        std::vector<Box> out(count);
        for (uint32_t b = 0; b < count; ++b) {
            Box& box = out[b];
            box.valid = false;
            const Range r = batches[b];
            if (!xyz || !indices || r.count == 0 || r.start > indexCount || r.count > indexCount - r.start)
                continue;
            float lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0};
            bool any = false, bad = false;
            for (uint32_t i = r.start; i < r.start + r.count; ++i) {
                const uint32_t v = indices[i];
                if (v >= vertices) {
                    bad = true;
                    break;
                }
                const float* p = xyz + 3u * v;
                for (int k = 0; k < 3; ++k) {
                    if (!any || p[k] < lo[k]) lo[k] = p[k];
                    if (!any || p[k] > hi[k]) hi[k] = p[k];
                }
                any = true;
            }
            if (bad || !any)
                continue;
            for (int k = 0; k < 3; ++k)
                box.min[k] = lo[k], box.max[k] = hi[k];
            box.valid = true;
        }
        return out;
    }
}
