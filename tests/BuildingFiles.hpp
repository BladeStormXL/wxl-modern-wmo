// SPDX-License-Identifier: GPL-3.0-or-later
// The made-up files of the buildings' tests: a newer client's root and its groups, every value of its own to be known again.

#pragma once

#include "BuildingLoad.hpp"

#include "wxl/formats/Chunks.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace building_files
{
    using building_load::Bytes;
    using wxl::formats::Tag;

    inline void Put(Bytes& out, const char (&tag)[5], const void* data, size_t size)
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
        std::vector<uint32_t> files;     // its groups' files, then each far level's (GFID)
    };

    /// A newer client's root. Its header's ambient colour is 11 22 33 44, the doodad sets 4 and 0 have 41 42 43 44 and 01 02 03 04,
    /// the first volume 51 52 53 54. Materials: 0 shader 13 cut out, two sided, glowing at night, three pictures; 1 shader 23
    /// without its first picture and with all the others; 2 shader 5 without a second picture.
    inline Bytes RootFile(const RootOptions& o = {})
    {
        Bytes f;
        const uint32_t version = 17;
        Put(f, "MVER", &version, 4);
        uint8_t mohd[64] = {};
        Set<uint32_t>(mohd + 4, o.groups);
        Set<uint32_t>(mohd + 0x1C, 0x44332211);
        Set<uint16_t>(mohd + 0x3C, o.files.empty() ? o.flags : static_cast<uint16_t>(o.flags | 0x10));
        Set<uint16_t>(mohd + 0x3E, static_cast<uint16_t>(o.files.size() / o.groups));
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
        if (!o.files.empty())
            Put(f, "GFID", o.files.data(), 4 * o.files.size());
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
        char ambientFirst = 0x71;        // of its four bytes
        uint32_t material = 1;           // of the last batch
        bool batches = true;
        bool tree = true;                // without one the client's load leaves the group out
        float x = 0.0f;
    };

    inline uint8_t ColourByte(uint32_t list, uint32_t vertex, uint32_t channel) { return static_cast<uint8_t>(60 + 90 * list + 11 * vertex + 40 * channel); }

    /// A group of three batches of one triangle: a door's, one inside, one outside. Every colour has another byte in each channel.
    inline Bytes GroupFile(const GroupOptions& o = {})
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
        if (o.tree)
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
        {
            const char colour[4] = {o.ambientFirst, 0x72, 0x73, 0x74};
            Put(mogp, "MDAL", colour, sizeof colour);
        }
        Bytes f;
        const uint32_t version = 17;
        Put(f, "MVER", &version, 4);
        Put(f, "MOGP", mogp.data(), mogp.size());
        return f;
    }

    inline const char* Named(uint32_t id)
    {
        static char name[64];
        if (id < 1000 || id == 1003)
            return nullptr;
        std::snprintf(name, sizeof name, "world\\wmo\\wall_%u.blp", id);
        return name;
    }
}
