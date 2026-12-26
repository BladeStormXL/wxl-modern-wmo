// SPDX-License-Identifier: GPL-3.0-or-later
// The counts of a map's map objects (Census.hpp): a record a root and a group in memory, a record a building of the map
// (by its name: one freed and read again is one building).

#include "bind/Census.hpp"

#include "bind/Batches.hpp"
#include "bind/Placement.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <unordered_map>

namespace wxl_modern_wmo::bind::census
{
    namespace
    {
        constexpr uint64_t kEveryMs = 60000;
        constexpr uint32_t kLastShader = 24;   ///< of the later client's map object programs
        constexpr uint32_t kNone = 0xFFFFFFFF;

        /// The blends the programs have; a file's other modes come after them.
        constexpr uint32_t kOpaque = 0, kCutOut = 1, kByAlpha = 2, kAdded = 3, kKnownBlends = 4;
        constexpr const char* kBlendNames[kKnownBlends + 1] = {"opaque", "cut out", "by alpha", "added", "other"};

        constexpr const char* kReasonNames[kReasons] = {"a shader without a program (10, 14, 22, over 24)", "a blend without a program",
                                                        "a blended batch", "a placement scaled unevenly", "a root of the client's own layout"};

        struct Material
        {
            uint8_t shader = 0, blend = 0;   ///< the file's, held at 255
        };

        struct Root
        {
            std::vector<Material> materials;
            bool stock = false;
            uint32_t groups = 0;               ///< of it in memory
            uint32_t holding[kReasons] = {};   ///< of them, those with a batch of the reason
            uint32_t building = kNone, map = 0;   ///< its place in g_buildings, on the g_map it was put there
        };

        struct Group
        {
            const client::CMapObj* root = nullptr;
            uint32_t vertices = 0, indices = 0;
            uint8_t reasons = 0;
            bool level = false;
        };

        struct Building
        {
            std::string name;
            uint32_t groups = 0;               ///< in memory at once, at most
            uint32_t holding[kReasons] = {};   ///< the same of those with the reason
            uint8_t reasons = 0;
        };

        /// What is in memory now, and the most of each there was on the map.
        struct Held
        {
            uint32_t roots = 0, groups = 0, levels = 0;
            uint64_t vertices = 0, indices = 0;

            void Raise(const Held& now)
            {
                roots = std::max(roots, now.roots), groups = std::max(groups, now.groups), levels = std::max(levels, now.levels);
                vertices = std::max(vertices, now.vertices), indices = std::max(indices, now.indices);
            }
        };

        struct Map
        {
            Held most;
            uint64_t groupsRead = 0, verticesRead = 0, indicesRead = 0;
            std::array<uint32_t, kLastShader + 2> shaders{};
            std::array<uint32_t, kKnownBlends + 1> blends{};
            std::string first[kReasons];
            uint64_t passes = 0, inView = 0;
            uint32_t inViewMost = 0;
        };

        std::unordered_map<const client::CMapObj*, Root> g_roots;
        std::unordered_map<const client::CMapObjGroup*, Group> g_groups;
        std::vector<Building> g_buildings;
        std::unordered_map<std::string, uint32_t> g_byName;
        Held g_held;
        Map g_counts;
        uint32_t g_map = 0;   ///< raised at each map left
        uint32_t g_passGroups = 0;
        bool g_inPass = false;
        uint64_t g_logAt = 0;

        uint8_t Bit(Reason reason) { return static_cast<uint8_t>(1u << static_cast<uint32_t>(reason)); }

        const char* FileOf(const client::CMapObj* root) { return static_cast<const char*>(root->m_wmoName); }

        /// The building of a root on this map, put there the first time.
        Building& BuildingOf(Root& root, const client::CMapObj* key)
        {
            if (root.building == kNone || root.map != g_map) {
                const auto [at, fresh] = g_byName.try_emplace(FileOf(key), static_cast<uint32_t>(g_buildings.size()));
                if (fresh)
                    g_buildings.push_back({at->first, 0, {}, 0});
                root.building = at->second, root.map = g_map;
            }
            return g_buildings[root.building];
        }

        void Keep(Building& building, uint8_t reasons)
        {
            for (uint32_t r = 0; r < kReasons; ++r)
                if ((reasons & ~building.reasons) >> r & 1 && g_counts.first[r].empty())
                    g_counts.first[r] = building.name;
            building.reasons |= reasons;
        }

        template <size_t N, class Name>
        std::string Shares(const std::array<uint32_t, N>& counts, Name name)
        {
            std::string out;
            for (uint32_t i = 0; i < N; ++i)
                if (counts[i])
                    out += std::format("{}{} {}", out.empty() ? "" : ", ", name(i), counts[i]);
            return out.empty() ? "none" : out;
        }

        void Log(uint32_t map, bool left)
        {
            for (const std::string& line : Lines(map, left))
                wxl::Log::Info("{}", line);
        }
    }

    uint8_t ReasonsOf(uint32_t shader, uint32_t blend)
    {
        uint8_t reasons = 0;
        if (shader == 10 || shader == 14 || shader == 22 || shader > kLastShader)
            reasons |= Bit(Reason::kShader);
        if (blend >= kKnownBlends)
            reasons |= Bit(Reason::kBlend);
        else if (blend == kByAlpha || blend == kAdded)
            reasons |= Bit(Reason::kBlended);
        return reasons;
    }

    const char* NameOf(Reason reason) { return kReasonNames[static_cast<uint32_t>(reason)]; }

    void RootRead(const client::CMapObj* root, bool newer)
    {
        RootFreed(root);
        Root& r = g_roots[root];
        r.stock = !newer;
        r.materials.resize(static_cast<size_t>(std::max(0, root->m_materialsCount)));
        for (size_t i = 0; i < r.materials.size(); ++i)
            r.materials[i] = {static_cast<uint8_t>(std::min<uint32_t>(root->m_materialList[i].m_shader, 255)),
                              static_cast<uint8_t>(std::min<uint32_t>(root->m_materialList[i].m_blendMode, 255))};
        ++g_held.roots;
        g_counts.most.Raise(g_held);
    }

    void RootFreed(const client::CMapObj* root) { g_held.roots -= static_cast<uint32_t>(g_roots.erase(root)); }

    void GroupMade(const client::CMapObjGroup* group, const client::CMapObj* root, bool level)
    {
        GroupFreed(group);
        const auto at = g_roots.find(root);
        if (at == g_roots.end())
            return;
        Root& r = at->second;
        Group g{root, static_cast<uint32_t>(std::max(0, group->m_vertexListCount)), static_cast<uint32_t>(std::max(0, group->m_indicesCount)),
                r.stock ? Bit(Reason::kStockRoot) : uint8_t{0}, level};
        for (int32_t i = 0; i < group->m_batchListCount; ++i) {
            const uint32_t material = BatchMaterial(group->m_batchList[i], root);
            if (material >= r.materials.size())
                continue;
            const Material& m = r.materials[material];
            ++g_counts.shaders[std::min<uint32_t>(m.shader, kLastShader + 1)];
            ++g_counts.blends[std::min<uint32_t>(m.blend, kKnownBlends)];
            g.reasons |= ReasonsOf(m.shader, m.blend);
        }
        g_groups[group] = g;

        ++g_held.groups, g_held.levels += level;
        g_held.vertices += g.vertices, g_held.indices += g.indices;
        g_counts.most.Raise(g_held);
        ++g_counts.groupsRead, g_counts.verticesRead += g.vertices, g_counts.indicesRead += g.indices;

        Building& building = BuildingOf(r, root);
        Keep(building, g.reasons);
        building.groups = std::max(building.groups, ++r.groups);
        for (uint32_t i = 0; i < kReasons; ++i)
            if (g.reasons >> i & 1)
                building.holding[i] = std::max(building.holding[i], ++r.holding[i]);
    }

    void GroupFreed(const client::CMapObjGroup* group)
    {
        const auto at = g_groups.find(group);
        if (at == g_groups.end())
            return;
        const Group& g = at->second;
        --g_held.groups, g_held.levels -= g.level;
        g_held.vertices -= g.vertices, g_held.indices -= g.indices;
        // Its root may be gone before it, and another read at the same address: that one has fewer groups, or none.
        if (const auto root = g_roots.find(g.root); root != g_roots.end() && root->second.groups) {
            --root->second.groups;
            for (uint32_t i = 0; i < kReasons; ++i)
                if (g.reasons >> i & 1 && root->second.holding[i])
                    --root->second.holding[i];
        }
        g_groups.erase(at);
    }

    void Placed(const client::CMapObjDef* def, const client::CMapObj* root)
    {
        if (!UnevenScale(def->m_mat))
            return;
        if (const auto at = g_roots.find(root); at != g_roots.end())
            Keep(BuildingOf(at->second, root), Bit(Reason::kScale));
    }

    void PassBegin() { g_inPass = true, g_passGroups = 0; }

    void GroupInView() { g_passGroups += g_inPass; }

    bool PassEnd(uint32_t map, uint64_t nowMs)
    {
        g_inPass = false;
        ++g_counts.passes, g_counts.inView += g_passGroups;
        g_counts.inViewMost = std::max(g_counts.inViewMost, g_passGroups);
        if (!g_logAt)
            g_logAt = nowMs + kEveryMs;
        if (nowMs < g_logAt)
            return false;
        g_logAt = nowMs + kEveryMs;
        Log(map, false);
        return true;
    }

    void MapLeft(uint32_t map)
    {
        Log(map, true);
        g_counts = {};
        g_buildings.clear();
        g_byName.clear();
        ++g_map;
        g_logAt = 0;
    }

    std::vector<std::string> Lines(uint32_t map, bool left)
    {
        const Map& c = g_counts;
        if (g_buildings.empty() && !c.inView)
            return {};
        std::vector<std::string> lines;
        const std::string head = std::format("map objects of map {} ({})", map, left ? "left" : "so far");
        lines.push_back(std::format("{}: {:.1f} placed groups in view a frame, {} at most ({} frames); {} buildings; at once at most {} roots, "
                                    "{} groups ({} of far levels), {} vertices, {} indices; read in all {} groups, {} vertices, {} indices",
                                    head, c.passes ? static_cast<double>(c.inView) / static_cast<double>(c.passes) : 0.0, c.inViewMost, c.passes,
                                    g_buildings.size(), c.most.roots, c.most.groups, c.most.levels, c.most.vertices, c.most.indices, c.groupsRead,
                                    c.verticesRead, c.indicesRead));
        lines.push_back(std::format("{}: batches read by the file's shader: {}; by its blend: {}", head,
                                    Shares(c.shaders, [](uint32_t i) { return i > kLastShader ? std::string("over 24:") : std::format("{}:", i); }),
                                    Shares(c.blends, [](uint32_t i) { return std::format("{}:", kBlendNames[i]); })));

        uint32_t kept = 0, keptGroups = 0, groups = 0;
        std::array<uint32_t, kReasons> buildings{}, reasonGroups{}, holding{};
        for (const Building& b : g_buildings) {
            groups += b.groups;
            if (!b.reasons)
                continue;
            ++kept, keptGroups += b.groups;
            for (uint32_t r = 0; r < kReasons; ++r)
                if (b.reasons >> r & 1)
                    ++buildings[r], reasonGroups[r] += b.groups, holding[r] += b.holding[r];
        }
        std::string why;
        for (uint32_t r = 0; r < kReasons; ++r)
            if (buildings[r]) {
                // A placement and a root have no group of their own at fault.
                const bool byBatch = r <= static_cast<uint32_t>(Reason::kBlended);
                why += std::format("; {}: {} ({} groups{}, the first {})", kReasonNames[r], buildings[r], reasonGroups[r],
                                   byBatch ? std::format(", {} with such a batch", holding[r]) : std::string(), c.first[r]);
            }
        lines.push_back(std::format("{}: {} of {} buildings ({} of {} groups) have what the later client's programs do not draw with the solid "
                                    "batches{}",
                                    head, kept, g_buildings.size(), keptGroups, groups, why));
        return lines;
    }
}
