// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group's map lights (draw/MapLightRows.hpp), device-free, against a fake wxl.maplight table: the placement
// into the group's space, the rows kept while the service's Generation and ColourStamp, the placed box and the group's
// transform stay, and the cases that are never kept (a table too short for the stamps, the setting off).

#include "Check.hpp"
#include "draw/MapLightRows.hpp"

#include "wxl/MapLight.hpp"

#include <cmath>
#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_wmo::draw::maplight;
    using test::Check;

    /// A light of the fake map: its world position and reach.
    struct Lamp
    {
        float position[3];
        float reach;
    };

    struct Fake
    {
        std::vector<Lamp> lamps;
        uint32_t generation = 1;
        uint32_t stamp = 1;
        float colour = 0.5f;   ///< what a row written now carries: the frame's colour
        uint32_t calls = 0;
        float lastCamera[3] = {};
    } g_fake;

    uint32_t __cdecl FakeInBox(const float box[6], const float camera[3], WXL_MapLightRows* out, uint32_t max, uint32_t* reached)
    {
        ++g_fake.calls;
        std::memcpy(g_fake.lastCamera, camera, sizeof g_fake.lastCamera);
        uint32_t touching = 0, written = 0;
        for (const Lamp& lamp : g_fake.lamps)
        {
            bool in = true;
            for (int a = 0; a < 3; ++a)
                in = in && lamp.position[a] + lamp.reach >= box[a] && lamp.position[a] - lamp.reach <= box[3 + a];
            if (!in)
                continue;
            ++touching;
            if (written >= max)
                continue;
            WXL_MapLightRows row = {};
            for (int a = 0; a < 3; ++a)
            {
                row.position[a] = lamp.position[a] - camera[a];
                row.colour[a] = g_fake.colour;
            }
            row.endWindow = 4.0f / lamp.reach;
            row.constant = 1.0f;
            out[written++] = row;
        }
        if (reached)
            *reached = touching;
        return written;
    }
    float __cdecl FakeScale() { return 1.0f; }
    uint32_t __cdecl FakeGeneration() { return g_fake.generation; }
    uint32_t __cdecl FakeStamp() { return g_fake.stamp; }
    uint32_t __cdecl FakeCount() { return static_cast<uint32_t>(g_fake.lamps.size()); }

    WXL_MapLightApi Table()
    {
        WXL_MapLightApi table = {};
        table.structSize = sizeof table;
        table.apiVersion = WXL_MAP_LIGHT_API_VERSION;
        table.LightsInBox = &FakeInBox;
        table.ColourScale = &FakeScale;
        table.Generation = &FakeGeneration;
        table.ColourStamp = &FakeStamp;
        table.LightCount = &FakeCount;
        return table;
    }

    bool Near(float a, float b, float tolerance = 0.001f) { return std::fabs(a - b) <= tolerance; }

    /// The group's world transform as the client has it: a turn about z (row vector: p' = p R + t), the placement's
    /// translation less the camera's.
    struct Place
    {
        float angle = 0.0f;
        float at[3] = {0, 0, 0};
        float camera[3] = {0, 0, 0};
        float scale = 1.0f;

        void World(float* m) const
        {
            const float c = std::cos(angle) * scale, s = std::sin(angle) * scale;
            const float rows[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, scale, 0, at[0] - camera[0], at[1] - camera[1], at[2] - camera[2], 1};
            std::memcpy(m, rows, sizeof rows);
        }
    };

    const float kLow[3] = {-10, -10, 0}, kHigh[3] = {10, 10, 20};

    /// A row's position back through the group's transform: the light's place less the camera's.
    void Back(const Place& place, const WXL_MapLightRows& row, float* out)
    {
        float world[16];
        place.World(world);
        Point(world, row.position, out);
    }

    bool PlacedAt(const Place& place, const WXL_MapLightRows& row, const float* light)
    {
        float back[3];
        Back(place, row, back);
        return Near(back[0], light[0] - place.camera[0]) && Near(back[1], light[1] - place.camera[1]) &&
               Near(back[2], light[2] - place.camera[2]);
    }
}

int main()
{
    const WXL_MapLightApi api = Table();
    const wxl::MapLight service(&api);
    const Options kept{true, true};

    // The matrix helpers, on values worked out by hand.
    {
        // A quarter turn about z, then a translation: (1, 0, 0) -> (0, 1, 0) -> (5, 1, 2).
        const float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 5, 0, 2, 1};
        const float p[3] = {1, 0, 0};
        float q[3], back[3], d[3], inverse[16];
        Point(m, p, q);
        Check(Near(q[0], 5) && Near(q[1], 1) && Near(q[2], 2), "a point through the matrix: the 3 x 3 on its coordinates, then the translation row");
        Direction(m, p, d);
        Check(Near(d[0], 0) && Near(d[1], 1) && Near(d[2], 0), "a direction through the 3 x 3 alone");
        Check(InvertAffine(m, inverse), "an affine matrix is inverted");
        Point(inverse, q, back);
        Check(Near(back[0], 1) && Near(back[1], 0) && Near(back[2], 0), "the inverse undoes the matrix");
        const float flat[16] = {1, 0, 0, 0, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        Check(!InvertAffine(flat, inverse), "a matrix whose 3 x 3 cannot be inverted is refused");
        const float low[3] = {0, 0, 0}, high[3] = {2, 1, 1}, offset[3] = {100, 0, 0};
        float box[6];
        PlaceBox(m, low, high, offset, box);
        Check(Near(box[0], 104) && Near(box[1], 0) && Near(box[2], 2) && Near(box[3], 105) && Near(box[4], 2) && Near(box[5], 3),
              "a box through the matrix is the box of its eight corners, plus the offset");
    }
    {
        // A spot's direction turns with the group, a point's stays zero, the colour and terms are kept.
        const float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        float inverse[16];
        InvertAffine(m, inverse);
        WXL_MapLightRows spot = {}, point = {};
        spot.position[0] = 1;
        spot.direction[0] = 1;
        spot.cosOuter = 0.5f;
        spot.colour[1] = 0.25f;
        point.position[0] = 1;
        ToModel(inverse, spot);
        ToModel(inverse, point);
        Check(Near(spot.direction[0], 0) && Near(spot.direction[1], -1), "a spot's direction is moved into the group's space");
        Check(point.direction[0] == 0 && point.direction[1] == 0 && point.direction[2] == 0, "a point's direction stays zero");
        Check(spot.cosOuter == 0.5f && spot.colour[1] == 0.25f, "the rest of the row is kept");
    }

    // The placement: the group turned a quarter and set at (100, 200, 10), the camera elsewhere.
    Place place;
    place.angle = 1.5707963f;
    place.at[0] = 100, place.at[1] = 200, place.at[2] = 10;
    place.camera[0] = 90, place.camera[1] = 190, place.camera[2] = 12;
    float world[16];
    place.World(world);
    g_fake.lamps = {{{100, 205, 15}, 30.0f}, {{95, 200, 12}, 30.0f}, {{900, 900, 0}, 30.0f}};

    {
        Keeper keeper;
        const Placed first = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 1 && first.count == 2 && first.reached == 2, "the service is asked once, for the lights reaching the group");
        Check(g_fake.lastCamera[0] == 0 && g_fake.lastCamera[1] == 0 && g_fake.lastCamera[2] == 0, "the question is asked with the camera at 0");
        Check(first.rows && PlacedAt(place, first.rows[0], g_fake.lamps[0].position) &&
                  PlacedAt(place, first.rows[1], g_fake.lamps[1].position),
              "the rows are in the group's space: the group's transform puts each back at its light");
        Check(first.rows[0].colour[0] == 0.5f && first.rows[0].endWindow == 4.0f / 30.0f, "the rest of a row is the service's");

        // The same placement while the camera moves: the world transform follows the camera, the rows do not.
        g_fake.colour = 0.75f;   // what a new question would write
        Place moved = place;
        moved.camera[0] += 3, moved.camera[1] -= 2;
        float world2[16];
        moved.World(world2);
        const Placed second = keeper.Place(service, &place, world2, kLow, kHigh, moved.camera, kept);
        Check(g_fake.calls == 1 && second.count == 2, "the camera moved and nothing else: the kept rows are given, the service not asked");
        Check(second.rows[0].colour[0] == 0.5f, "the kept rows hold the colours of the call that made them");
        bool same = true;
        for (uint32_t i = 0; i < 2; ++i)
            same = same && std::memcmp(&second.rows[i], &first.rows[i], sizeof(WXL_MapLightRows)) == 0;
        Check(same, "the kept rows in the group's space are the same whatever the camera");
        Check(PlacedAt(moved, second.rows[0], g_fake.lamps[0].position), "and they stay right through the moved transform");

        // The stamp or the generation changes: asked again.
        ++g_fake.stamp;
        const Placed third = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 2 && third.rows[0].colour[0] == 0.75f, "a new colour stamp: asked again, the new colours given");
        keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 2, "the stamp stays: kept again");
        ++g_fake.generation;
        g_fake.lamps.push_back({{105, 200, 10}, 30.0f});
        const Placed fourth = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 3 && fourth.count == 3, "a new generation: asked again, the new lights given");

        // Another placement of the same group (another box) is kept apart.
        Place other = place;
        other.at[0] += 50;
        float otherWorld[16];
        other.World(otherWorld);
        keeper.Place(service, &place, otherWorld, kLow, kHigh, other.camera, kept);
        const uint32_t calls = g_fake.calls;
        keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        keeper.Place(service, &place, otherWorld, kLow, kHigh, other.camera, kept);
        Check(calls == 4 && g_fake.calls == 4 && keeper.Kept() == 2, "two placements of one group are two entries, both kept");

        // The same box with another turn (a box square on x and y): the rows are not the first's.
        Place turned = place;
        turned.angle += 1.5707963f;
        float turnedWorld[16];
        turned.World(turnedWorld);
        const Placed fifth = keeper.Place(service, &place, turnedWorld, kLow, kHigh, turned.camera, kept);
        Check(g_fake.calls == 5 && PlacedAt(turned, fifth.rows[0], g_fake.lamps[0].position),
              "the same placed box with another transform is asked again and placed by its own transform");

        // The group freed: its rows forgotten.
        const size_t before = keeper.Kept();
        keeper.Forget(&place);
        const Counts counts = keeper.TakeCounts();
        Check(before == 3 && keeper.Kept() == 0 && counts.forgotten == 3, "a freed group's placements are forgotten");
        keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 6, "and asked again at its next draw");
    }

    // A box that moves (a group on a moving mount) is a new box each time: no more than kMaxPlacements kept for the group.
    {
        Keeper keeper;
        g_fake.calls = 0;
        Place mover = place;
        for (int i = 0; i < 200; ++i)
        {
            mover.at[0] = 100.0f + static_cast<float>(i);
            float m[16];
            mover.World(m);
            keeper.Place(service, &place, m, kLow, kHigh, mover.camera, kept);
        }
        Check(g_fake.calls == 200 && keeper.Kept() == Keeper::kMaxPlacements, "a group whose box moves at every draw keeps a bounded number of placements");
    }

    // More lights than a group takes: the service gives the best kMaxLights, the count reaching is told.
    {
        Keeper keeper;
        g_fake.lamps.clear();
        for (int i = 0; i < 60; ++i)
            g_fake.lamps.push_back({{100.0f + static_cast<float>(i % 5), 200, 10}, 30.0f});
        const Placed many = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(many.count == kMaxLights && many.reached == 60, "more reaching than a group takes: kMaxLights given, the count reaching told");
    }

    // No light reaching: nothing given, and kept as that.
    {
        Keeper keeper;
        g_fake.lamps = {{{900, 900, 0}, 30.0f}};
        g_fake.calls = 0;
        const Placed none = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        Check(none.count == 0 && none.rows == nullptr && none.reached == 0 && g_fake.calls == 1, "no light reaching: no rows, and the answer is kept too");
    }

    // The settings: the cache off asks at every draw; the rows in the group's space off places the kept rows at every draw.
    {
        g_fake.lamps = {{{100, 205, 15}, 30.0f}, {{95, 200, 12}, 30.0f}};
        g_fake.calls = 0;
        Keeper keeper;
        const Options uncached{false, false};
        keeper.Place(service, &place, world, kLow, kHigh, place.camera, uncached);
        const Placed again = keeper.Place(service, &place, world, kLow, kHigh, place.camera, uncached);
        Check(g_fake.calls == 2 && keeper.Kept() == 0 && again.count == 2 && PlacedAt(place, again.rows[1], g_fake.lamps[1].position),
              "the cache off: asked at every draw, nothing kept, the rows placed all the same");
        const Placed modelled = keeper.Place(service, &place, world, kLow, kHigh, place.camera, kept);
        const Placed plain = [&] {
            std::vector<WXL_MapLightRows> copy(modelled.rows, modelled.rows + modelled.count);
            const Placed p = keeper.Place(service, &place, world, kLow, kHigh, place.camera, Options{true, false});
            bool same = p.count == copy.size();
            for (uint32_t i = 0; same && i < p.count; ++i)
                for (int a = 0; a < 3; ++a)
                    same = same && Near(p.rows[i].position[a], copy[i].position[a]);
            Check(same, "the kept rows placed at each draw are the rows kept in the group's space (within rounding)");
            return p;
        }();
        Check(g_fake.calls == 3 && plain.count == 2, "the rows in the group's space off: the same lights kept, not asked again");
    }

    // A transform that cannot be inverted: no lights, counted.
    {
        Keeper keeper;
        float flat[16];
        std::memcpy(flat, world, sizeof flat);
        flat[0] = flat[1] = flat[2] = 0.0f;
        const Placed singular = keeper.Place(service, &place, flat, kLow, kHigh, place.camera, kept);
        Check(singular.count == 0 && singular.singular && keeper.TakeCounts().singular == 1, "a world transform that cannot be inverted gives no lights");
    }

    // A table older than the header's stamps: its rows are never kept (nothing tells that their colours stand).
    {
        WXL_MapLightApi old = Table();
        old.structSize = static_cast<uint32_t>(offsetof(WXL_MapLightApi, ColourStamp));
        const wxl::MapLight older(&old);
        Check(CanKeep(&api) && !CanKeep(&old) && !CanKeep(nullptr), "a table that does not cover ColourStamp cannot keep rows");
        g_fake.calls = 0;
        Keeper keeper;
        keeper.Place(older, &place, world, kLow, kHigh, place.camera, kept);
        const Placed again = keeper.Place(older, &place, world, kLow, kHigh, place.camera, kept);
        Check(g_fake.calls == 2 && keeper.Kept() == 0 && again.count == 2, "such a table is asked at every draw");
    }

    return test::Result();
}
