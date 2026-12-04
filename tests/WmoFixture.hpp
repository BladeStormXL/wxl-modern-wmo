// SPDX-License-Identifier: GPL-3.0-or-later
// Map object files made up for the tests, as the client's own files lay them out, and field comparisons.

#pragma once

#include "client/Types.hpp"

#include "wxl/formats/Chunks.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace fixture
{
    using namespace wxl_modern_wmo::client;
    using wxl::formats::Tag;
    using Bytes = std::vector<uint8_t>;

    inline size_t Put(Bytes& out, const char (&tag)[5], const Bytes& data)
    {
        const size_t at = out.size();
        const uint32_t head[2] = {Tag(tag), static_cast<uint32_t>(data.size())};
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), data.begin(), data.end());
        return at;
    }

    inline Bytes Fill(size_t n, uint8_t seed)
    {
        Bytes b(n);
        for (size_t i = 0; i < n; ++i)
            b[i] = static_cast<uint8_t>(seed + i * 7);
        return b;
    }

    /// Two objects' bytes equal, a pointer into each one's own buffer compared as its offset there.
    inline bool SameFields(const void* a, const void* b, size_t size, const Bytes& fa, const Bytes& fb)
    {
        const auto* pa = static_cast<const uint32_t*>(a);
        const auto* pb = static_cast<const uint32_t*>(b);
        const auto ba = reinterpret_cast<uintptr_t>(fa.data()), bb = reinterpret_cast<uintptr_t>(fb.data());
        for (size_t i = 0; i < size / 4; ++i)
        {
            const bool inA = pa[i] >= ba && pa[i] < ba + fa.size() + 1;
            if (inA ? pb[i] - bb != pa[i] - ba : pa[i] != pb[i])
                return false;
        }
        return true;
    }

    /// A root as the client's own files lay it out: every chunk the positional walk reads, in its order.
    inline Bytes MakeRoot(bool skybox, bool nanPortal, bool convexVolume, uint32_t groups)
    {
        Bytes f;
        Put(f, "MVER", {17, 0, 0, 0});
        Bytes mohd(64, 0);
        std::memcpy(&mohd[4], &groups, 4);
        Put(f, "MOHD", mohd);
        Put(f, "MOTX", {'a', '.', 'b', 'l', 'p', 0, 0, 0});
        Bytes momt = Fill(64 * 3, 1);
        for (size_t m = 0; m < 3; ++m)
            for (size_t field : {0x04, 0x0C, 0x18})    // shader 0, both textures at MOTX's first name
                std::memset(&momt[64 * m + field], 0, 4);
        Put(f, "MOMT", momt);
        Put(f, "MOGN", {'g', 0, 0, 0});
        Bytes mogi = Fill(32 * groups, 2);
        for (uint32_t i = 0; i < groups; ++i)
            mogi[32 * i + 2] |= 0x04;       // the skybox flag 0x40000, cleared when there is no skybox
        Put(f, "MOGI", mogi);
        Put(f, "MOSB", skybox ? Bytes{'s', '.', 'm', 0} : Bytes{0, 0, 0, 0});
        Put(f, "MOPV", Fill(12 * 8, 3));
        Bytes mopt(20 * 2, 0);
        const float nan = std::nanf(""), d = 4.0f;
        std::memcpy(&mopt[16], nanPortal ? &nan : &d, 4);
        std::memcpy(&mopt[36], &d, 4);
        Put(f, "MOPT", mopt);
        Put(f, "MOPR", Fill(8 * 4, 4));
        Put(f, "MOVV", Fill(12 * 2, 5));
        Put(f, "MOVB", Fill(4, 6));
        Put(f, "MOLT", Fill(48 * 2, 7));
        Bytes mods(32 * 2, 0);
        const uint32_t set1[2] = {3, 2};
        std::memcpy(&mods[32 + 0x14], set1, 8);
        Put(f, "MODS", mods);
        Put(f, "MODN", {'d', '.', 'm', 'd', 'x', 0, 0, 0});
        Put(f, "MODD", Fill(40 * 5, 8));
        Put(f, "MFOG", Fill(48, 9));
        if (convexVolume)
            Put(f, "MCVP", Fill(16 * 3, 10));
        return f;
    }

    /// A group's sub-chunks in the order the group flags give, as the client's own files lay them out.
    inline Bytes MakeGroup(uint32_t flags, uint32_t vertices)
    {
        Bytes mogp(0x44, 0);
        std::memcpy(&mogp[8], &flags, 4);
        Bytes sub;
        Put(sub, "MOPY", Fill(2 * 4, 1));
        Put(sub, "MOVI", Fill(2 * 12, 2));
        Put(sub, "MOVT", Fill(12 * vertices, 3));
        Put(sub, "MONR", Fill(12 * vertices, 4));
        Put(sub, "MOTV", Fill(8 * vertices, 5));
        Bytes moba(24 * 2, 0);
        Put(sub, "MOBA", moba);
        if (flags & 0x200)
            Put(sub, "MOLR", Fill(2 * 3, 6));
        if (flags & 0x800)
            Put(sub, "MODR", Fill(2 * 5, 7));
        if (flags & 0x1)
        {
            Bytes node(16, 0);
            node[0] = 4;     // one leaf
            Put(sub, "MOBN", node);
            Put(sub, "MOBR", Fill(2 * 4, 8));
        }
        if (flags & 0x4)
            Put(sub, "MOCV", Fill(4 * vertices, 9));
        if (flags & 0x1000)
        {
            Bytes mliq(30 + 8 * 2 * 2 + 1, 0);
            const uint32_t dims[4] = {2, 2, 1, 1};
            std::memcpy(mliq.data(), dims, 16);
            mliq[28] = 5;
            Put(sub, "MLIQ", mliq);
        }
        if (flags & 0x2000000)
            Put(sub, "MOTV", Fill(8 * vertices, 10));
        if (flags & 0x1000000)
            Put(sub, "MOCV", Fill(4 * vertices, 11));
        mogp.insert(mogp.end(), sub.begin(), sub.end());
        Bytes f;
        Put(f, "MVER", {17, 0, 0, 0});
        Put(f, "MOGP", mogp);
        return f;
    }

    /// A root as newer clients lay it out: textures and doodads by FileDataID (no MOTX, MODN, MOSB, MOVV, MOVB), the
    /// group FileDataIDs after the fogs, chunks the client never had among them. Materials: 0 diffuse (texture
    /// 1001), 1 shader 23 (1002, 1003, texture_3 1006, runtime area 1004 1005), 2 shader 7 (texture 9999, which
    /// nothing names). Doodads: three in set 0, by MODI 2001 (scaled by 0.5), 2002 (absent), 2003 (an M3 model).
    /// MOSI names skybox 3001, MAVG gives ambient 0x11223344.
    inline Bytes MakeNewerRoot(uint32_t groups, uint32_t flags = 0x2)
    {
        Bytes f;
        Put(f, "MVER", {17, 0, 0, 0});
        Bytes mohd(64, 0);
        std::memcpy(&mohd[4], &groups, 4);
        std::memcpy(&mohd[0x3C], &flags, 2);
        const float box[6] = {-10, -10, -10, 10, 10, 10};
        std::memcpy(&mohd[0x24], box, sizeof box);
        Put(f, "MOHD", mohd);
        Bytes momt(64 * 3, 0);
        auto put32 = [&](size_t at, uint32_t v) { std::memcpy(&momt[at], &v, 4); };
        put32(0x04, 0), put32(0x0C, 1001);
        put32(64 + 0x04, 23), put32(64 + 0x0C, 1002), put32(64 + 0x18, 1003), put32(64 + 0x24, 1006);
        put32(64 + 0x38, 1004), put32(64 + 0x3C, 1005);
        put32(128 + 0x04, 7), put32(128 + 0x0C, 9999);
        Put(f, "MOMT", momt);
        Put(f, "MOMX", Fill(16 * 3, 1));
        Put(f, "MOGN", {'g', 0, 0, 0});
        Put(f, "MOGI", Bytes(32 * groups, 0));
        Put(f, "MGI2", Bytes(8 * groups, 0));
        Put(f, "MOPV", Bytes());
        Put(f, "MOPT", Bytes());
        Put(f, "MOPR", Bytes());
        Put(f, "MOLT", Bytes());
        Bytes mods(32, 0);
        const uint32_t set0[2] = {0, 3};
        std::memcpy(&mods[0x14], set0, 8);
        Put(f, "MODS", mods);
        const uint32_t modi[3] = {2001, 2002, 2003};
        Put(f, "MODI", Bytes(reinterpret_cast<const uint8_t*>(modi), reinterpret_cast<const uint8_t*>(modi) + 12));
        Bytes modd(40 * 3, 0);
        for (uint32_t i = 0; i < 3; ++i)
        {
            std::memcpy(&modd[40 * i], &i, 4);                     // name index i into MODI
            const float scale = 1.0f;
            std::memcpy(&modd[40 * i + 0x20], &scale, 4);
            const uint8_t color[4] = {200, 100, 50, 255};
            std::memcpy(&modd[40 * i + 0x24], color, 4);
        }
        Put(f, "MODD", modd);
        const float mddi[3] = {0.5f, 1.0f, 1.0f};
        Put(f, "MDDI", Bytes(reinterpret_cast<const uint8_t*>(mddi), reinterpret_cast<const uint8_t*>(mddi) + 12));
        Put(f, "MFOG", Bytes(48, 0));
        Bytes mavg(48 * 2, 0);
        const uint32_t ambient[2] = {0x55667788, 0x11223344};
        const uint16_t sets[2] = {4, 0};
        for (int i = 0; i < 2; ++i)
            std::memcpy(&mavg[48 * i + 0x14], &ambient[i], 4), std::memcpy(&mavg[48 * i + 0x24], &sets[i], 2);
        Put(f, "MAVG", mavg);
        Put(f, "MOSI", {0xB9, 0x0B, 0, 0});
        Bytes gfid(4 * groups);
        for (uint32_t i = 0; i < groups; ++i)
        {
            const uint32_t id = 5000 + i;
            std::memcpy(&gfid[4 * i], &id, 4);
        }
        Put(f, "GFID", gfid);
        return f;
    }

    /// How a made-up box group lays its chunks out.
    enum class Layout
    {
        Client, ///< the client's own order and flags
        Newer,  ///< a newer client's: batches before the vertices, flags without their chunks, wide batch materials
        Wide,   ///< Newer, its faces in MPY2 (flags and material u16): faces 10 and 11 of material 300 with MOQG ground
                ///< types 77 and 88 (MOGX's first face 10), face 9 collision only (material 0xFFFF)
    };

    /// A group holding a 4 x 4 x 4 box around the origin: 8 vertices, 12 faces in one BSP leaf, two batches.
    inline Bytes MakeBox(Layout layout, uint32_t extraFlags = 0)
    {
        const float v[8][3] = {{-2, -2, -2}, {2, -2, -2}, {2, 2, -2}, {-2, 2, -2}, {-2, -2, 2}, {2, -2, 2}, {2, 2, 2}, {-2, 2, 2}};
        const uint16_t tri[12][3] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4},
                                     {1, 2, 6}, {1, 6, 5}, {2, 3, 7}, {2, 7, 6}, {3, 0, 4}, {3, 4, 7}};
        Bytes movt(sizeof v), movi(sizeof tri), mopy(2 * 12, 0), monr(sizeof v, 0), motv(8 * 8, 0), mocv(4 * 8, 0x40);
        std::memcpy(movt.data(), v, sizeof v);
        std::memcpy(movi.data(), tri, sizeof tri);
        for (int i = 0; i < 12; ++i)
            mopy[2 * i] = 0x20;            // a render face, material 0
        Bytes node(16, 0);
        const int16_t none = -1;
        node[0] = 4;                       // a leaf
        std::memcpy(&node[2], &none, 2), std::memcpy(&node[4], &none, 2);
        const uint16_t faces = 12;
        std::memcpy(&node[6], &faces, 2);
        Bytes mobr(2 * 12);
        for (uint16_t i = 0; i < 12; ++i)
            std::memcpy(&mobr[2 * i], &i, 2);
        Bytes moba(24 * 2, 0);
        auto batch = [&](int i, uint32_t start, uint16_t count, uint16_t lo, uint16_t hi, uint8_t flags, uint16_t large) {
            uint8_t* b = &moba[24 * i];
            std::memcpy(b + 0x0C, &start, 4), std::memcpy(b + 0x10, &count, 2), std::memcpy(b + 0x12, &lo, 2);
            std::memcpy(b + 0x14, &hi, 2);
            b[0x16] = flags;
            if (flags & 2)
                std::memcpy(b + 0x0A, &large, 2);
        };
        Bytes mogp(0x44, 0);
        const float box[6] = {-2, -2, -2, 2, 2, 2};
        std::memcpy(&mogp[0x0C], box, sizeof box);
        Bytes sub;
        uint32_t flags = 0x1 | 0x4 | 0x2000 | extraFlags;
        if (layout == Layout::Client)
        {
            batch(0, 0, 18, 0, 7, 0, 0), batch(1, 18, 18, 0, 7, 0, 0);
            Put(sub, "MOPY", mopy), Put(sub, "MOVI", movi), Put(sub, "MOVT", movt), Put(sub, "MONR", monr);
            Put(sub, "MOTV", motv), Put(sub, "MOBA", moba), Put(sub, "MOBN", node), Put(sub, "MOBR", mobr);
            Put(sub, "MOCV", mocv);
        }
        else
        {
            // Materials 0 and 2 by their wide ids; no MOCV though flagged, MNLR in place of the flagged MOLR.
            batch(0, 0, 18, 0, 7, 2, 0), batch(1, 18, 18, 0, 7, 2, 2);
            flags |= 0x200;
            Put(sub, "MOBA", moba), Put(sub, "MOBS", Bytes(24, 0));
            if (layout == Layout::Wide)
            {
                Bytes mpy2(4 * 12, 0);
                for (int i = 0; i < 12; ++i)
                {
                    const uint16_t face[2] = {static_cast<uint16_t>(i == 9 ? 0x08 : i >= 10 ? 0x120 : 0x20),
                                              static_cast<uint16_t>(i == 9 ? 0xFFFF : i >= 10 ? 300 : 1)};
                    std::memcpy(&mpy2[4 * i], face, 4);
                }
                const uint32_t first = 10, ground[2] = {77, 88};
                Put(sub, "MOGX", Bytes(reinterpret_cast<const uint8_t*>(&first), reinterpret_cast<const uint8_t*>(&first) + 4));
                Put(sub, "MPY2", mpy2);
                Put(sub, "MOQG", Bytes(reinterpret_cast<const uint8_t*>(ground), reinterpret_cast<const uint8_t*>(ground) + 8));
            }
            else
                Put(sub, "MOPY", mopy);
            Put(sub, "MOVT", movt);
            Put(sub, "MOVI", movi), Put(sub, "MONR", monr), Put(sub, "MOTV", motv), Put(sub, "MNLR", Bytes(4, 0));
            Put(sub, "MOBN", node), Put(sub, "MOBR", mobr), Put(sub, "MDAL", Bytes(4, 0));
            const uint16_t refs[3] = {0, 1, 2};
            Put(sub, "MODR", Bytes(reinterpret_cast<const uint8_t*>(refs), reinterpret_cast<const uint8_t*>(refs) + 6));
            flags |= 0x800;
        }
        const uint16_t trans = 1, ext = 1;
        std::memcpy(&mogp[8], &flags, 4);
        std::memcpy(&mogp[0x28], &trans, 2), std::memcpy(&mogp[0x2C], &ext, 2);
        mogp.insert(mogp.end(), sub.begin(), sub.end());
        Bytes f;
        Put(f, "MVER", {17, 0, 0, 0});
        Put(f, "MOGP", mogp);
        return f;
    }

    /// A group file with one sub-chunk swapped for another (MOPY for MPY2, MOVI for MOVX), or one dropped.
    inline Bytes Swap(const Bytes& group, const char (&from)[5], const char (&to)[5])
    {
        Bytes out = group;
        const uint32_t want = Tag(from), with = Tag(to);
        for (size_t at = 20 + 0x44; at + 8 <= out.size();)
        {
            uint32_t head[2];
            std::memcpy(head, &out[at], 8);
            if (head[0] == want)
            {
                std::memcpy(&out[at], &with, 4);
                break;
            }
            at += 8 + head[1];
        }
        return out;
    }
}
