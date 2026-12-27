// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings' lamps told to a renderer (wxl.gxlamps), over made-up files read by the native loads and a renderer that records
// what it is told: the records' values, a placement's turn and scale, the numbers of a group's lights, doodad sets, what comes,
// goes, moves and hides, sessions, the most of a list, records and answers that are wrong, and nothing at all without it. With
// WXL_DEPLOYMENT_DIR (the folder holding world/wmo) houses of the game too.

#include "BuildingFiles.hpp"
#include "BuildingLoad.hpp"

#include "building/LampRecords.hpp"
#include "building/Lamps.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <new>

#define CHECK(condition) test::Check((condition), #condition)

namespace
{
    uint32_t g_allocations = 0;
}
void* operator new(size_t size)
{
    ++g_allocations;
    if (void* at = std::malloc(size ? size : 1))
        return at;
    std::abort();
}
void operator delete(void* at) noexcept { std::free(at); }
void operator delete(void* at, size_t) noexcept { std::free(at); }

namespace
{
    using namespace building_load;
    using namespace building_files;
    using test::Check;
    namespace lamps = wxl_modern_wmo::building::lamps;
    using Lamps = std::vector<WXL_GxLamp>;

    constexpr float kPi = 3.14159265f;

    // --- the renderer --------------------------------------------------------------------------------------------------------

    bool g_there = true;                  // the service is published
    uint32_t g_available = 1, g_session = 1, g_answer = WXL_GX_LAMPS_OK;
    uint32_t g_asked = 0, g_tells = 0, g_broken = 0;
    uint32_t g_source = 0xFFFFFFFF;
    Lamps g_told;                         // what it has

    /// The rules of the header.
    bool Fits(const WXL_GxLamp& l)
    {
        const auto number = [](float v) { return std::fabs(v) <= WXL_GX_LAMPS_MAX_VALUE; };
        bool fits = number(l.start) && number(l.end) && l.start >= 0 && l.start <= l.end && l.end > 0 && l.bearerReach == 0;
        for (int i = 0; i < 3; ++i)
            fits = fits && number(l.place[i]) && number(l.colour[i]) && l.colour[i] >= 0;
        if (!(l.flags & WXL_GX_LAMP_CONE))
            return fits && l.flags == 0;
        const float length = l.direction[0] * l.direction[0] + l.direction[1] * l.direction[1] + l.direction[2] * l.direction[2];
        return fits && std::fabs(length - 1) < 0.001f && l.innerAngle >= 0 && l.innerAngle <= l.outerAngle && l.outerAngle > 0 &&
               l.outerAngle <= 1.5707964f && l.edgePower > 0 && number(l.edgePower);
    }

    uint32_t __cdecl Available() { return ++g_asked, g_available; }
    uint32_t __cdecl Session() { return g_session; }
    uint32_t __cdecl Tell(uint32_t source, const WXL_GxLamp* list, uint32_t bytes, uint32_t count)
    {
        ++g_tells;
        g_source = source;
        g_broken += bytes != sizeof(WXL_GxLamp) || count > WXL_GX_LAMPS_MAX_LAMPS || (count && !list);
        for (uint32_t i = 0; i < count; ++i)
            g_broken += !Fits(list[i]);
        if (g_answer == WXL_GX_LAMPS_OK)
            g_told.assign(list, list + count);
        return g_answer;
    }
    const char* __cdecl LastError() { return "made up"; }
    const wxl::GxLamps* Service()
    {
        static const WXL_GxLampsApi table = {sizeof table, WXL_GX_LAMPS_API_VERSION, &Available, &Session, &Tell, &LastError};
        static const wxl::GxLamps service(&table);
        return g_there ? &service : nullptr;
    }

    /// A frame: how often the list was told in it.
    uint32_t Frame()
    {
        const uint32_t before = g_tells;
        lamps::Frame();
        return g_tells - before;
    }

    bool Near(float a, float b) { return std::fabs(a - b) < 0.0005f; }
    bool At(const float (&v)[3], float x, float y, float z) { return Near(v[0], x) && Near(v[1], y) && Near(v[2], z); }

    // --- the files -----------------------------------------------------------------------------------------------------------

    struct Light
    {
        uint32_t kind = 0, number = 0, set = 0;
        uint32_t colour = 0xFF336699;   // red 33, green 66, blue 99
        float place[3] = {1, 2, 3}, rotation[3] = {};
        float start = 2, end = 5, strength = 0.5f, power = 1, inner = 0.5f, outer = 1;
        uint16_t times = 0;
    };
    void PutLights(Bytes& root, const std::vector<Light>& lights)
    {
        Bytes list;
        for (const Light& l : lights)
        {
            uint8_t r[184] = {};
            Set(r, l.kind), Set(r + 4, l.number), Set(r + 0x0C, l.set), Set(r + 0x10, l.colour);
            std::memcpy(r + 0x14, l.place, 12), std::memcpy(r + 0x20, l.rotation, 12);
            Set(r + 0x2C, l.start), Set(r + 0x30, l.end), Set(r + 0x34, l.strength), Set(r + 0x7C, l.power);
            Set(r + 0x80, l.inner), Set(r + 0x84, l.outer), Set(r + 0x8A, l.times);
            list.insert(list.end(), r, r + sizeof r);
        }
        Put(root, "MNLD", list.data(), list.size());
    }
    Bytes Root(const std::vector<Light>& lights)
    {
        Bytes f = RootFile();
        if (!lights.empty())
            PutLights(f, lights);
        // The older list, which is never told.
        uint8_t old[48] = {};
        Set<uint32_t>(old + 4, 0xFFFFFFFF), Set(old + 20, 1.0f), Set(old + 44, 9.0f);
        Put(f, "MOLT", old, sizeof old);
        return f;
    }
    /// A group with a light for each number, at (number, 0, 0); `runs`: (first, count) a doodad set.
    Bytes GroupWith(const std::vector<uint32_t>& numbers, const std::vector<uint32_t>& runs = {}, float end = 6)
    {
        Bytes f = GroupFile(), list;
        for (const uint32_t number : numbers)
        {
            uint8_t r[44] = {};
            Set(r, number), Set<uint32_t>(r + 4, 0xFF0000FF), Set(r + 8, static_cast<float>(number));
            Set(r + 0x14, 1.5f), Set(r + 0x18, end), Set(r + 0x1C, 0.25f);
            list.insert(list.end(), r, r + sizeof r);
        }
        Put(f, "MOLP", list.data(), list.size());
        if (!runs.empty())
            Put(f, "MLSP", runs.data(), 4 * runs.size());
        Set<uint32_t>(&f[16], static_cast<uint32_t>(f.size() - 20));   // MOGP's size
        return f;
    }

    /// A placement as CMap::PrepareMapObjDef leaves it.
    struct Stands : Placement
    {
        explicit Stands(Object& object, float x = 0, float scale = 1, uint32_t set = 0) : Placement(object, 0, x, scale, set)
        {
            def.m_flags = static_cast<decltype(def.m_flags)>(MAPOBJ_FLAG_PREPARED);
            lamps::PlaceReady(&def, object.root.get());
        }
        void Hide(bool hidden)
        {
            def.m_flags = static_cast<decltype(def.m_flags)>(MAPOBJ_FLAG_PREPARED | (hidden ? MAPOBJ_FLAG_DISABLED : 0));
        }
    };

    /// The client's list of every placement: these.
    void InWorld(const std::vector<CMapObjDef*>& defs)
    {
        auto& list = reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist;
        list.m_linkoffset = offsetof(CMapObjDef, m_horizonLink);
        auto* end = reinterpret_cast<CMapObjDef*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
        list.m_terminator.m_next = defs.empty() ? end : defs[0];
        for (size_t i = 0; i < defs.size(); ++i)
            defs[i]->m_horizonLink.m_next = i + 1 < defs.size() ? defs[i + 1] : end;
    }
    C3Vector& Eye() { return *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos); }

    // --- the tests -----------------------------------------------------------------------------------------------------------

    void Values()
    {
        std::printf("-- a light's values, a placement's turn and scale\n");
        Object object("lamps.wmo", Root({{}, {.number = 1, .strength = 3, .times = 0x3800}}));   // the second times a half
        Stands place(object, 100, 2);
        CHECK(Frame() == 1 && g_source == WXL_GX_LAMPS_SOURCE_BUILDINGS && g_told.size() == 2);
        if (g_told.size() != 2)
            return;
        // A quarter turn about z: (1, 2, 3) is at (-2, 1, 3), twice as far, then at the placement.
        CHECK(g_told[0].flags == 0 && At(g_told[0].place, 96, 22, 36));
        CHECK(At(g_told[0].colour, 0x33 / 255.0f * 0.5f, 0x66 / 255.0f * 0.5f, 0x99 / 255.0f * 0.5f));
        CHECK(Near(g_told[0].start, 4) && Near(g_told[0].end, 10));
        CHECK(At(g_told[1].colour, 0x33 / 255.0f * 1.5f, 0x66 / 255.0f * 1.5f, 0x99 / 255.0f * 1.5f));
        CHECK(Frame() == 0);
    }

    void Spot()
    {
        std::printf("-- a spot\n");
        Object object("spot.wmo", Root({{.kind = 1, .rotation = {0, kPi / 2, 0}, .power = 2},
                                        {.kind = 1, .number = 1, .rotation = {kPi / 2, 0, kPi / 2}, .power = 0, .inner = 3, .outer = 2},
                                        {.kind = 1, .number = 2, .rotation = {kPi, 0, 0}, .outer = 6}}));
        Stands place(object, 0, 3);
        Frame();
        CHECK(g_told.size() == 3);
        if (g_told.size() != 3)
            return;
        // Up turned to x, which the placement turns to y.
        CHECK(g_told[0].flags == WXL_GX_LAMP_CONE && At(g_told[0].direction, 0, 1, 0));
        CHECK(Near(g_told[0].innerAngle, 0.25f) && Near(g_told[0].outerAngle, 0.5f) && g_told[0].edgePower == 2);
        CHECK(At(g_told[1].direction, 0, 1, 0) && Near(g_told[1].innerAngle, 1) && Near(g_told[1].outerAngle, 1) && g_told[1].edgePower == 1);
        CHECK(At(g_told[2].direction, 0, 0, -1) && Near(g_told[2].outerAngle, kPi / 2));
    }

    void OfGroups()
    {
        std::printf("-- the lights of groups\n");
        Object object("groups.wmo", Root({}));
        Stands first(object, 0), second(object, 1000);
        CHECK(Frame() == 0 || g_told.empty());
        object.Group(0, GroupWith({0, 1}));
        CHECK(Frame() == 1 && g_told.size() == 4);
        object.Group(1, GroupWith({1, 2}));   // one light that two groups have
        CHECK(Frame() == 1 && g_told.size() == 6);
        object.Level(0, GroupWith({0, 1}));
        CHECK(Frame() == 0);
        object.Level(1, GroupWith({3}));
        CHECK(Frame() == 1 && g_told.size() == 8);
        CHECK(std::all_of(g_told.begin(), g_told.end(), [](const WXL_GxLamp& l) { return At(l.colour, 0, 0, 0.25f) && l.start == 1.5f && l.end == 6; }));
        // Read again: the same lights.
        object.Group(0, GroupWith({0, 1}));
        CHECK(Frame() == 0);

        Object both("both.wmo", Root({{}}));   // the root's list is the building's
        Stands of(both, 0);
        both.Group(0, GroupWith({0, 1, 2}));
        CHECK(Frame() == 1 && g_told.size() == 9);
    }

    void Sets()
    {
        std::printf("-- doodad sets\n");
        Object object("sets.wmo", Root({{}, {.number = 1, .set = 2}, {.number = 2, .set = 3}}));
        Stands place(object);
        CHECK(Frame() == 1 && g_told.size() == 1);
        place.def.m_doodadSet = 2;
        CHECK(Frame() == 1 && g_told.size() == 2);
        place.def.m_doodadSetOverrides[1] = 3;
        CHECK(Frame() == 1 && g_told.size() == 3);

        Object groups("setsofgroups.wmo", Root({}));
        groups.Group(0, GroupWith({0, 1, 2}, {0, 1, 1, 2}));   // the first light in set 0, the others in set 1
        Stands bare(groups);
        CHECK(Frame() == 1 && g_told.size() == 4);
        bare.def.m_doodadSet = 1;
        CHECK(Frame() == 1 && g_told.size() == 6);
    }

    void ComesAndGoes()
    {
        std::printf("-- two placements of one file; gone, moved, hidden\n");
        Object object("house.wmo", Root({{}, {.number = 1, .place = {5, 0, 0}}}));
        auto first = std::make_unique<Stands>(object, 0.0f);
        Stands second(object, 1000);
        CHECK(Frame() == 1 && g_told.size() == 4);
        CHECK(Frame() == 0 && Frame() == 0);
        const Lamps before = g_told;
        second.Put(1001, 1);
        CHECK(Frame() == 1 && g_told.size() == 4 && Near(g_told[2].place[0], before[2].place[0] + 1) && g_told[0].place[0] == before[0].place[0]);
        second.Hide(true);
        CHECK(Frame() == 1 && g_told.size() == 2);
        second.Hide(false);
        CHECK(Frame() == 1 && g_told.size() == 4);
        first.reset();
        CHECK(Frame() == 1 && g_told.size() == 2 && Near(g_told[0].place[0], 999));
        lamps::RootFreed(object.root.get());
        CHECK(Frame() == 1 && g_told.empty());
        CHECK(Frame() == 0);
        // The address of a placement again, its root another one.
        Object other("other.wmo", Root({{}, {}, {.number = 2}}));
        second.def.m_owner = other.root.get();
        lamps::PlaceReady(&second.def, other.root.get());
        CHECK(Frame() == 1 && g_told.size() == 3);
    }

    void Sessions()
    {
        std::printf("-- the renderer's session, its answers\n");
        Object object("session.wmo", Root({{}}));
        Stands place(object);
        CHECK(Frame() == 1 && Frame() == 0);
        g_told.clear(), ++g_session;
        CHECK(Frame() == 1 && g_told.size() == 1 && Frame() == 0);
        for (const uint32_t later : {WXL_GX_LAMPS_LATER, WXL_GX_LAMPS_NOT_IN_FRAME, WXL_GX_LAMPS_UNAVAILABLE})
        {
            place.Put(place.def.m_mat.d0 + 1, 1);
            g_answer = later;
            CHECK(Frame() == 1 && Frame() == 1);
            g_answer = WXL_GX_LAMPS_OK;
            CHECK(Frame() == 1 && Frame() == 0 && Near(g_told[0].place[0], place.def.m_mat.d0 - 2));
        }
        // A refused list is not sent again as it is; another one is.
        place.Put(50, 1);
        g_answer = WXL_GX_LAMPS_INVALID;
        const uint64_t refused = lamps::Now().refused;
        CHECK(Frame() == 1 && Frame() == 0 && Frame() == 0 && lamps::Now().refused == refused + 1);
        g_answer = WXL_GX_LAMPS_OK;
        CHECK(Frame() == 0);
        place.Put(51, 1);
        CHECK(Frame() == 1 && Near(g_told[0].place[0], 49));
        // Gone while the renderer is away, in the same session: it is told that there is none.
        g_available = 0;
        CHECK(Frame() == 0);
        InWorld({});
        g_available = 1;
        CHECK(Frame() == 1 && g_told.empty() && Frame() == 0);
    }

    void Away()
    {
        std::printf("-- no renderer that lights\n");
        g_available = 0;
        Frame();   // what was kept is let go
        const uint32_t tells = g_tells;
        lamps::Log(0, true);
        for (const bool there : {false, true})
        {
            g_there = there;
            Object object("away.wmo", Root({{}, {.number = 1}}));
            Object groups("awaygroups.wmo", Root({}));
            CMapObjGroup& group = groups.Group(0, GroupWith({0, 1, 2}));
            Stands place(object), other(groups, 10);
            const uint32_t asked = g_asked, allocations = g_allocations;
            lamps::PlaceReady(&place.def, object.root.get());
            lamps::GroupMade(&group, groups.root.get());
            lamps::PlaceFreed(&place.def);
            for (int i = 0; i < 100; ++i)
                lamps::Frame();
            CHECK(g_allocations == allocations && g_asked - asked == (there ? 100u : 0u) && g_tells == tells);
            CHECK(lamps::Now().frames == 0 && lamps::Lines(0, false).empty());
            if (!there)
                continue;
            // It comes: what stands already, the lights of the groups read before too.
            InWorld({&place.def, &other.def});
            g_available = 1;
            CHECK(Frame() == 1 && g_told.size() == 5);
            InWorld({});
        }
        CHECK(Frame() == 1 && g_told.empty());
    }

    void Many()
    {
        std::printf("-- more than a source may have\n");
        std::vector<Light> lights(300);
        for (uint32_t i = 0; i < lights.size(); ++i)
            lights[i].number = i, lights[i].place[0] = 0, lights[i].place[1] = 0;
        Object object("many.wmo", Root(lights));
        std::vector<std::unique_ptr<Stands>> places;
        for (int i = 0; i < 5; ++i)
            places.push_back(std::make_unique<Stands>(object, 100.0f * static_cast<float>(i)));
        const auto of = [&](int i) {
            return std::count_if(g_told.begin(), g_told.end(), [&](const WXL_GxLamp& l) { return Near(l.place[0], 100.0f * static_cast<float>(i)); });
        };
        Eye() = {0, 20, 30};
        CHECK(Frame() == 1 && g_told.size() == WXL_GX_LAMPS_MAX_LAMPS && of(0) == 300 && of(3) == 124 && of(4) == 0);
        CHECK(lamps::Now().most >= 1500);
        Eye().x = 5;
        CHECK(Frame() == 0);
        Eye().x = 400;
        CHECK(Frame() == 1 && of(4) == 300 && of(0) == 0 && of(1) == 124);
        // A ship among them: once warm nothing is taken from the memory, moved or not.
        Frame();
        const uint32_t allocations = g_allocations;
        uint32_t told = 0;
        LARGE_INTEGER hz, from, middle, to;
        QueryPerformanceFrequency(&hz), QueryPerformanceCounter(&from);
        for (int i = 0; i < 200; ++i)
            places[4]->Put(400.0f + 0.1f * static_cast<float>(i + 1), 1), told += Frame();
        QueryPerformanceCounter(&middle);
        for (int i = 0; i < 1000; ++i)
            told += Frame();
        QueryPerformanceCounter(&to);
        CHECK(g_allocations == allocations && told == 200);
        const auto each = [&](LARGE_INTEGER a, LARGE_INTEGER b, double n) {
            return static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(hz.QuadPart) / n;
        };
        std::printf("     1500 lamps at 5 places: %.2f us a frame with one moving (the test's renderer in it), %.3f us with none\n", each(from, middle, 200),
                    each(middle, to, 1000));
        places.pop_back(), places.pop_back();
        CHECK(Frame() == 1 && g_told.size() == 900);
        Eye() = {};
    }

    void Wrong()
    {
        std::printf("-- wrong records\n");
        const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
        std::vector<Light> bad(16);
        bad[0].place[1] = nan, bad[1].place[2] = 2e6f, bad[2].end = 0, bad[3].end = inf, bad[4].end = -4, bad[5].strength = -1, bad[6].strength = nan;
        bad[7].strength = 0, bad[8].kind = 2, bad[9].colour = 0xFF000000, bad[10].times = 0x7C00, bad[11].start = nan;
        bad[12].kind = 1, bad[12].rotation[0] = nan, bad[13].kind = 1, bad[13].outer = 0, bad[14].kind = 1, bad[14].inner = inf, bad[15].times = 0xBC00;
        std::vector<Light> all = bad;
        all.push_back({.start = 9, .end = 5});    // taken, held
        all.push_back({.start = -3, .end = 5});
        all.push_back({.kind = 1, .power = nan});
        Object object("wrong.wmo", Root(all));
        Stands place(object), away(object, 0), wild(object, 0);
        away.def.m_mat.d0 = 3e6f, wild.def.m_mat.a0 = nan, wild.def.m_mat.a1 = nan;
        CHECK(Frame() == 1 && g_told.size() == 3 && Frame() == 0);
        if (g_told.size() == 3)
            CHECK(g_told[0].start == 5 && g_told[1].start == 0 && g_told[2].edgePower == 1);
        const std::vector<std::string> lines = lamps::Lines(0, false);
        CHECK(lines.size() == 1 && lines[0].find("19 lights in their files, 16 of these not to be told") != std::string::npos);
        std::printf("     %s\n", lines.empty() ? "" : lines[0].c_str());

        // Files cut short: what is whole is read.
        std::vector<lamps::FileLamp> read;
        Bytes cut = Root({{}, {.number = 1}});
        CHECK(lamps::RootLamps({cut.data(), cut.size()}, read) && read.size() == 2);
        for (size_t size = 0; size < cut.size(); size += 7)
            lamps::RootLamps({std::vector<uint8_t>(cut.begin(), cut.begin() + static_cast<ptrdiff_t>(size)).data(), size}, read);
        const uint8_t half[8 + 60] = {'P', 'L', 'O', 'M', 60};   // a record and a part of one
        read.clear();
        CHECK(lamps::GroupLamps({half, sizeof half}, read) && read.size() == 1 && !read[0].good);
    }

    // --- houses of the game ----------------------------------------------------------------------------------------------------

    Bytes ReadFile(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return Bytes((std::istreambuf_iterator<char>(in)), {});
    }

    void House(const std::filesystem::path& folder, const char* name, uint32_t groups, uint32_t lights, float start, float end)
    {
        const std::string base = (folder / "world/wmo" / name).string();
        Bytes root = ReadFile(base + ".wmo");
        if (root.empty())
        {
            std::printf("     %s is not there: skipped\n", name);
            return;
        }
        Object object(name, std::move(root));
        Stands first(object, 0), second(object, 500, 2);
        for (uint32_t i = 0; i < groups; ++i)
        {
            char number[16];
            std::snprintf(number, sizeof number, "_%03u.wmo", i);
            object.Group(i, ReadFile(base + number));
        }
        Frame();
        std::printf("     %s: %zu lamps at two places\n", name, g_told.size());
        for (const WXL_GxLamp& l : g_told)
            std::printf("       (%.2f %.2f %.2f) colour %.3f %.3f %.3f, %.2f to %.2f\n", l.place[0], l.place[1], l.place[2], l.colour[0], l.colour[1],
                        l.colour[2], l.start, l.end);
        CHECK(g_told.size() == 2 * lights);
        CHECK(!g_told.empty() && std::fabs(g_told[0].start - start) < 0.01f && std::fabs(g_told[0].end - end) < 0.01f);
        CHECK(!g_told.empty() && Near(g_told[lights].end, 2 * g_told[0].end));
    }

    void Houses()
    {
        const char* folder = std::getenv("WXL_DEPLOYMENT_DIR");
        std::printf("-- houses of the game%s\n", folder && *folder ? "" : " (no WXL_DEPLOYMENT_DIR): skipped");
        if (!folder || !*folder)
            return;
        House(folder, "kultiras/pirate/8pi_kultiras_house01", 4, 4, 1.77f, 3.92f);   // the root's list
        House(folder, "kultiras/human/8hu_kultiras_mediumhouse_gable03", 1, 3, 2.222f, 3.72f);   // its groups'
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
    Install();
    lamps::g_service = &Service;
    {
        // Before the installer has the frees: nothing, whatever the renderer says.
        const uint32_t asked = g_asked;
        CHECK(Frame() == 0 && g_asked == asked);
    }
    lamps::Start();

    Frame();
    Values();
    Spot();
    OfGroups();
    Sets();
    ComesAndGoes();
    Sessions();
    Away();
    Many();
    Wrong();
    Houses();
    CHECK(Frame() <= 1 && g_told.empty());
    CHECK(g_broken == 0);
    return test::Result();
}
