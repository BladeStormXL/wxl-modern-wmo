// SPDX-License-Identifier: GPL-3.0-or-later
// The batches drawn with a depth bias: made-up geometry (a floor, a decal on it, a layer a centimetre over it, a window
// standing up, a sheet hovering above), then the real groups of Undermine's warehouse_02 (a content folder given): the
// batches found are listed, and each has another batch's triangle under its own within the tolerance (checked by brute force,
// apart from the grid): no batch that does not lie on another is biased.

#include "Check.hpp"
#include "draw/Decals.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
    using namespace wxl_modern_wmo::draw::decals;
    using test::Check;

    struct Mesh
    {
        std::vector<float> xyz;
        std::vector<uint16_t> indices;
        std::vector<Batch> batches;

        /// A batch of the triangles (3 points each, flat arrays).
        void Add(const std::vector<float>& points, bool blended)
        {
            Batch b;
            b.start = static_cast<uint32_t>(indices.size()), b.blended = blended;
            for (size_t i = 0; i + 2 < points.size(); i += 3) {
                indices.push_back(static_cast<uint16_t>(xyz.size() / 3));
                xyz.insert(xyz.end(), points.begin() + i, points.begin() + i + 3);
            }
            b.count = static_cast<uint32_t>(indices.size()) - b.start;
            batches.push_back(b);
        }
    };

    /// A rectangle (x0, y0)-(x1, y1) at height z as two triangles, counter-clockwise from above.
    std::vector<float> Quad(float x0, float y0, float x1, float y1, float z)
    {
        return {x0, y0, z, x1, y0, z, x1, y1, z, x0, y0, z, x1, y1, z, x0, y1, z};
    }

    void Made()
    {
        Mesh m;
        // The floor: a 10 x 10 yards grid of 2 x 2 squares.
        std::vector<float> floor;
        for (int x = 0; x < 5; ++x)
            for (int y = 0; y < 5; ++y) {
                const auto q = Quad(2.0f * x, 2.0f * y, 2.0f * x + 2.0f, 2.0f * y + 2.0f, 0.0f);
                floor.insert(floor.end(), q.begin(), q.end());
            }
        m.Add(floor, false);                                   // 0 the floor
        m.Add(Quad(3, 3, 6, 6, 0.001f), true);                 // 1 a decal 1 mm over it
        std::vector<float> wall = {1, 1, 0, 1, 1, 3, 1, 4, 3, 1, 1, 0, 1, 4, 3, 1, 4, 0};
        m.Add(wall, true);                                     // 2 a window standing up
        m.Add(Quad(3, 3, 6, 6, 1.0f), true);                   // 3 a sheet hovering a yard above
        m.Add(Quad(6, 6, 9, 9, 0.01f), false);                 // 4 an opaque layer 1 cm over it
        m.Add(Quad(0, 0, 0.5f, 0.5f, 0.001f), true);           // 5 a decal covering a single triangle's worth of the floor
        const auto flags = Detect(m.xyz.data(), static_cast<uint32_t>(m.xyz.size() / 3), m.indices.data(), static_cast<uint32_t>(m.indices.size()),
                                  m.batches.data(), static_cast<uint32_t>(m.batches.size()));
        Check(flags.size() == 6 && !flags[0], "the floor is not biased: what the others lie on");
        Check(flags[1], "a blended decal 1 mm over the floor is biased");
        Check(!flags[2], "a window standing up lies on nothing");
        Check(!flags[3], "a sheet a yard above the floor lies on nothing");
        Check(flags[4], "an opaque layer 1 cm over the floor is biased (the higher of two opaque)");
        Check(flags[5], "a decal inside one triangle of the floor is biased (its triangles lie on the floor's)");
        // Lowered under the floor, a blended decal still wins (it is the one that should show).
        Mesh under;
        under.Add(floor, false);
        under.Add(Quad(3, 3, 6, 6, -0.002f), true);
        const auto below = Detect(under.xyz.data(), static_cast<uint32_t>(under.xyz.size() / 3), under.indices.data(),
                                  static_cast<uint32_t>(under.indices.size()), under.batches.data(), static_cast<uint32_t>(under.batches.size()));
        Check(below[1] && !below[0], "a blended decal 2 mm under the floor is the one biased");
        // Two lone triangles seen once do not make a decal.
        Mesh seam;
        seam.Add(Quad(0, 0, 4, 4, 0.0f), false);
        seam.Add({1, 1, 0.001f, 1.2f, 1, 0.001f, 1, 1.2f, 0.001f}, true);
        const auto lone = Detect(seam.xyz.data(), static_cast<uint32_t>(seam.xyz.size() / 3), seam.indices.data(),
                                 static_cast<uint32_t>(seam.indices.size()), seam.batches.data(), static_cast<uint32_t>(seam.batches.size()));
        Check(lone[1], "a one-triangle decal is found from both sides (its pairs count twice)");
        // The table of cells and the keyed walk give the same batches, on each mesh above and on layers scattered at random.
        auto both = [](const Mesh& mesh) {
            const auto n = static_cast<uint32_t>(mesh.xyz.size() / 3), i = static_cast<uint32_t>(mesh.indices.size()),
                       b = static_cast<uint32_t>(mesh.batches.size());
            return Detect(mesh.xyz.data(), n, mesh.indices.data(), i, mesh.batches.data(), b) ==
                   DetectByHash(mesh.xyz.data(), n, mesh.indices.data(), i, mesh.batches.data(), b);
        };
        bool same = both(m) && both(under) && both(seam);
        uint32_t seed = 12345;
        auto next = [&] { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 16777216.0f; };
        for (int round = 0; round < 50 && same; ++round) {
            Mesh r;
            const int layers = 2 + static_cast<int>(next() * 6.0f);
            for (int l = 0; l < layers; ++l) {
                std::vector<float> quads;
                const int n = 1 + static_cast<int>(next() * 40.0f);
                for (int q = 0; q < n; ++q) {
                    // Negative coordinates too, heights within and past the tolerance, some slopes.
                    const float x = next() * 60.0f - 30.0f, y = next() * 60.0f - 30.0f, w = 0.2f + next() * 5.0f, h = 0.2f + next() * 5.0f;
                    const float z = static_cast<float>(static_cast<int>(next() * 3.0f)) + (next() - 0.5f) * 0.06f;
                    auto quad = Quad(x, y, x + w, y + h, z);
                    if (next() < 0.2f)
                        quad[2] += next() * 0.5f;
                    quads.insert(quads.end(), quad.begin(), quad.end());
                }
                r.Add(quads, next() < 0.5f);
            }
            same = both(r);
        }
        Check(same, "the table of cells finds the same batches as the keyed walk (the meshes above, 50 random stacks of layers)");
    }

    using Bytes = std::vector<uint8_t>;
    uint32_t U32(const Bytes& b, size_t at)
    {
        uint32_t v;
        std::memcpy(&v, &b[at], 4);
        return v;
    }
    uint16_t U16(const Bytes& b, size_t at)
    {
        uint16_t v;
        std::memcpy(&v, &b[at], 2);
        return v;
    }
    float F32(const Bytes& b, size_t at)
    {
        float v;
        std::memcpy(&v, &b[at], 4);
        return v;
    }
    Bytes Read(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        return f ? Bytes(std::istreambuf_iterator<char>(f), {}) : Bytes{};
    }
    struct Chunk
    {
        std::string tag;
        size_t at, size;
    };
    std::vector<Chunk> Chunks(const Bytes& b, size_t at, size_t end)
    {
        std::vector<Chunk> out;
        while (at + 8 <= end && at + 8 <= b.size()) {
            const size_t size = U32(b, at + 4);
            out.push_back({std::string{static_cast<char>(b[at + 3]), static_cast<char>(b[at + 2]), static_cast<char>(b[at + 1]), static_cast<char>(b[at])}, at + 8, size});
            at += 8 + size;
        }
        return out;
    }

    int Real(const std::string& folder)
    {
        const std::string base = folder + "/world/wmo/expansion10/goblin/11go_goblin_warehouse_02";
        const Bytes root = Read(base + ".wmo");
        if (root.empty()) {
            std::printf("warehouse_02 not in the folder: skipped\n");
            return 77;
        }
        std::vector<uint32_t> blend;   // by material
        for (const Chunk& c : Chunks(root, 0, root.size()))
            if (c.tag == "MOMT")
                for (size_t i = 0; i < c.size / 64; ++i)
                    blend.push_back(U32(root, c.at + 64 * i + 8));
        uint32_t total = 0, flagged = 0;
        for (int g = 0; g < 3; ++g) {
            char name[16];
            std::snprintf(name, sizeof name, "_%03d.wmo", g);
            const Bytes file = Read(base + name);
            if (file.empty())
                continue;
            size_t movt = 0, movi = 0, moba = 0, sizeT = 0, sizeI = 0, sizeB = 0;
            for (const Chunk& top : Chunks(file, 0, file.size()))
                if (top.tag == "MOGP")
                    for (const Chunk& c : Chunks(file, top.at + 68, top.at + top.size)) {
                        if (c.tag == "MOVT" && !movt)
                            movt = c.at, sizeT = c.size;
                        if (c.tag == "MOVI" && !movi)
                            movi = c.at, sizeI = c.size;
                        if (c.tag == "MOBA" && !moba)
                            moba = c.at, sizeB = c.size;
                    }
            if (!movt || !movi || !moba)
                continue;
            std::vector<float> xyz(sizeT / 4);
            for (size_t i = 0; i < xyz.size(); ++i)
                xyz[i] = F32(file, movt + 4 * i);
            std::vector<uint16_t> indices(sizeI / 2);
            for (size_t i = 0; i < indices.size(); ++i)
                indices[i] = U16(file, movi + 2 * i);
            std::vector<Batch> batches;
            std::vector<uint32_t> materials;
            for (size_t i = 0; i < sizeB / 24; ++i) {
                const size_t o = moba + 24 * i;
                uint32_t material = file[o + 23];
                if (file[o + 22] & 2)
                    material = U16(file, o + 10);
                batches.push_back({U32(file, o + 12), U16(file, o + 16), material < blend.size() && blend[material] != 0});
                materials.push_back(material);
            }
            const auto flags = Detect(xyz.data(), static_cast<uint32_t>(xyz.size() / 3), indices.data(), static_cast<uint32_t>(indices.size()),
                                      batches.data(), static_cast<uint32_t>(batches.size()));
            // Independent check: a flagged batch has a triangle on another batch's (flat, same normal, within the tolerance).
            auto flat = [&](size_t t, float* n, float* c) {
                float p[3][3];
                for (int k = 0; k < 3; ++k)
                    for (int a = 0; a < 3; ++a)
                        p[k][a] = xyz[3 * indices[t + k] + a];
                const float u[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, v[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
                n[0] = u[1] * v[2] - u[2] * v[1], n[1] = u[2] * v[0] - u[0] * v[2], n[2] = u[0] * v[1] - u[1] * v[0];
                const float len = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                if (len < 1e-9f)
                    return false;
                for (int a = 0; a < 3; ++a)
                    n[a] /= len, c[a] = (p[0][a] + p[1][a] + p[2][a]) / 3.0f;
                return std::fabs(n[2]) >= kFlat;
            };
            for (size_t b = 0; b < batches.size(); ++b) {
                ++total;
                if (!flags[b])
                    continue;
                ++flagged;
                std::printf("     group %d batch %zu material %u (%s) is biased\n", g, b, materials[b], batches[b].blended ? "blended" : "opaque");
                bool partner = false;
                for (uint32_t t = batches[b].start; t + 2 < batches[b].start + batches[b].count && !partner; t += 3) {
                    float n[3], c[3];
                    if (!flat(t, n, c))
                        continue;
                    for (size_t o = 0; o < batches.size() && !partner; ++o) {
                        if (o == b)
                            continue;
                        for (uint32_t u = batches[o].start; u + 2 < batches[o].start + batches[o].count && !partner; u += 3) {
                            float m[3], d[3];
                            if (!flat(u, m, d) || n[0] * m[0] + n[1] * m[1] + n[2] * m[2] < 0.995f)
                                continue;
                            if (std::fabs(c[0] - d[0]) > 40.0f || std::fabs(c[1] - d[1]) > 40.0f)
                                continue;
                            float p[3][3];
                            for (int k = 0; k < 3; ++k)
                                for (int a = 0; a < 3; ++a)
                                    p[k][a] = xyz[3 * indices[u + k] + a];
                            auto side = [](const float* a, const float* bb, const float* cc) { return (a[0] - cc[0]) * (bb[1] - cc[1]) - (bb[0] - cc[0]) * (a[1] - cc[1]); };
                            const float s1 = side(c, p[0], p[1]), s2 = side(c, p[1], p[2]), s3 = side(c, p[2], p[0]);
                            if ((s1 < 0 || s2 < 0 || s3 < 0) && (s1 > 0 || s2 > 0 || s3 > 0))
                                continue;
                            const float zb = p[0][2] - (m[0] * (c[0] - p[0][0]) + m[1] * (c[1] - p[0][1])) / m[2];
                            partner = std::fabs(c[2] - zb) <= kTolerance;
                        }
                    }
                }
                Check(partner, ("group " + std::to_string(g) + " batch " + std::to_string(b) + ": a triangle of the biased batch lies on another batch's").c_str());
            }
        }
        std::printf("warehouse_02: %u batches, %u biased\n", total, flagged);
        Check(flagged >= 2, "the warehouse's decals and layers are found (at least two batches)");
        return 0;
    }
}

namespace
{
    /// Every group of the roots named: the table of cells against the keyed walk, the same batches, and the time of each.
    void RealSame(const std::string& folder, bool every)
    {
        static const char* const kRoots[] = {"11go_goblin_warehouse_02", "11go_goblin_bilgewater_headquarters", "11go_goblin_steamwheedle_headquarters",
                                             "11go_goblin_ventureco_headquarters", "11go_goblin_blackwater_headquarters",
                                             "11go_goblin_gallagioloyaltybuilding", "11go_goblin_depot_01", "11go_goblin_building_06"};
        using Clock = std::chrono::steady_clock;
        double msTable = 0.0, msHash = 0.0, worstTable = 0.0, worstHash = 0.0;
        uint32_t groups = 0, differ = 0;
        // The roots named, or with `every` each root of the goblin folder (a name without a group's or a level's suffix).
        std::vector<std::string> names(std::begin(kRoots), std::end(kRoots));
        if (every) {
            names.clear();
            std::error_code error;
            for (const auto& entry : std::filesystem::directory_iterator(folder + "/world/wmo/expansion10/goblin", error)) {
                const std::string file = entry.path().filename().string();
                if (file.size() < 5 || file.substr(file.size() - 4) != ".wmo" || file.find("_lod") != std::string::npos)
                    continue;
                const std::string stem = file.substr(0, file.size() - 4);
                const bool group = stem.size() > 4 && stem[stem.size() - 4] == '_' && std::isdigit(static_cast<unsigned char>(stem[stem.size() - 1])) &&
                                   std::isdigit(static_cast<unsigned char>(stem[stem.size() - 2])) && std::isdigit(static_cast<unsigned char>(stem[stem.size() - 3]));
                if (!group)
                    names.push_back(stem);
            }
        }
        for (const std::string& name : names) {
            const std::string base = folder + "/world/wmo/expansion10/goblin/" + name;
            const Bytes root = Read(base + ".wmo");
            if (root.empty())
                continue;
            std::vector<uint32_t> blend;
            for (const Chunk& c : Chunks(root, 0, root.size()))
                if (c.tag == "MOMT")
                    for (size_t i = 0; i < c.size / 64; ++i)
                        blend.push_back(U32(root, c.at + 64 * i + 8));
            for (int g = 0; g < 512; ++g) {
                char suffix[16];
                std::snprintf(suffix, sizeof suffix, "_%03d.wmo", g);
                const Bytes file = Read(base + suffix);
                if (file.empty())
                    break;
                size_t movt = 0, movi = 0, moba = 0, sizeT = 0, sizeI = 0, sizeB = 0;
                for (const Chunk& top : Chunks(file, 0, file.size()))
                    if (top.tag == "MOGP")
                        for (const Chunk& c : Chunks(file, top.at + 68, top.at + top.size)) {
                            if (c.tag == "MOVT" && !movt)
                                movt = c.at, sizeT = c.size;
                            if (c.tag == "MOVI" && !movi)
                                movi = c.at, sizeI = c.size;
                            if (c.tag == "MOBA" && !moba)
                                moba = c.at, sizeB = c.size;
                        }
                if (!movt || !movi || !moba)
                    continue;
                std::vector<float> xyz(sizeT / 4);
                for (size_t i = 0; i < xyz.size(); ++i)
                    xyz[i] = F32(file, movt + 4 * i);
                std::vector<uint16_t> indices(sizeI / 2);
                for (size_t i = 0; i < indices.size(); ++i)
                    indices[i] = U16(file, movi + 2 * i);
                std::vector<Batch> batches;
                for (size_t i = 0; i < sizeB / 24; ++i) {
                    const size_t o = moba + 24 * i;
                    uint32_t material = file[o + 23];
                    if (file[o + 22] & 2)
                        material = U16(file, o + 10);
                    batches.push_back({U32(file, o + 12), U16(file, o + 16), material < blend.size() && blend[material] != 0});
                }
                const auto n = static_cast<uint32_t>(xyz.size() / 3), ic = static_cast<uint32_t>(indices.size()), bc = static_cast<uint32_t>(batches.size());
                // The least of three runs of each (other work on the machine put aside).
                std::vector<uint8_t> table, hash;
                double a = 1e9, b = 1e9;
                for (int run = 0; run < 3; ++run) {
                    const auto t0 = Clock::now();
                    table = Detect(xyz.data(), n, indices.data(), ic, batches.data(), bc);
                    const auto t1 = Clock::now();
                    hash = DetectByHash(xyz.data(), n, indices.data(), ic, batches.data(), bc);
                    const auto t2 = Clock::now();
                    a = std::min(a, std::chrono::duration<double, std::milli>(t1 - t0).count());
                    b = std::min(b, std::chrono::duration<double, std::milli>(t2 - t1).count());
                }
                msTable += a, msHash += b, worstTable = a > worstTable ? a : worstTable, worstHash = b > worstHash ? b : worstHash;
                ++groups;
                differ += table != hash;
            }
        }
        if (!groups)
            return;
        std::printf("%u groups of %zu roots: the table of cells %.2f ms in all (worst %.2f), the keyed walk %.2f ms (worst %.2f)\n", groups,
                    names.size(), msTable, worstTable, msHash, worstHash);
        Check(differ == 0, "the table of cells finds the same batches as the keyed walk in every group of the roots read");
    }
}

int main(int argc, char** argv)
{
    Made();
    // A second argument: every root of the folder, not the few named.
    if (argc > 1 && argv[1][0])
        RealSame(argv[1], argc > 2);
    const int real = argc > 1 && argv[1][0] ? Real(argv[1]) : 77;
    const int result = test::Result();
    return result ? result : real;
}
