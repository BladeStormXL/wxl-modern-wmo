// SPDX-License-Identifier: GPL-3.0-or-later
// Coplanar batches of a group, found with a grid over the flat triangles.

#include "draw/Decals.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace wxl_modern_wmo::draw::decals
{
    namespace
    {
        struct Tri
        {
            float p[3][3];
            float n[3];
            float c[3];
            uint32_t batch;
        };

        constexpr float kCell = 2.0f;
        /// The grid's cells are held as a table while they are not many more than the triangles (a table over a wide,
        /// nearly empty extent costs more to make than the keyed walk): up to this many cells a triangle, plus a few.
        constexpr uint64_t kCellsATriangle = 8, kCellsSpare = 1024;

        uint64_t Key(int32_t x, int32_t y)
        {
            return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y);
        }

        int32_t Cell(float v) { return static_cast<int32_t>(std::floor(v / kCell)); }

        bool Inside(const float* pt, const Tri& t)
        {
            auto side = [](const float* a, const float* b, const float* c) { return (a[0] - c[0]) * (b[1] - c[1]) - (b[0] - c[0]) * (a[1] - c[1]); };
            const float s1 = side(pt, t.p[0], t.p[1]), s2 = side(pt, t.p[1], t.p[2]), s3 = side(pt, t.p[2], t.p[0]);
            return !((s1 < 0 || s2 < 0 || s3 < 0) && (s1 > 0 || s2 > 0 || s3 > 0));
        }

        /// The flat triangles of every batch (|normal z| from kFlat), with their normal and centroid.
        std::vector<Tri> FlatTriangles(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount, const Batch* batches,
                                       uint32_t count)
        {
            std::vector<Tri> tris;
            tris.reserve(indexCount / 12 + 16);
            for (uint32_t b = 0; b < count; ++b) {
                const uint32_t end = std::min(batches[b].start + batches[b].count, indexCount);
                for (uint32_t i = batches[b].start; i + 2 < end; i += 3) {
                    if (indices[i] >= vertices || indices[i + 1] >= vertices || indices[i + 2] >= vertices)
                        continue;
                    Tri t;
                    for (int k = 0; k < 3; ++k)
                        for (int a = 0; a < 3; ++a)
                            t.p[k][a] = xyz[3 * indices[i + k] + a];
                    const float ux = t.p[1][0] - t.p[0][0], uy = t.p[1][1] - t.p[0][1], uz = t.p[1][2] - t.p[0][2];
                    const float vx = t.p[2][0] - t.p[0][0], vy = t.p[2][1] - t.p[0][1], vz = t.p[2][2] - t.p[0][2];
                    float n[3] = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
                    // Far from flat (|z| under 0.894 of the length, where kFlat asks 0.9): left out before the root
                    // and the division, which would leave it out too.
                    const float squared = n[0] * n[0] + n[1] * n[1] + n[2] * n[2];
                    if (n[2] * n[2] < 0.8f * squared)
                        continue;
                    const float len = std::sqrt(squared);
                    if (len < 1e-9f || std::fabs(n[2] / len) < kFlat)
                        continue;
                    for (int a = 0; a < 3; ++a)
                        t.n[a] = n[a] / len, t.c[a] = (t.p[0][a] + t.p[1][a] + t.p[2][a]) / 3.0f;
                    t.batch = b;
                    tris.push_back(t);
                }
            }
            return tris;
        }

        /// The pair of a triangle `a` and a triangle `b` of another batch near it: counted for the batch that should show
        /// when `a`'s centroid lies on `b` (same normal, inside it, within kTolerance of its plane).
        inline void Pair(const Tri& a, const Tri& b, const Batch* batches, uint32_t* pairs)
        {
            if (b.batch == a.batch)
                return;
            if (a.n[0] * b.n[0] + a.n[1] * b.n[1] + a.n[2] * b.n[2] < 0.995f || !Inside(a.c, b))
                return;
            // The height of b's plane over a's centroid.
            const float zb = b.p[0][2] - (b.n[0] * (a.c[0] - b.p[0][0]) + b.n[1] * (a.c[1] - b.p[0][1])) / b.n[2];
            const float dz = a.c[2] - zb;
            if (std::fabs(dz) > kTolerance)
                return;
            // Who should show: the blended one, else the higher, else the later.
            const bool ba = batches[a.batch].blended, bb = batches[b.batch].blended;
            uint32_t winner;
            if (ba != bb)
                winner = ba ? a.batch : b.batch;
            else if (std::fabs(dz) > 1e-5f)
                winner = dz > 0 ? a.batch : b.batch;
            else
                winner = std::max(a.batch, b.batch);
            ++pairs[winner];
        }

        std::vector<uint8_t> Flags(const std::vector<uint32_t>& pairs)
        {
            std::vector<uint8_t> flagged(pairs.size(), 0);
            for (size_t b = 0; b < pairs.size(); ++b)
                flagged[b] = pairs[b] >= kMinPairs;
            return flagged;
        }

        /// The cells looked up by key: any extent.
        std::vector<uint8_t> ByHash(const std::vector<Tri>& tris, const Batch* batches, uint32_t count)
        {
            std::unordered_map<uint64_t, std::vector<uint32_t>> grid;
            for (uint32_t k = 0; k < tris.size(); ++k)
                grid[Key(Cell(tris[k].c[0]), Cell(tris[k].c[1]))].push_back(k);

            std::vector<uint32_t> pairs(count, 0);
            for (const Tri& a : tris) {
                const int32_t cx = Cell(a.c[0]), cy = Cell(a.c[1]);
                for (int32_t dx = -1; dx <= 1; ++dx)
                    for (int32_t dy = -1; dy <= 1; ++dy) {
                        const auto it = grid.find(Key(cx + dx, cy + dy));
                        if (it == grid.end())
                            continue;
                        for (const uint32_t j : it->second)
                            Pair(a, tris[j], batches, pairs.data());
                    }
            }
            return Flags(pairs);
        }
    }

    std::vector<uint8_t> DetectByHash(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount, const Batch* batches,
                                      uint32_t count)
    {
        if (count < 2 || !xyz || !indices)
            return std::vector<uint8_t>(count, 0);
        const std::vector<Tri> tris = FlatTriangles(xyz, vertices, indices, indexCount, batches, count);
        if (tris.size() < 2)
            return std::vector<uint8_t>(count, 0);
        return ByHash(tris, batches, count);
    }

    std::vector<uint8_t> Detect(const float* xyz, uint32_t vertices, const uint16_t* indices, uint32_t indexCount, const Batch* batches,
                                uint32_t count)
    {
        if (count < 2 || !xyz || !indices)
            return std::vector<uint8_t>(count, 0);
        const std::vector<Tri> tris = FlatTriangles(xyz, vertices, indices, indexCount, batches, count);
        if (tris.size() < 2)
            return std::vector<uint8_t>(count, 0);

        // The same cells as the keyed walk's (the centroid's floor by kCell), held as a table over their extent. A pair
        // counts only when the two normals agree within 0.995 and the first's centroid is within kTolerance of the
        // second's plane, so most of a cell's triangles can be passed without a look:
        // - by the way they face: both normals have |z| >= kFlat, so two facing opposite ways have a dot under -0.6;
        // - by their height: the second's centroid is on its plane and less than 4 yards from the first's in x and in y
        //   (its cell is the first's or one around), so its plane at the first's centroid is within slope x 5.66 yards of
        //   its own centroid's height, the slope being sqrt(nx^2 + ny^2) / |nz|, at most 0.485 for a flat triangle. A
        //   level triangle (slope up to kLevelSlope) is therefore within kLevelWindow of the first's height, any other
        //   within kSlopedWindow (both bounds hold a centimetre of slack over the floats' rounding).
        // Each cell keeps its triangles in four runs (facing up or down, level or sloped), each sorted by height; a
        // triangle is looked at with the triangles of its own facing whose height is within the run's window. The pairs
        // left out can never count, so the counts and the batches found are the keyed walk's.
        constexpr float kLevelSlope = 0.001f, kLevelWindow = 0.05f, kSlopedWindow = 3.0f;
        int32_t minX = Cell(tris[0].c[0]), maxX = minX, minY = Cell(tris[0].c[1]), maxY = minY;
        std::vector<int32_t> cellX(tris.size()), cellY(tris.size());
        for (size_t k = 0; k < tris.size(); ++k) {
            cellX[k] = Cell(tris[k].c[0]), cellY[k] = Cell(tris[k].c[1]);
            minX = std::min(minX, cellX[k]), maxX = std::max(maxX, cellX[k]);
            minY = std::min(minY, cellY[k]), maxY = std::max(maxY, cellY[k]);
        }
        const uint64_t nx = static_cast<uint64_t>(static_cast<int64_t>(maxX) - minX + 1), ny = static_cast<uint64_t>(static_cast<int64_t>(maxY) - minY + 1);
        if (nx > 0xFFFFFFFFull || ny > 0xFFFFFFFFull || nx * ny > kCellsATriangle * tris.size() + kCellsSpare)
            return ByHash(tris, batches, count);
        const uint32_t cells = static_cast<uint32_t>(nx * ny), width = static_cast<uint32_t>(ny);
        // A run: the cell, then facing down (2), then sloped (1).
        auto runOf = [&](size_t k) {
            const Tri& t = tris[k];
            const uint32_t cell = static_cast<uint32_t>(cellX[k] - minX) * width + static_cast<uint32_t>(cellY[k] - minY);
            const bool down = t.n[2] < 0.0f;
            const bool sloped = !(std::sqrt(t.n[0] * t.n[0] + t.n[1] * t.n[1]) <= kLevelSlope * std::fabs(t.n[2]));
            return cell * 4 + (down ? 2u : 0u) + (sloped ? 1u : 0u);
        };
        std::vector<uint32_t> run(tris.size()), start(static_cast<size_t>(cells) * 4 + 1, 0);
        for (size_t k = 0; k < tris.size(); ++k) {
            run[k] = runOf(k);
            ++start[run[k] + 1];
        }
        for (size_t r = 0; r < static_cast<size_t>(cells) * 4; ++r)
            start[r + 1] += start[r];
        struct Entry
        {
            float z;
            uint32_t tri;
        };
        std::vector<Entry> order(tris.size());
        {
            std::vector<uint32_t> fill(start.begin(), start.end() - 1);
            for (size_t k = 0; k < tris.size(); ++k)
                order[fill[run[k]]++] = {tris[k].c[2], static_cast<uint32_t>(k)};
        }
        for (size_t r = 0; r < static_cast<size_t>(cells) * 4; ++r)
            if (start[r + 1] - start[r] > 1)
                std::sort(order.begin() + start[r], order.begin() + start[r + 1], [](const Entry& a, const Entry& b) { return a.z < b.z; });
        // The triangles laid in that order, with their heights and batches side by side: a run's candidates are read in a row.
        std::vector<Tri> laid(tris.size());
        std::vector<float> heights(tris.size());
        std::vector<uint32_t> batchOf(tris.size());
        for (size_t i = 0; i < order.size(); ++i) {
            laid[i] = tris[order[i].tri];
            heights[i] = order[i].z, batchOf[i] = laid[i].batch;
        }

        // Each run of a cell against each run of the same facing in the cell and the eight around: both are sorted by
        // height, so the window of the second follows the first's triangles without a search.
        std::vector<uint32_t> pairs(count, 0);
        for (uint32_t cell = 0; cell < cells; ++cell) {
            if (start[static_cast<size_t>(cell) * 4] == start[static_cast<size_t>(cell) * 4 + 4])
                continue;
            const int64_t cx = cell / width, cy = cell % width;
            const int64_t x0 = std::max<int64_t>(cx - 1, 0), x1 = std::min<int64_t>(cx + 1, static_cast<int64_t>(nx) - 1);
            const int64_t y0 = std::max<int64_t>(cy - 1, 0), y1 = std::min<int64_t>(cy + 1, static_cast<int64_t>(ny) - 1);
            for (uint32_t own = 0; own < 4; ++own) {
                const uint32_t ownFirst = start[static_cast<size_t>(cell) * 4 + own], ownLast = start[static_cast<size_t>(cell) * 4 + own + 1];
                if (ownFirst == ownLast)
                    continue;
                const uint32_t facing = own & 2u;
                for (int64_t x = x0; x <= x1; ++x)
                    for (int64_t y = y0; y <= y1; ++y) {
                        const size_t near = (static_cast<size_t>(x) * width + static_cast<size_t>(y)) * 4 + facing;
                        for (uint32_t sloped = 0; sloped < 2; ++sloped) {
                            const uint32_t first = start[near + sloped], last = start[near + sloped + 1];
                            if (first == last)
                                continue;
                            const float window = sloped ? kSlopedWindow : kLevelWindow;
                            if (heights[first] > heights[ownLast - 1] + window || heights[last - 1] < heights[ownFirst] - window)
                                continue;
                            uint32_t from = first;
                            for (uint32_t i = ownFirst; i < ownLast; ++i) {
                                const float low = heights[i] - window, high = heights[i] + window;
                                while (from != last && heights[from] < low)
                                    ++from;
                                if (from == last)
                                    break;
                                const Tri& a = laid[i];
                                for (uint32_t at = from; at != last && heights[at] <= high; ++at)
                                    if (batchOf[at] != a.batch)
                                        Pair(a, laid[at], batches, pairs.data());
                            }
                        }
                    }
            }
        }
        return Flags(pairs);
    }
}
