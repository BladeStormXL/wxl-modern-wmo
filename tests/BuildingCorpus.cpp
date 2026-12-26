// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings of real files as a renderer is told of them (wxl.gxbuilding): every root of a folder, its groups and its far
// levels, read by the native loads, then told; every one is taken by the rules, every picture has an extension; those not told
// are counted by reason. WXL_CORPUS_DIR: the folder; WXL_LISTFILE: its files' names by FileDataID. Skipped without them.

#include "BuildingLoad.hpp"
#include "BuildingRenderer.hpp"

#include "bind/Batches.hpp"
#include "building/Colours.hpp"
#include "building/LevelAmbient.hpp"
#include "building/Message.hpp"
#include "wxl/formats/Chunks.hpp"
#include "wxl/formats/FileDataIds.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>

namespace
{
    using namespace building_load;
    using test::Check;
    namespace r = building_renderer;
    namespace fs = std::filesystem;
    using wxl::formats::Tag;

    wxl::formats::FdidIndex g_index;
    const char* IndexName(uint32_t id) { return g_index.Name(id); }

    std::string Lower(std::string s)
    {
        for (char& c : s)
            c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }
    Bytes Read(const fs::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return Bytes((std::istreambuf_iterator<char>(in)), {});
    }
    uint32_t U32(const Bytes& f, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= f.size())
            std::memcpy(&v, &f[at], 4);
        return v;
    }
    /// A chunk of a root's file: where its data is, and its size; 0: none.
    std::pair<size_t, uint32_t> Chunk(const Bytes& f, const char (&tag)[5])
    {
        for (size_t at = 0; at + 8 <= f.size(); at += 8 + U32(f, at + 4))
            if (U32(f, at) == Tag(tag))
                return {at + 8, U32(f, at + 4)};
        return {0, 0};
    }

    struct Totals
    {
        uint32_t made = 0, kept = 0, levelsOut = 0, roots = 0, stock = 0, told = 0, groups = 0, levels = 0, empty = 0, missing = 0, colourless = 0, lone = 0, noBatch = 0;
        uint32_t ambients = 0, ownAmbients = 0, borrowed = 0, changed = 0, unlike = 0, unreachable = 0, unreachableNone = 0;
        uint32_t pictures = 0, badPictures = 0, unusedBad = 0, seen = 0;
        uint32_t largestVertices = 0;
        uint64_t told_bytes = 0, colours = 0, mostColours = 0, unnamed = 0, ticks = 0;
        std::map<std::string, uint32_t> reasons;
    };
    Totals g_t;

    /// A table of answers alone, for the time of this side.
    const wxl::GxBuilding* Quiet()
    {
        static WXL_GxBuildingApi table = r::kTable;
        table.Clear = [] { return uint32_t{WXL_GX_BUILDING_OK}; };
        table.BuildingMade = [](const WXL_GxBuilding*) { return uint32_t{WXL_GX_BUILDING_OK}; };
        table.GroupMade = [](const WXL_GxBuildingGroup*) { return uint32_t{WXL_GX_BUILDING_OK}; };
        table.PlaceMade = [](const WXL_GxBuildingPlace*) { return uint32_t{WXL_GX_BUILDING_OK}; };
        table.Frame = [](const WXL_GxBuildingFrame*) { return uint32_t{WXL_GX_BUILDING_OK}; };
        static const wxl::GxBuilding service(&table);
        return &service;
    }

    /// The rooms of a root told whose far levels have the ambient colour of the group they stand for, their file having none; and
    /// whether that group's file, opened as when the group is not read, gives the same.
    void Rooms(const std::string& name, Object& object, const bind::RootSide* side)
    {
        CMapObj* root = object.root.get();
        for (const auto& [level, bytes] : object.levels)
        {
            if (!(level->m_unkLoadedFlag & 1) || !building::FileBatches(level.get()))
                continue;
            if (building::OwnAmbient(level.get()))
            {
                ++g_t.ownAmbients;
                continue;
            }
            bool later = false;
            building::levels::NewFrame();
            const uint8_t* near_ = building::levels::AmbientOf(level.get(), root, later);
            const Bytes loaded = near_ ? Bytes(near_, near_ + 4) : Bytes{};
            CMapObjGroup* slots[512];
            std::memcpy(slots, root->m_mapObjGroupArray, sizeof slots);
            std::memset(root->m_mapObjGroupArray, 0, sizeof slots);
            building::levels::RootFreed(root);
            const uint8_t* unread = building::levels::AmbientOf(level.get(), root, later);
            g_t.unlike += later || (unread ? Bytes(unread, unread + 4) : Bytes{}) != loaded;
            std::memcpy(root->m_mapObjGroupArray, slots, sizeof slots);
            building::levels::RootFreed(root);
            if (loaded.empty())
                continue;
            // What the room had before: the building's own candidates.
            const uint8_t* before = side->doodadSetAmbientCount ? side->doodadSetAmbient + 0x14 : side->volumeAmbient ? side->volumeAmbient + 0x14
                                                                                                : reinterpret_cast<const uint8_t*>(&root->m_header->m_ambColor);
            const bool changes = std::memcmp(&loaded[0], "\xFF\xFF\xFF\xFF", 4) != 0 && std::memcmp(&loaded[0], before, 3) != 0;
            ++g_t.borrowed, g_t.changed += changes;
            if (changes)
                std::printf("  %s: a far level takes %u %u %u of its group, in place of %u %u %u\n", name.c_str(), loaded[2], loaded[1], loaded[0], before[2], before[1], before[0]);
        }
    }

    void One(const std::string& name, Bytes file, const std::map<std::string, fs::path>& files)
    {
        ++g_t.roots;
        const auto header = Chunk(file, "MOHD"), ids = Chunk(file, "GFID");
        const uint32_t count = U32(file, header.first + 4);
        const Bytes copy = file;
        r::NewSession(), r::NewFrame();
        r::g_light = true;
        r::g_frames.clear(), r::g_calls.clear();
        Object object(name.c_str(), std::move(file));
        const bind::RootSide* side = bind::SideOf(object.root.get());
        const auto fileOf = [&](uint32_t i) -> const fs::path* {
            std::string path;
            if (ids.first)
            {
                const char* known = i < ids.second / 4 ? g_index.Name(U32(copy, ids.first + 4 * i)) : nullptr;
                path = known ? Lower(known) : "";
            }
            else if (i < count)
            {
                char number[16];
                std::snprintf(number, sizeof number, "_%03u.wmo", i);
                path = name.substr(0, name.size() - 4) + number;
            }
            const auto found = files.find(path);
            return found == files.end() ? nullptr : &found->second;
        };
        const auto& levels = object.levels;
        if (side)
            for (uint32_t i = 0; i < std::max(count, ids.second / 4) && count <= 512; ++i)
            {
                if (ids.first && !U32(copy, ids.first + 4 * i))
                    continue;
                const fs::path* path = fileOf(i);
                if (!path)
                {
                    ++g_t.missing;
                    continue;
                }
                if (i < count)
                {
                    g_t.empty += object.Group(i, Read(*path)).m_filePtr == nullptr;
                    continue;
                }
                const char* why = nullptr;
                object.Level(i % count, Read(*path), &why);
                if (why)
                    std::printf("  %s: group %u, level %u refused by the load: %s\n", name.c_str(), i % count, i / count, why);
            }
        g_t.stock += !side;
        for (const auto& [group, bytes] : levels)
            g_t.levelsOut += !(group->m_unkLoadedFlag & 1);
        const uint64_t colours = building::colours::Now().bytes;
        g_t.colours += colours, g_t.mostColours = std::max(g_t.mostColours, colours);

        {
            Placement place(object, 1);
            // As many frames as its groups take.
            for (size_t before = ~size_t{0}; before != r::g_groups.size() + r::g_buildings.size();)
            {
                before = r::g_groups.size() + r::g_buildings.size();
                r::NewFrame(), r::g_light = true;
                InView({&place.placed[0]});
                Pass();
            }
            if (!r::g_buildings.empty())
            {
                ++g_t.told;
                for (const auto& [group, bytes] : object.groups)
                    g_t.made += group && group->m_filePtr;
                for (const auto& [group, bytes] : levels)
                    g_t.made += (group->m_unkLoadedFlag & 1) != 0;
                const r::Building& b = r::g_buildings.begin()->second;
                for (const auto& material : b.pictures)
                    for (const std::string& picture : material)
                        if (!picture.empty())
                            ++g_t.pictures, g_t.badPictures += picture.rfind('.') == std::string::npos || picture.size() - picture.rfind('.') != 4;
                Rooms(name, object, side);
                for (const auto& [number, group] : r::g_groups)
                {
                    ++g_t.groups;
                    g_t.ambients += !group.ambient.empty();
                    g_t.unreachable += (group.told.flags & 0x80) && group.told.batchCount;
                    g_t.unreachableNone += (group.told.flags & 0x80) && !group.told.batchCount;
                    g_t.colourless += !group.told.colourCount, g_t.noBatch += !group.told.batchCount;
                    g_t.lone += (group.told.flags & 0x1000004) == 0x1000000 && group.told.colourCount;
                    g_t.largestVertices = std::max(g_t.largestVertices, group.told.vertexCount);
                }
                g_t.seen += !r::g_frames.empty() && r::g_frames.back().visible.size() == 1;
                g_t.levels += static_cast<uint32_t>(levels.size());
            }
            else
            {
                const std::string line = building::Lines(0, false).back();
                const size_t from = line.find("whole: ") + 7, to = line.find(": 1 (the first", from);
                const std::string reason = to == std::string::npos ? line.substr(from) : line.substr(from, to - from);
                ++g_t.reasons[reason];
                if (reason.find("group") != std::string::npos || reason.find("none") != std::string::npos)
                    std::printf("  %s: %u groups, %s\n", name.c_str(), count, reason.c_str());
                g_t.kept += static_cast<uint32_t>(object.groups.size() + levels.size());
                // Of those kept for a material: whether a batch of theirs has it.
                if (side && (reason.find("material") != std::string::npos || reason.find("program") != std::string::npos))
                {
                    bool used = false;
                    for (const auto& [group, bytes] : object.groups)
                        for (int32_t b = 0; group && b < group->m_batchListCount; ++b)
                            if (const uint32_t m = bind::BatchMaterial(group->m_batchList[b], object.root.get()); m < side->materialCount)
                                used |= bind::census::ReasonsOf(side->materials[m].shader, object.root->m_materialList[m].m_blendMode) != 0;
                    g_t.unusedBad += !used;
                }
            }
            // Told again to one who only answers: what this side takes.
            const uint64_t bytes = building::Now().bytes, ticks = building::Now().ticks;
            building::g_sources.renderer = &Quiet;
            ++r::g_session, r::NewFrame();
            InView({&place.placed[0]});
            Pass();
            building::g_sources.renderer = &r::Service;
            g_t.told_bytes += building::Now().bytes - bytes, g_t.ticks += building::Now().ticks - ticks;
        }
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char *exe = stock::ExePath(argc, argv), *corpus = std::getenv("WXL_CORPUS_DIR"), *listfile = std::getenv("WXL_LISTFILE");
    if (!exe || !corpus || !*corpus || !listfile || !*listfile)
    {
        std::printf("no Wow.exe, corpus or listfile (WXL_WOW_EXE, WXL_CORPUS_DIR, WXL_LISTFILE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    Install();
    Bytes index;
    {
        std::ifstream in(listfile, std::ios::binary);
        index = wxl::formats::BuildFdidIndex(std::string((std::istreambuf_iterator<char>(in)), {}), 0);
    }
    if (!g_index.Open(index))
    {
        Check(false, "the listfile is read");
        return test::Result();
    }
    bind::SetNameSource(&IndexName);
    building::g_sources = {&r::Service, [](WXL_LightState&) { return false; }, [] { return false; }};
    g_settings.BuildingsByRenderer = true;

    // Every file by the name the client gives it, from the folder's "world" on.
    std::map<std::string, fs::path> files;
    for (const fs::directory_entry& entry : fs::recursive_directory_iterator(corpus))
    {
        std::string name = Lower(entry.path().string());
        if (!entry.is_regular_file() || !name.ends_with(".wmo"))
            continue;
        const size_t world = name.find("\\world\\");
        files.emplace(world == std::string::npos ? name : name.substr(world + 1), entry.path());
    }
    g_archive = [&](const char* name) {
        const auto found = files.find(Lower(name));
        return found == files.end() || !found->first.ends_with(".wmo") ? Bytes{} : Read(found->second);
    };
    for (const auto& [name, path] : files)
        if (Bytes file = Read(path); U32(file, 12) == Tag("MOHD"))
            One(name, std::move(file), files);

    LARGE_INTEGER hz;
    QueryPerformanceFrequency(&hz);
    const double ms = static_cast<double>(g_t.ticks) * 1000.0 / static_cast<double>(hz.QuadPart), mb = static_cast<double>(g_t.told_bytes) / 1048576.0;
    std::printf("%zu files, %u roots (%u of the client's own layout): %u told, %u groups of %u made, with %u far levels\n", files.size(), g_t.roots, g_t.stock, g_t.told,
                g_t.groups, g_t.made, g_t.levels);
    std::printf("told: %u groups without colours, %u with the second list alone, %u without a batch; the largest has %u vertices; %u pictures named, %u not\n",
                g_t.colourless, g_t.lone, g_t.noBatch, g_t.largestVertices, g_t.pictures, static_cast<uint32_t>(building::Now().unnamed / 2));
    std::printf("group files not in the folder: %u; left out by the load: %u groups, %u far levels; %u groups in the buildings not told\n", g_t.missing, g_t.empty,
                g_t.levelsOut, g_t.kept);
    std::printf("ambient colours: %u groups told with one; %u far levels with one of their own, %u with their group's, which changes %u of them\n", g_t.ambients,
                g_t.ownAmbients, g_t.borrowed, g_t.changed);
    std::printf("unreachable: %u groups told with batches, %u without\n", g_t.unreachable, g_t.unreachableNone);
    for (const auto& [reason, count] : g_t.reasons)
        std::printf("not told, %s: %u\n", reason.c_str(), count);
    std::printf("of those kept for a material, %u have it in no batch\n", g_t.unusedBad);
    std::printf("colours kept: %.1f MiB over every root, at most %.2f MiB for one; %.1f MiB told in %.0f ms (%.3f ms a MiB)\n",
                static_cast<double>(g_t.colours) / 1048576.0, static_cast<double>(g_t.mostColours) / 1048576.0, mb, ms, mb > 0 ? ms / mb : 0.0);
    Check(g_t.roots > 0 && g_t.told > 0, "roots are read and told");
    Check(!g_t.reasons.count("none"), "every root not told has its reason");
    Check(g_t.groups == g_t.made, "every group the load made of a root told is told");
    Check(r::g_invalid == 0, "every root, group, place and frame told is taken by the rules");
    Check(r::g_disagreements == 0, "the rules and the renderer's own checks agree");
    Check(g_t.unlike == 0, "a far level takes the same colour whether its group is in memory or only a file");
    Check(g_t.pictures > 0 && g_t.badPictures == 0, "every picture is named with its extension");
    Check(building::colours::Now().groups == 0, "no colour stays once the groups are freed");
    return test::Result();
}
