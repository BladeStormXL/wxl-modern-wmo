// SPDX-License-Identifier: GPL-3.0-or-later
// Real level groups (`<group>_lodN.wmo`) of an exported content folder, read with their root: every batch's material
// exists in the root, its first texture is named by a FileDataID the TextureFilePath table lists and the folder holds
// the file of, and the group's lighting inputs are not zero (a normal list that is not all zero, vertex colours or an
// exterior group the client lights), and both baked textures of its material (texture_1, texture_2) resolve to a file the
// folder holds whose BLP carries its mip chain: the client reads a level the file lacks as black, so a far level whose
// baked texture has only its top level draws black (every `_lodN.blp` of the first export did).
//
//   wxl-modern-wmo-lod-deployment <exported folder (the one holding world\wmo)> [<TextureFilePath.db2>]   (77: no folder)

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    using Bytes = std::vector<uint8_t>;

    Bytes Read(const fs::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return Bytes(std::istreambuf_iterator<char>(in), {});
    }

    uint32_t U32(const Bytes& b, size_t at) { uint32_t v = 0; std::memcpy(&v, b.data() + at, 4); return v; }
    uint16_t U16(const Bytes& b, size_t at) { uint16_t v = 0; std::memcpy(&v, b.data() + at, 2); return v; }

    struct Chunk
    {
        std::string tag;
        size_t at, size;
    };

    /// The chunks of `bytes` between `from` and `to` (a tag is stored reversed).
    std::vector<Chunk> Chunks(const Bytes& bytes, size_t from, size_t to)
    {
        std::vector<Chunk> out;
        for (size_t o = from; o + 8 <= to && o + 8 + U32(bytes, o + 4) <= bytes.size(); o += 8 + U32(bytes, o + 4)) {
            std::string tag(reinterpret_cast<const char*>(&bytes[o]), 4);
            std::reverse(tag.begin(), tag.end());
            out.push_back({tag, o + 8, U32(bytes, o + 4)});
        }
        return out;
    }

    /// The path a FileDataID has in TextureFilePath.db2 (WDC1: records of an id and a string offset, the strings after the
    /// records; empty when the table does not give it).
    std::string PathOf(const Bytes& table, uint32_t id)
    {
        if (table.size() < 0x54 || std::memcmp(table.data(), "WDC1", 4) != 0)
            return {};
        const size_t records = U32(table, 4), size = U32(table, 12), fields = U32(table, 8);
        const size_t strings = 0x54 + fields * 4 + records * size;
        for (size_t r = 0; r < records; ++r) {
            const size_t at = 0x54 + fields * 4 + r * size;
            if (at + 8 > table.size() || U32(table, at) != id)
                continue;
            const size_t s = strings + U32(table, at + 4);
            if (s >= table.size())
                return {};
            std::string path(reinterpret_cast<const char*>(&table[s]));
            std::replace(path.begin(), path.end(), '\\', '/');
            return path;
        }
        return {};
    }

    int g_failures = 0, g_checks = 0;
    void Check(bool ok, const std::string& what)
    {
        ++g_checks;
        if (!ok) {
            ++g_failures;
            if (g_failures <= 30)
                std::printf("FAIL %s\n", what.c_str());
        }
    }
}

int main(int argc, char** argv)
{
    if (argc < 2 || !fs::exists(fs::path(argv[1]) / "world" / "wmo")) {
        std::printf("no exported folder (argument 1, the one holding world\\wmo): skipped\n");
        return 77;
    }
    const fs::path folder = argv[1];
    Bytes table;
    if (argc > 2 && fs::exists(argv[2]))
        table = Read(argv[2]);

    size_t groups = 0, roots = 0;
    uint32_t sampleBatches = 0;
    for (const fs::directory_entry& e : fs::recursive_directory_iterator(folder / "world" / "wmo")) {
        const std::string name = e.path().filename().string();
        const size_t lod = name.rfind("_lod");
        if (!e.is_regular_file() || lod == std::string::npos || name.size() < lod + 9 || name.compare(name.size() - 4, 4, ".wmo") != 0)
            continue;
        // <root>_<nnn>_lodN.wmo: the root is <root>.wmo beside it.
        const std::string group = name.substr(0, lod);
        const size_t underscore = group.rfind('_');
        if (underscore == std::string::npos)
            continue;
        const fs::path rootPath = e.path().parent_path() / (group.substr(0, underscore) + ".wmo");
        if (!fs::exists(rootPath))
            continue;
        ++groups;

        const Bytes root = Read(rootPath);
        std::vector<uint32_t> secondTexture;
        std::vector<uint32_t> firstTexture;   // each material's first named texture (texture_1, else texture_2: the four-layer shader leaves the first empty)
        for (const Chunk& c : Chunks(root, 0, root.size()))
            if (c.tag == "MOMT")
                for (size_t m = 0; m + 64 <= c.size; m += 64)
                {
                    firstTexture.push_back(U32(root, c.at + m + 12) ? U32(root, c.at + m + 12) : U32(root, c.at + m + 24));
                    secondTexture.push_back(U32(root, c.at + m + 24));
                }
        ++roots;

        const Bytes data = Read(e.path());
        const std::string who = name;
        const auto top = Chunks(data, 0, data.size());
        const auto mogp = std::find_if(top.begin(), top.end(), [](const Chunk& c) { return c.tag == "MOGP"; });
        if (mogp == top.end()) {
            Check(false, who + ": no MOGP");
            continue;
        }
        const uint32_t flags = U32(data, mogp->at + 8);
        bool normals = false, colors = false;
        std::vector<Chunk> batches;
        for (const Chunk& c : Chunks(data, mogp->at + 68, mogp->at + mogp->size)) {
            if (c.tag == "MONR")
                for (size_t k = 0; k + 4 <= c.size && !normals; k += 4)
                    normals = U32(data, c.at + k) != 0;
            else if (c.tag == "MOCV")
                colors = c.size > 0;
            else if (c.tag == "MOBA")
                for (size_t k = 0; k + 24 <= c.size; k += 24)
                    batches.push_back({"", c.at + k, 24});
        }
        Check(!batches.empty(), who + ": no batch");
        for (const Chunk& b : batches) {
            const uint8_t batchFlags = data[b.at + 22];
            const uint32_t material = (batchFlags & 0x2) ? U16(data, b.at + 10) : data[b.at + 23];
            const bool exists = material < firstTexture.size();
            Check(exists, who + ": a batch names material " + std::to_string(material) + " past the root's " + std::to_string(firstTexture.size()));
            if (!exists)
                continue;
            const uint32_t texture = firstTexture[material];
            Check(texture != 0, who + ": material " + std::to_string(material) + " names no texture");
            if (!table.empty() && texture) {
                const uint32_t id = texture;
                const auto at = std::search(table.begin(), table.end(), reinterpret_cast<const uint8_t*>(&id), reinterpret_cast<const uint8_t*>(&id) + 4);
                Check(at != table.end(), who + ": texture " + std::to_string(texture) + " is not in the TextureFilePath table");
            }
            // Both baked textures (the level's colour and its light map) exist and keep their mip chain.
            for (const uint32_t id : {texture, secondTexture[material]}) {
                if (!id || table.empty())
                    continue;
                const std::string path = PathOf(table, id);
                Check(!path.empty(), who + ": texture " + std::to_string(id) + " has no path in the table");
                if (path.empty())
                    continue;
                const fs::path file = folder / path;
                Check(fs::exists(file), who + ": " + path + " is not in the folder");
                if (!fs::exists(file))
                    continue;
                Bytes head(64);
                std::ifstream in(file, std::ios::binary);
                in.read(reinterpret_cast<char*>(head.data()), 64);
                Check(in.gcount() >= 28 && head[11] != 0,
                      who + ": " + path + " has no mip chain (hasMips 0): the client samples a missing level as black");
            }
            ++sampleBatches;
        }
        // Lighting: the client lights an exterior group (0x8) from the day's lights through the normals; else colours.
        Check(normals, who + ": normals are all zero or absent");
        Check(colors || (flags & 0x8), who + ": neither vertex colours nor an exterior group the client lights");
    }
    std::printf("lod-deployment: %zu level groups of %zu roots, %u batches, %d checks, %d failures\n", groups, roots, sampleBatches,
                g_checks, g_failures);
    if (!groups) {
        std::printf("no level group found under world\\wmo: skipped\n");
        return 77;
    }
    return g_failures ? 1 : 0;
}
