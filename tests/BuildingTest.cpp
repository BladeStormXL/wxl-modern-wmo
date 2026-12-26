// SPDX-License-Identifier: GPL-3.0-or-later
// What a renderer that draws the buildings from their files is told (wxl.gxbuilding), over made-up files read by the native
// loads with Wow.exe's own changes of them: every value the client writes over in memory is the file's, shown beside the one
// the client left; the numbers, the order, the room of a frame, what goes, sessions, the switch; the frame and its light.

#include "BuildingLoad.hpp"
#include "BuildingRenderer.hpp"

#include "bind/Ambient.hpp"

#include "building/Colours.hpp"
#include "wxl/formats/Chunks.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <functional>

namespace
{
    using namespace building_load;
    using test::Check;
    namespace r = building_renderer;
    using wxl::formats::Tag;

    // --- the files ---------------------------------------------------------------------------------------------------------

    void Put(Bytes& out, const char (&tag)[5], const void* data, size_t size)
    {
        const uint32_t head[2] = {Tag(tag), static_cast<uint32_t>(size)};
        const auto* from = static_cast<const uint8_t*>(data);
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), from, from + size);
    }
    template <class T>
    void Set(void* at, T value) { std::memcpy(at, &value, sizeof value); }

    struct RootOptions
    {
        uint16_t flags = 0x2;
        uint32_t groups = 4;
        uint32_t blend = 1;          // of the first material
        uint32_t shader = 13;
        bool sets = true, volume = true;
    };

    /// A newer client's root. Its header's ambient colour is 11 22 33 44, the doodad sets 4 and 0 have 41 42 43 44 and 01 02 03 04,
    /// the first volume 51 52 53 54. Materials: 0 shader 13 cut out, two sided, glowing at night, three pictures; 1 shader 23
    /// without its first picture and with all the others; 2 shader 5 without a second picture.
    Bytes RootFile(const RootOptions& o = {})
    {
        Bytes f;
        const uint32_t version = 17;
        Put(f, "MVER", &version, 4);
        uint8_t mohd[64] = {};
        Set<uint32_t>(mohd + 4, o.groups);
        Set<uint32_t>(mohd + 0x1C, 0x44332211);
        Set<uint16_t>(mohd + 0x3C, o.flags);
        Put(f, "MOHD", mohd, sizeof mohd);
        uint32_t momt[3][16] = {};
        // flags, shader, blend, picture 1, night colour, its place of the hour, picture 2, tint, ground type, picture 3, then six words
        const uint32_t first[] = {0x14, o.shader, o.blend, 1001, 0xFF1E140A, 0, 1002, 0x04030201, 0, 1003, 77, 0, 0, 0, 0, 0};
        const uint32_t second[] = {0x4, 23, 0, 0, 0, 0, 1011, 0xFF959595, 0, 1012, 1013, 1014, 1015, 1016, 1017, 1018};
        const uint32_t third[] = {0, 5, 0, 1021, 0xFF000000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        std::memcpy(momt[0], first, 64), std::memcpy(momt[1], second, 64), std::memcpy(momt[2], third, 64);
        Put(f, "MOMT", momt, sizeof momt);
        Put(f, "MOGN", "g\0\0", 4);
        const Bytes mogi(32 * o.groups, 0);
        Put(f, "MOGI", mogi.data(), mogi.size());
        if (o.sets)
        {
            uint8_t mavg[96] = {};
            Set<uint32_t>(mavg + 0x14, 0x44434241), Set<uint16_t>(mavg + 0x24, 4);
            Set<uint32_t>(mavg + 48 + 0x14, 0x04030201), Set<uint16_t>(mavg + 48 + 0x24, 0);
            Put(f, "MAVG", mavg, sizeof mavg);
        }
        if (o.volume)
        {
            uint8_t mavd[96] = {};
            Set<uint32_t>(mavd + 0x14, 0x54535251), Set<uint32_t>(mavd + 48 + 0x14, 0x64636261);
            Put(f, "MAVD", mavd, sizeof mavd);
        }
        return f;
    }

    struct GroupOptions
    {
        uint32_t flags = 0x4 | 0x2000;   // the first list of colours, a room
        uint32_t colours = 1;            // lists of the file
        uint16_t doors = 1, inside = 1, outside = 1;
        uint32_t vertices = 9;
        bool weights = false, ambient = false, short_ = false;
        uint32_t material = 1;           // of the last batch
        bool batches = true;
        float x = 0.0f;
    };

    uint8_t ColourByte(uint32_t list, uint32_t vertex, uint32_t channel) { return static_cast<uint8_t>(60 + 90 * list + 11 * vertex + 40 * channel); }

    /// A group of three batches of one triangle: a door's, one inside, one outside. Every colour has another byte in each channel.
    Bytes GroupFile(const GroupOptions& o = {})
    {
        const uint32_t n = o.vertices;
        std::vector<float> movt(3 * n), monr(3 * n), motv(2 * n);
        for (uint32_t i = 0; i < n; ++i)
        {
            movt[3 * i] = o.x + static_cast<float>(i % 3), movt[3 * i + 1] = static_cast<float>(i % 2), movt[3 * i + 2] = static_cast<float>(i / 3);
            monr[3 * i + 2] = 1.0f;
            motv[2 * i] = static_cast<float>(i);
        }
        const uint16_t movi[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
        uint8_t moba[72] = {};
        for (uint32_t i = 0; i < 3; ++i)
        {
            uint8_t* b = moba + 24 * i;
            // The material as newer files have it: 16 bits where the box ended, the last byte another number.
            Set<uint16_t>(b + 0x0A, static_cast<uint16_t>(i == 2 ? o.material : i));
            Set<uint32_t>(b + 0x0C, 3 * i), Set<uint16_t>(b + 0x10, 3), Set<uint16_t>(b + 0x12, static_cast<uint16_t>(3 * i));
            Set<uint16_t>(b + 0x14, static_cast<uint16_t>(3 * i + 2));
            b[0x16] = 0x2, b[0x17] = 0x55;
        }
        uint8_t header[0x44] = {};
        Set<uint32_t>(header + 8, o.flags);
        const float box[6] = {o.x, 0, 0, o.x + 2, 1, 2};
        std::memcpy(header + 0x0C, box, sizeof box);
        Set<uint16_t>(header + 0x28, o.doors), Set<uint16_t>(header + 0x2A, o.inside), Set<uint16_t>(header + 0x2C, o.outside);
        Bytes mogp(header, header + sizeof header);
        const uint8_t mopy[6] = {0x20, 0, 0x20, 1, 0x20, 2};
        Put(mogp, "MOPY", mopy, sizeof mopy);
        Put(mogp, "MOVI", movi, sizeof movi);
        Put(mogp, "MOVT", movt.data(), 12 * n), Put(mogp, "MONR", monr.data(), 12 * n);
        for (uint32_t i = 0; i < 3; ++i)
        {
            motv[1] = static_cast<float>(100 + i);
            Put(mogp, "MOTV", motv.data(), 8 * n);
        }
        if (o.batches)
            Put(mogp, "MOBA", moba, sizeof moba);
        const uint8_t mobn[16] = {4, 0, 0xFF, 0xFF, 0xFF, 0xFF, 3};   // a tree of one leaf, its three faces: a group without one is left out
        const uint16_t mobr[3] = {0, 1, 2};
        Put(mogp, "MOBN", mobn, sizeof mobn), Put(mogp, "MOBR", mobr, sizeof mobr);
        for (uint32_t list = 0; list < o.colours; ++list)
        {
            Bytes mocv(4 * n);
            for (uint32_t i = 0; i < 4 * n; ++i)
                mocv[i] = ColourByte(list, i / 4, i % 4);
            Put(mogp, "MOCV", mocv.data(), o.short_ ? 4 * n - 4 : 4 * n);
        }
        if (o.weights)
        {
            const Bytes moc2(4 * n, 0x33);
            Put(mogp, "MOC2", moc2.data(), moc2.size());
        }
        if (o.ambient)
            Put(mogp, "MDAL", "\x71\x72\x73\x74", 4);
        Bytes f;
        const uint32_t version = 17;
        Put(f, "MVER", &version, 4);
        Put(f, "MOGP", mogp.data(), mogp.size());
        return f;
    }

    const char* Named(uint32_t id)
    {
        static char name[64];
        if (id < 1000 || id == 1003)
            return nullptr;
        std::snprintf(name, sizeof name, "world\\wmo\\wall_%u.blp", id);
        return name;
    }

    // --- the frame's side ----------------------------------------------------------------------------------------------------

    bool g_retail = false, g_screenFogs = false;
    WXL_LightState g_light = {};
    bool Light(WXL_LightState& out) { return out = g_light, g_retail; }
    bool ScreenFog() { return g_screenFogs; }

    DayNight::DNInfo& Day() { return *reinterpret_cast<DayNight::DNInfo*>(off::DayNight::g_dnInfo); }

    void Frame(const std::vector<CMapObjDefGroup*>& placed, uint32_t room = WXL_GX_BUILDING_FRAME_BYTES)
    {
        r::NewFrame(room);
        r::g_light = true;
        r::g_calls.clear();
        InView(placed);
        Pass();
    }
    std::vector<CMapObjDefGroup*> All(Placement& place)
    {
        std::vector<CMapObjDefGroup*> all;
        for (CMapObjDefGroup& group : place.placed)
            all.push_back(&group);
        return all;
    }

    /// Everything forgotten on both sides, the switch on.
    void Fresh()
    {
        g_settings.BuildingsByRenderer = false;
        r::Reset();
        Frame({});
        r::Reset();
        g_settings.BuildingsByRenderer = true;
        building::MapLeft(0);
    }

    /// The first of the last frame's list, or none.
    WXL_GxBuildingVisible First() { return r::g_frames.back().visible.empty() ? WXL_GxBuildingVisible{~0u, ~0u, 0} : r::g_frames.back().visible[0]; }

    /// The group listed at this place of the last frame, and its building; one with none of the values looked for when it is not.
    const r::Group& Seen(size_t at = 0)
    {
        static const r::Group none = [] {
            r::Group g = {};
            g.batches.assign(3, WXL_GxBuildingBatch{~0u, ~0u, ~0u, ~0u});
            for (r::Bytes& list : g.coordinates)
                list.assign(8, 0);
            g.told.building = ~0u, g.told.batchCount = g.told.colourCount = ~0u;
            return g;
        }();
        const auto& visible = r::g_frames.back().visible;
        const auto found = at < visible.size() ? r::g_groups.find(visible[at].group) : r::g_groups.end();
        return found == r::g_groups.end() ? none : found->second;
    }
    const r::Building& SeenBuilding()
    {
        static const r::Building none = [] {
            r::Building b = {};
            b.materials.resize(3), b.ambients.resize(2);
            b.pictures.assign(3, std::vector<std::string>(9, "not told"));
            return b;
        }();
        const auto found = r::g_buildings.find(Seen().told.building);
        return found == r::g_buildings.end() ? none : found->second;
    }

    Bytes FileColours(uint32_t list, uint32_t vertices = 9)
    {
        Bytes out(4 * vertices);
        for (uint32_t i = 0; i < out.size(); ++i)
            out[i] = ColourByte(list, i / 4, i % 4);
        return out;
    }
    template <class T>
    bool Is(const T& value, std::initializer_list<int> bytes)
    {
        uint8_t have[sizeof value];
        std::memcpy(have, &value, sizeof value);
        return bytes.size() == sizeof value && std::equal(bytes.begin(), bytes.end(), have, [](int a, uint8_t b) { return a == b; });
    }

    // --- the values the client writes over ---------------------------------------------------------------------------------

    void Colours()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        CMapObjGroup& group = object.Group(0, GroupFile({.colours = 2}));
        Placement place(object, 1);
        // Wow.exe has written over the first list as it made the group, and does again at its first draw.
        const Bytes made(reinterpret_cast<uint8_t*>(group.m_colorVertexList), reinterpret_cast<uint8_t*>(group.m_colorVertexList) + 36);
        CHECK(made != FileColours(0) && made[4 * 8 + 3] == 255);
        // CMapObj::AttenTransVerts (Wow.exe 0x007D78C0, thiscall (group)).
        reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CMapObjGroup*)>(0x007D78C0)(object.root.get(), nullptr, &group);
        CHECK(std::memcmp(group.m_colorVertexList, made.data(), 36) != 0);
        Frame(All(place));
        const r::Group& told = Seen();
        Check(r::g_groups.size() == 1 && told.told.colourCount == 2 && told.colours[0] == FileColours(0) && told.colours[1] == FileColours(1),
              "1, 14: both lists of colours are the file's bytes, blue first, not those Wow.exe left (its fix at the load, its fall-off at the first draw)");
        Check(building::colours::Now().groups == 1 && building::colours::Now().bytes == 36, "the copy kept is the first list alone");

        // The colours a root has ready (0x8) are changed for its doors alone, those with 0x1 too for nothing.
        for (const auto& [rootFlags, doors, kept] : {std::tuple<uint16_t, uint16_t, uint32_t>{0xA, 1, 1}, {0xA, 0, 0}, {0xB, 1, 0}, {0x3, 0, 1}})
        {
            Fresh();
            Object ready("world\\wmo\\b.wmo", RootFile({.flags = rootFlags}));
            const uint32_t before = building::colours::Now().groups;
            CMapObjGroup& one = ready.Group(0, GroupFile({.doors = doors}));
            CHECK(building::colours::Now().groups - before == kept);
            if (!(one.m_unkLoadedFlag & 2))
                reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CMapObjGroup*)>(0x007D78C0)(ready.root.get(), nullptr, &one);
            Placement at(ready, 1);
            Frame(All(at));
            CHECK(r::g_frames.back().visible.size() == 1 && Seen().colours[0] == FileColours(0));
        }
        // A lone list that is the second one (0x1000000 without 0x4): the client reads it as such and changes nothing.
        Fresh();
        Object lone("world\\wmo\\c.wmo", RootFile());
        lone.Group(0, GroupFile({.flags = 0x2000 | 0x1000000}));
        Placement at(lone, 1);
        Frame(All(at));
        const r::Group& second = Seen();
        CHECK(second.told.colourCount == 1 && second.told.flags == (0x2000u | 0x1000000u) && second.colours[0] == FileColours(0));
    }

    void NoColours()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        CMapObjGroup& group = object.Group(0, GroupFile({.colours = 0}));
        CHECK(!(static_cast<uint32_t>(group.m_flags) & 0x4));   // the client cleared the flag of the list the file lacks
        // As the levels of a group are given a neutral list of their own.
        std::vector<uint8_t> neutral(36, 0x7F);
        group.m_colorVertexList = reinterpret_cast<CImVector*>(neutral.data()), group.m_colorVertexListSize = 9;
        Placement place(object, 1);
        Frame(All(place));
        const r::Group& told = Seen();
        Check(told.told.colourCount == 0 && !told.told.colours[0], "2: a group whose file has no colours is told without, whatever list the client's has");
        Check(told.told.flags == (0x4u | 0x2000u), "9: the flags are the file's, not those the client cleared");
        CHECK(!told.told.weights && !told.told.ambient);
    }

    void Materials()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        object.Group(0, GroupFile({.material = 2}));   // the client makes the materials its batches use
        Placement place(object, 1);
        Frame(All(place));
        const r::Building& told = SeenBuilding();
        const SMOMaterial* client = object.root->m_materialList;
        CHECK(told.materials.size() == 3 && told.told.rootFlags == 0x2);
        // The client's own numbers now: a family of its own, 0 to 6.
        CHECK(client[0].m_shader != 13 && client[1].m_shader != 23 && client[2].m_shader == 4);
        Check(told.materials[0].shader == 13 && told.materials[1].shader == 23 && told.materials[2].shader == 5,
              "3: the shader numbers are the file's, not the client's families nor its 4 for a missing second picture");
        CHECK(told.materials[0].blend == 1 && told.materials[0].flags == 0x14 && Is(told.materials[0].tint, {1, 2, 3, 4}));
        Check(told.pictures[0][0] == "world\\wmo\\wall_1001.blp" && told.pictures[0][1] == "world\\wmo\\wall_1002.blp" && told.pictures[2][0] == "world\\wmo\\wall_1021.blp",
              "4: the pictures are named from their FileDataID, with their extension");
        CHECK(told.pictures[0][2].empty() && told.pictures[0][3].empty());   // 1003 has no known path; a colour is no picture outside shader 23
        CHECK(client[1].m_runTimeData[2] != 0);   // the client's stand-in for the picture the file has not
        Check(told.pictures[1][0].empty() && told.pictures[1][1] == "world\\wmo\\wall_1011.blp", "5: a picture the file has not is none, not the client's stand-in");
        bool extra = true;
        for (uint32_t k = 2; k < 9; ++k)
            extra &= told.pictures[1][k] == "world\\wmo\\wall_" + std::to_string(1010 + k) + ".blp";
        CHECK(client[1].m_runTimeData[2] != 1017 || client[1].m_runTimeData[3] != 1018);
        Check(extra, "6: the pictures 3 to 9 of shader 23 are the file's words, two of which the client wrote its textures over");
    }

    /// A root with a table of names (MOTX) and the FileDataIDs of its groups.
    void NamesInTable()
    {
        Fresh();
        Bytes file = RootFile();
        const char table[] = "WORLD\\Wmo\\Wall.BLP\0\0\0World\\wmo\\no_extension\0\0\0a.blp";
        Bytes with;
        Put(with, "MOTX", table, sizeof table);
        file.insert(file.begin() + 12, with.begin(), with.end());
        const uint32_t ids[4] = {1, 2, 3, 4};
        Put(file, "GFID", ids, sizeof ids);
        for (size_t at = 0; at + 8 <= file.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            if (head[0] == Tag("MOMT"))
            {
                Set<uint32_t>(&file[at + 8 + 0x0C], 0), Set<uint32_t>(&file[at + 8 + 0x18], 21), Set<uint32_t>(&file[at + 8 + 0x24], 46);
                Set<uint32_t>(&file[at + 8 + 64 + 0x18], 9999);
            }
            at += 8 + head[1];
        }
        Object object("world\\wmo\\a.wmo", file);
        CHECK(bind::SideOf(object.root.get()) && !bind::SideOf(object.root.get())->textureIds);
        object.Group(0, GroupFile());
        Placement place(object, 1);
        Frame(All(place));
        const auto& pictures = SeenBuilding().pictures;
        Check(pictures[0][0] == "WORLD\\Wmo\\Wall.BLP" && pictures[0][1].empty() && pictures[0][2] == "a.blp" && pictures[1][1].empty(),
              "4: the names of a table as the file has them; one without an extension or past the table is none");
    }

    void Batches()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        CMapObjGroup& group = object.Group(0, GroupFile({.weights = true, .ambient = true}));
        CHECK(group.m_batchListCount == 3);
        // CMapObjGroup::HandleAntiportal sets the counts inside and outside to none in an antiportal group.
        group.m_intBatchCount = group.m_extBatchCount = 0;
        // The client marks the batches it has drawn in this frame.
        for (int i = 0; i < 3; ++i)
            group.m_batchList[i].m_flags |= 0xF0;
        Placement place(object, 1);
        Frame(All(place));
        const r::Group& told = Seen();
        CHECK(told.batches.size() == 3 && group.m_batchList[1].m_texture == 0x55);
        Check(told.batches[0].material == 0 && told.batches[1].material == 1 && told.batches[2].material == 1,
              "7: a batch's material is the 16-bit number of a newer file, not its last byte");
        Check(told.batches[0].flags == 0 && told.batches[1].flags == 0 && told.batches[2].flags == 0, "10: the client's marks on its batches are not told");
        CHECK(told.batches[2].firstIndex == 6 && told.batches[2].indexCount == 3 && told.told.indexBytes == 2 && told.told.indexCount == 9);
        CHECK(told.told.coordinateCount == 3 && told.coordinates[2][4 + 2] == 0xCC && told.weights == Bytes(36, 0x33));
        CHECK(told.ambient == Bytes({0x71, 0x72, 0x73, 0x74}));
        CHECK(told.told.doorBatches == 1 && told.told.insideBatches == 1 && told.told.outsideBatches == 1);

        // An unreachable group (0x80): the client draws none of its batches, nor does the renderer; it is told and ready as any other.
        Fresh();
        Object none("world\\wmo\\b.wmo", RootFile());
        CMapObjGroup& unreachable = none.Group(0, GroupFile({.flags = 0x4 | 0x80}));
        none.Group(1, GroupFile({.batches = false}));
        Placement at(none, 2);
        Frame(All(at));
        CHECK(r::g_frames.back().visible.size() == 2);
        Check(unreachable.m_batchListCount == 0 && Seen(0).told.batchCount == 0 && Seen(0).told.flags == (0x4u | 0x80u) && Seen(1).told.batchCount == 0,
              "9: a group the client draws nothing of, and one without a batch, are told with none");
    }

    void Ambient()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        object.Group(0, GroupFile());
        // As the root's postload leaves it: the first record of doodad set 0 over the header's colour.
        bind::ApplyGlobalAmbient(object.root.get());
        CHECK(Is(object.root->m_argbColor, {1, 2, 3, 4}));
        Placement place(object, 1);
        Frame(All(place));
        const r::Building& told = SeenBuilding();
        Check(Is(told.told.headerAmbient, {0x11, 0x22, 0x33, 0x44}), "11: the header's ambient colour is the file's, not the one put over the client's copy");
        CHECK(told.ambients.size() == 2 && told.ambients[0].doodadSet == 4 && Is(told.ambients[0].colour, {0x41, 0x42, 0x43, 0x44}));
        CHECK(told.ambients[1].doodadSet == 0 && Is(told.ambients[1].colour, {1, 2, 3, 4}) && told.volume == Bytes({0x51, 0x52, 0x53, 0x54}));

        Fresh();
        Object volume("world\\wmo\\b.wmo", RootFile({.sets = false}));
        volume.Group(0, GroupFile());
        Placement at(volume, 1);
        Frame(All(at));
        const r::Building& other = SeenBuilding();
        CHECK(other.ambients.empty() && other.volume == Bytes({0x51, 0x52, 0x53, 0x54}));   // a volume's is no doodad set's
    }

    void Glow()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        object.Group(0, GroupFile());
        // CMapObj::UpdateMaterials (Wow.exe 0x007A8520, thiscall): each frame, by the hour's share.
        const auto update = [&](float share) {
            Set<float>(reinterpret_cast<uint8_t*>(&Day()) + 0x1DC, share);
            reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(0x007A8520)(object.root.get(), nullptr);
        };
        update(0.5f);
        SMOMaterial& client = object.root->m_materialList[0];
        CHECK(Is(client.m_sidnColor, {0x0A, 0x14, 0x1E, 0xFF}) && client.m_frameSidnColor.b < 0x0A && client.m_frameSidnColor.b > 0);
        Placement place(object, 1);
        Frame(All(place));
        const auto same = [&](const uint8_t(&told)[4]) { return std::memcmp(told, &client.m_frameSidnColor, 4) == 0; };
        Check(same(SeenBuilding().materials[0].glow) && Is(SeenBuilding().materials[2].glow, {0, 0, 0, 0}),
              "12: the light of a material is the hour's, not the file's full one; one without the flag has none");
        CHECK(r::g_frames.back().glows.empty());
        update(1.0f);
        r::g_frameAnswer = WXL_GX_BUILDING_LATER;   // not taken: told again
        Frame(All(place));
        r::g_frameAnswer = WXL_GX_BUILDING_OK;
        Frame(All(place));
        Check(r::g_frames.back().glows.size() == 1 && same(r::g_frames.back().glows[0].colour) && r::g_frames.back().glows[0].material == 0,
              "12: another hour's is told in a frame, once it is taken");
        Frame(All(place));
        CHECK(r::g_frames.back().glows.empty());
    }

    void PlaceLight()
    {
        Fresh();
        DayNight::DNInfo& day = Day();
        day.m_light0.m_dir = {0.0f, 3.0f, -4.0f};
        day.m_light0.m_diffuse = {0, 51, 255, 0}, day.m_light0.m_ambient = {0, 102, 51, 0};
        day.m_light1.m_mid0 = {51, 102, 255, 0}, day.m_light1.m_mid1 = {255, 0, 51, 0};
        day.m_fog = {{0, 0, 255, 0}, 100.0f, 600.0f, 1.5f};
        const auto near_ = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };
        g_retail = false, g_screenFogs = false;
        Frame({});
        CHECK(!r::g_frames.back().told.light && r::Calls("no light") == 0);   // the ground told it
        const WXL_GxBuildingFrame& told = r::g_frames.back().told;
        Check(near_(told.windowSunColour[0], 1.0f) && near_(told.windowSunColour[2], 0.2f) && near_(told.windowAmbient[0], 0.2f) && near_(told.windowAmbient[2], 1.0f),
              "14: the light of the windows, red first, from the client's two middle colours");

        const auto own = [&] {
            r::NewFrame(), r::g_calls.clear();
            InView({});
            Pass();
            return r::g_frames.back();
        };
        r::Frame frame = own();
        CHECK(r::Calls("no light") == 1 && r::Calls("frame") == 1);
        Check(near_(frame.light.sunDirection[1], 0.6f) && near_(frame.light.sunDirection[2], -0.8f), "13: the sun's direction is the way its light travels");
        CHECK(near_(frame.light.sunColour[0], 1.0f) && near_(frame.light.sunColour[1], 0.2f) && near_(frame.light.groundAmbient[1], 0.4f));
        CHECK(frame.fogs.size() == 1 && frame.fogs[0].start == 100.0f && near_(frame.fogs[0].nearColour[0], 1.0f));
        g_screenFogs = true, g_retail = true;
        g_light = {}, g_light.valid = 1;
        g_light.ambient = {0.4f, 0.4f, 0.0f}, g_light.groundAmbient = {0.2f, 0.9f, 0.0f};
        frame = own();
        CHECK(frame.fogs.empty() && near_(frame.light.groundAmbient[0], 0.1f));
        g_screenFogs = g_retail = false;
    }

    void Places()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        object.Group(0, GroupFile());
        object.Group(1, GroupFile({.x = 10.0f}));
        Placement one(object, 2, 100.0f), two(object, 2, 500.0f, 2.0f, 4);
        one.placed[1].m_flags = MAPOBJ_FLAG_INT_FOG;
        two.placed[1].m_unkFlags = 0x8000;   // the same bit elsewhere is no mark
        // The player points at the second place.
        const uint64_t guid = 0xF110000000001234;
        std::memcpy(&two.def.m_objectGuid, &guid, sizeof guid);
        *reinterpret_cast<uint64_t*>(0x00CD7770) = guid;
        std::vector<CMapObjDefGroup*> all = All(one);
        for (CMapObjDefGroup* group : All(two))
            all.push_back(group);
        Frame(all);
        const r::Frame& frame = r::g_frames.back();
        CHECK(r::g_buildings.size() == 1 && r::g_groups.size() == 2 && r::g_places.size() == 2 && frame.visible.size() == 4);
        if (frame.visible.size() != 4 || r::g_places.size() != 2)
        {
            *reinterpret_cast<uint64_t*>(0x00CD7770) = 0;
            return Check(false, "15, 17: two places of one file are two");
        }
        const WXL_GxBuildingPlace& a = r::g_places[frame.visible[0].place];
        const WXL_GxBuildingPlace& b = r::g_places[frame.visible[2].place];
        Check(a.matrix[12] == 100.0f && a.matrix[1] == 1.0f && std::memcmp(a.matrix, &one.def.m_mat, 64) == 0 && std::memcmp(a.matrix, &one.def.m_invMat, 64) != 0,
              "15: a place's matrix goes from the file's space to the world, not back");
        Check(frame.visible[0].place != frame.visible[2].place && frame.visible[0].group == frame.visible[2].group && b.doodadSet == 4 && a.doodadSet == 0 &&
                  frame.visible[0].marks == 0 && frame.visible[1].marks == WXL_GX_BUILDING_MARK_INTERIOR && frame.visible[2].marks == WXL_GX_BUILDING_MARK_HIGHLIGHTED,
              "17: two places of one file share its groups and have each its matrix, its doodad set and its marks");
        CHECK(frame.told.drawCount == 0 && frame.told.untoldCount == 0 && frame.told.flags == 0);
        *reinterpret_cast<uint64_t*>(0x00CD7770) = 0;

        Frame(all);
        CHECK(r::Calls("place") == 0 && r::Calls("group") == 0 && r::Calls("building") == 0);
        one.Put(120.0f, 1.0f);
        two.def.m_doodadSet = 0;
        Frame(all);
        CHECK(r::Calls("place") == 2 && r::g_places.size() == 2 && r::g_places[First().place].matrix[12] == 120.0f);

        // A place of another shape: its groups are the client's, those of the other place are not.
        reinterpret_cast<float*>(&two.def.m_mat)[10] = 3.0f;
        Frame(all);
        CHECK(r::g_places.size() == 1 && r::g_frames.back().visible.size() == 2 && r::Calls("gone place") == 1);
        // The client frees one.
        building::PlaceFreed(&one.def);
        Frame({});
        CHECK(r::g_places.empty() && r::Calls("gone place") == 1);
        CHECK(r::g_invalid == 0);
    }

    void AddressAgain()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        CMapObjGroup& group = object.Group(0, GroupFile());
        Placement place(object, 1);
        Frame(All(place));
        const uint32_t before = First().group;
        r::g_ready.insert(before);
        const CMapObjGroup* again = &object.Group(0, GroupFile({.vertices = 12}));
        CHECK(again == &group);
        Frame(All(place));
        const uint32_t after = First().group;
        Check(before != after && r::g_groups.count(before) == 0 && r::g_groups[after].told.vertexCount == 12 && r::Calls("gone group") == 1,
              "18: a group read at the address of a freed one is another group, the old one gone");
    }

    // --- the telling ----------------------------------------------------------------------------------------------------------

    void Refusals()
    {
        const auto kept = [](const char* what, const RootOptions& root, const std::vector<GroupOptions>& groups, const char* reason) {
            Fresh();
            Object object("world\\wmo\\kept.wmo", RootFile(root));
            for (uint32_t i = 0; i < groups.size(); ++i)
                object.Group(i, GroupFile(groups[i]));
            Placement place(object, static_cast<uint32_t>(groups.size()));
            Frame(All(place));
            bool said = false;
            for (const std::string& line : building::Lines(1, false))
                said |= line.find(reason) != std::string::npos && line.find("kept.wmo") != std::string::npos;
            Check(r::g_buildings.empty() && r::g_groups.empty() && r::g_places.empty() && r::g_frames.back().visible.empty() &&
                      r::g_frames.back().told.untoldCount == 0 && said, what);
        };
        kept("a building with a blended material is not told", {.blend = 2}, {{}}, "a blended material: 1");
        kept("nor one with a blend without a program", {.blend = 6}, {{}}, "a blend without a program: 1");
        kept("nor one with a shader without a program", {.shader = 22}, {{}}, "a shader without a program (10, 14, 22, over 24): 1");
        kept("nor one with a group whose list is short, the others whole", {}, {{}, {.short_ = true}, {}}, "a list missing or shorter than its vertices: 1");
        kept("nor one with a batch of a material it does not have", {}, {{.material = 7}}, "a batch of a material it does not have: 1");

        // The group at fault comes last, and goes: the building is told, forgotten, told again.
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        object.Group(0, GroupFile());
        Placement place(object, 2);
        Frame(All(place));
        CHECK(r::g_groups.size() == 1 && r::g_frames.back().visible.size() == 1);
        object.Group(1, GroupFile({.short_ = true}));
        Frame(All(place));
        CHECK(r::Calls("gone building") == 1 && r::g_groups.empty() && r::g_places.empty() && r::g_frames.back().visible.empty());
        object.Group(1, GroupFile());
        Frame(All(place));
        CHECK(r::g_buildings.size() == 1 && r::g_groups.size() == 2 && r::g_places.size() == 1 && r::g_frames.back().visible.size() == 2);

        // One the renderer refuses: its building is the client's until another session.
        r::NewSession();
        r::g_refuseGroups = 1;
        Frame(All(place));
        CHECK(r::g_buildings.empty() && r::g_places.empty() && r::g_frames.back().visible.empty());
        Frame(All(place));
        CHECK(r::Calls("group") == 0);
        r::NewSession();
        Frame(All(place));
        CHECK(r::g_groups.size() == 2 && r::g_frames.back().visible.size() == 2);
        CHECK(r::g_invalid == 0);
    }

    /// The client's own layout: read by it, never told.
    void StockRoot()
    {
        Fresh();
        Bytes file = RootFile();
        Bytes with;
        Put(with, "MOTX", "a.blp\0\0", 8);
        Put(with, "MODN", "d.mdx\0\0", 8);
        file.insert(file.begin() + 12, with.begin(), with.end());
        for (size_t at = 0; at + 8 <= file.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            if (head[0] == Tag("MOMT"))
                for (int m = 0; m < 3; ++m)
                    for (int field : {0x04, 0x0C, 0x18, 0x24})
                        Set<uint32_t>(&file[at + 8 + 64 * m + field], 0);
            at += 8 + head[1];
        }
        Object object("world\\wmo\\stock.wmo", file);
        CHECK(!bind::SideOf(object.root.get()));
        CMapObjGroup group{};
        building::GroupMade(&group, object.root.get());
        Placement place(object, 1);
        object.root->m_mapObjGroupArray[0] = &group;
        group.m_unkLoadedFlag = 1;
        Frame(All(place));
        Check(r::g_buildings.empty() && r::g_places.empty() && r::g_frames.back().visible.empty() && r::g_frames.back().told.untoldCount == 0,
              "a root of the client's own layout is not told");
        CHECK(building::Lines(1, false).back().find("a root of the client's own layout: 1 (the first world\\wmo\\stock.wmo)") != std::string::npos);
        building::GroupFreed(&group);
    }

    void Room()
    {
        Fresh();
        Object object("world\\wmo\\a.wmo", RootFile());
        for (uint32_t i = 0; i < 4; ++i)
            object.Group(i, GroupFile({.vertices = 9 + i, .x = 100.0f * static_cast<float>(3 - i)}));   // the last one nearest
        Placement place(object, 4);
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = {0.0f, 20.0f, 30.0f};
        const auto vertices = [](uint32_t number) { return r::g_groups[number].told.vertexCount; };
        Frame(All(place), 1000);   // the building and one group
        CHECK(r::g_groups.size() == 1 && vertices(3) == 12 && r::g_frames.back().told.untoldCount == 3 && r::g_frames.back().visible.size() == 1);
        // The camera goes to the far end: the one put off comes first all the same.
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = {0.0f, 320.0f, 30.0f};
        Frame(All(place), 0);      // the ground took everything
        CHECK(r::g_groups.size() == 1);
        r::NewFrame(900), r::g_light = true, r::g_calls.clear();
        InView(All(place));
        Pass();
        Check(r::g_groups.size() == 2 && r::g_groups.count(2) == 1, "the group put off is told first in the next frame, whatever is nearer by then");
        Frame(All(place));
        CHECK(r::g_groups.size() == 4 && r::g_frames.back().visible.size() == 4 && r::Calls("group 0") == 1 && r::g_calls[0] == "group 0");
        // A map left: everything is forgotten; what is still in memory is told again.
        building::MapLeft(1);
        Frame(All(place));
        CHECK(r::g_calls[0] == "clear" && r::g_groups.size() == 4 && r::g_places.size() == 1);
        r::NewSession();
        Frame(All(place));
        CHECK(r::Calls("clear") == 0 && r::g_groups.size() == 4 && r::g_buildings.size() == 1 && r::g_places.size() == 1);
        CHECK(r::g_invalid == 0);
    }

    void Switch()
    {
        Fresh();
        g_settings.BuildingsByRenderer = false;
        Frame({});
        const uint32_t kept = building::colours::Now().groups;
        Object before("world\\wmo\\before.wmo", RootFile());
        before.Group(0, GroupFile());
        Object unchanged("world\\wmo\\unchanged.wmo", RootFile({.flags = 0xB}));
        unchanged.Group(0, GroupFile());
        Placement one(before, 1), two(unchanged, 1);
        std::vector<CMapObjDefGroup*> all = {&one.placed[0], &two.placed[0]};
        Frame(all);
        CHECK(building::colours::Now().groups == kept);
        Check(r::g_calls.empty(), "switched off: no colour is copied and the renderer is not called");
        g_settings.BuildingsByRenderer = true;
        Frame(all);
        CHECK(r::g_groups.size() == 1 && Seen().colours[0] == FileColours(0) && r::g_frames.back().visible.size() == 1);
        Check(building::Lines(1, false).back().find("read before the renderer was there: 1 (the first world\\wmo\\before.wmo)") != std::string::npos,
              "switched on: a group read before is told when the client changed nothing of it, never with changed colours");
        // Read again, it is told.
        before.Group(0, GroupFile());
        Frame(all);
        CHECK(r::g_groups.size() == 2 && r::g_frames.back().visible.size() == 2);
        // Off and on at one place: forgotten once, then told again from the colours kept.
        g_settings.BuildingsByRenderer = false;
        Frame(all);
        CHECK(r::g_calls == std::vector<std::string>{"clear"} && r::g_groups.empty());
        Frame(all);
        CHECK(r::g_calls.empty());
        g_settings.BuildingsByRenderer = true;
        Frame(all);
        CHECK(r::g_groups.size() == 2 && r::g_frames.back().visible.size() == 2);
        // A renderer that is not there: as switched off.
        r::g_available = 0;
        const uint32_t held = building::colours::Now().groups;
        Object away("world\\wmo\\away.wmo", RootFile());
        away.Group(0, GroupFile());
        Frame(all);
        CHECK(building::colours::Now().groups == held && r::g_calls.empty());
        r::g_available = 1;
        CHECK(r::g_invalid == 0);
    }

    void LaidFlat()
    {
        Fresh();
        wxl_modern_wmo::draw::g_config.decalBias = 1e-6f;
        // Two batches of one flat square, the second a hair over the first.
        Bytes file = GroupFile({.flags = 0x2000, .colours = 0, .vertices = 12});
        for (size_t at = 20 + 0x44; at + 8 <= file.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &file[at], 8);
            if (head[0] == Tag("MOVT"))
                for (int i = 0; i < 12; ++i)
                {
                    const float corner[3][2] = {{0, 0}, {4, 0}, {0, 4}};
                    const float at_[3] = {corner[i % 3][0], corner[i % 3][1], i < 3 ? 0.0f : i < 6 ? 0.005f : 50.0f + static_cast<float>(i)};
                    std::memcpy(&file[at + 8 + 12 * i], at_, 12);
                }
            at += 8 + head[1];
        }
        Object object("world\\wmo\\a.wmo", RootFile());
        CMapObjGroup& group = object.Group(0, file);
        Placement place(object, 1);
        Frame(All(place));
        const uint8_t* flags = wxl_modern_wmo::draw::DecalFlags(object.root.get(), &group);
        const std::vector<WXL_GxBuildingBatch>& batches = Seen().batches;
        bool same = flags != nullptr && batches.size() == 3;
        for (uint32_t i = 0; same && i < 3; ++i)
            same = (batches[i].flags != 0) == (flags[i] != 0);
        Check(same, "a batch laid on another's surface is told as the client's own draw has it");
        wxl_modern_wmo::draw::g_config.decalBias = 0.0f;
    }

    // --- the cost ---------------------------------------------------------------------------------------------------------------

    double Milliseconds(const std::function<void()>& what, int times)
    {
        LARGE_INTEGER hz, a, b;
        QueryPerformanceFrequency(&hz);
        QueryPerformanceCounter(&a);
        for (int i = 0; i < times; ++i)
            what();
        QueryPerformanceCounter(&b);
        return static_cast<double>(b.QuadPart - a.QuadPart) * 1000.0 / static_cast<double>(hz.QuadPart) / times;
    }

    void Cost()
    {
        Fresh();
        std::vector<std::unique_ptr<Object>> objects;
        std::vector<std::unique_ptr<Placement>> places;
        std::vector<CMapObjDefGroup*> all;
        for (int i = 0; i < 25; ++i)
        {
            Object& object = *objects.emplace_back(std::make_unique<Object>("world\\wmo\\a.wmo", RootFile()));
            for (uint32_t k = 0; k < 4; ++k)
                object.Group(k, GroupFile());
            for (CMapObjDefGroup* group : All(*places.emplace_back(std::make_unique<Placement>(object, 4, 10.0f * static_cast<float>(i)))))
                all.push_back(group);
        }
        Frame(all);
        CHECK(r::g_frames.back().visible.size() == 100);
        // The answers alone: the renderer's own time is not this side's.
        static WXL_GxBuildingApi quiet = r::kTable;
        quiet.Frame = [](const WXL_GxBuildingFrame*) -> uint32_t { return WXL_GX_BUILDING_OK; };
        static const wxl::GxBuilding service(&quiet);
        building::g_sources.renderer = [] { return &service; };
        const auto pass = [&] { InView(all), Pass(); };
        const double list = Milliseconds([&] { InView(all); }, 2000), on = Milliseconds(pass, 2000) - list;
        g_settings.BuildingsByRenderer = false;
        pass(), pass();
        const double off = Milliseconds(pass, 20000) - list;
        std::printf("a frame of 100 placed groups: %.1f us switched on, %.2f us switched off\n", on * 1000.0, off * 1000.0);
        Check(on < 0.05, "a frame of 100 placed groups takes under 50 us");
        Check(off < 0.001, "and nothing to speak of while switched off");
        building::g_sources.renderer = &r::Service;
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    std::printf("the renderer's own checks: %s\n", building_rules::Real() ? "compiled in" : "not given, the stand-in alone");
    Install();
    bind::SetNameSource(&Named);
    building::g_sources = {&r::Service, &Light, &ScreenFog};

    Colours();
    NoColours();
    Materials();
    NamesInTable();
    Batches();
    Ambient();
    Glow();
    PlaceLight();
    Places();
    AddressAgain();
    Refusals();
    StockRoot();
    Room();
    Switch();
    LaidFlat();
    Cost();
    CHECK(r::g_disagreements == 0);
    CHECK(building::colours::Now().groups == 0 && building::colours::Now().bytes == 0);
    return test::Result();
}
