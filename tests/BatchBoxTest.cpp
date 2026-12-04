// SPDX-License-Identifier: GPL-3.0-or-later
// A batch's own box (draw/BatchBoxes.hpp): the extent of the vertices its indices draw, none where they run past the
// vertices or the index list.

#include "Check.hpp"
#include "draw/BatchBoxes.hpp"

#include <vector>

namespace
{
    using namespace wxl_modern_wmo::draw::batchbox;
    using test::Check;

    bool Is(const Box& b, float x0, float y0, float z0, float x1, float y1, float z1)
    {
        return b.valid && b.min[0] == x0 && b.min[1] == y0 && b.min[2] == z0 && b.max[0] == x1 && b.max[1] == y1 && b.max[2] == z1;
    }
}

int main()
{
    // Two quads far apart, a batch each, and a third batch drawing a triangle of each.
    const std::vector<float> xyz = {
        0, 0, 0,  1, 0, 0,  1, 1, 0,  0, 1, 0,           // 0-3: a quad at the origin
        100, 50, 10,  101, 50, 10,  101, 51, 12,  100, 51, 12,   // 4-7: a quad away from it
    };
    const std::vector<uint16_t> idx = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 0, 1, 2, 4, 5, 6};
    {
        const Range batches[] = {{0, 6}, {6, 6}, {12, 6}};
        const auto boxes = Make(xyz.data(), 8, idx.data(), static_cast<uint32_t>(idx.size()), batches, 3);
        Check(boxes.size() == 3, "one box a batch");
        Check(Is(boxes[0], 0, 0, 0, 1, 1, 0), "the first batch: its quad's extent, nothing of the other");
        Check(Is(boxes[1], 100, 50, 10, 101, 51, 12), "the second: the far quad alone");
        Check(Is(boxes[2], 0, 0, 0, 101, 51, 12), "a batch drawing both: both");
    }
    {
        const std::vector<uint16_t> bad = {0, 1, 9};
        const Range batches[] = {{0, 3}};
        Check(!Make(xyz.data(), 8, bad.data(), 3, batches, 1)[0].valid, "an index past the vertices: no box (never left out)");
    }
    {
        const Range batches[] = {{12, 12}, {0, 0}};
        const auto boxes = Make(xyz.data(), 8, idx.data(), static_cast<uint32_t>(idx.size()), batches, 2);
        Check(!boxes[0].valid, "indices past the list: no box");
        Check(!boxes[1].valid, "no index: no box");
    }
    Check(!Make(nullptr, 0, nullptr, 0, nullptr, 0).size(), "no batch: no box");
    return test::Result();
}
