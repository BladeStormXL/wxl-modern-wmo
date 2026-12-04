// SPDX-License-Identifier: GPL-3.0-or-later
// A newer root's interior doodads lit as the newer clients light them: their direct and ambient colours from MODD's
// colour, flags, MDDI and the root's ambient volumes, and a direction of their own (the group's centre or a MOLT
// light) where the flags ask for one. The cases the client already lights the same way are left as it lights them.

#pragma once

#include "bind/RootSide.hpp"
#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind::doodadlight
{
    struct Rgb
    {
        float r = 0, g = 0, b = 0;
    };

    /// One doodad's inputs: MODD's colour (0-1) and alpha, its flag byte, its MDDI (1 when none), the WMO's ambient,
    /// its MOLT light's colour x intensity when its alpha names one.
    struct Input
    {
        Rgb color;
        uint8_t alpha = 255;
        uint8_t flags = 0;
        float mddi = 1.0f;
        Rgb ambient;
        bool light = false;
        Rgb lightColor;
    };

    enum class From : uint8_t { kNone, kGroupCentre, kLight };

    /// What is written over the client's colours, and where the light comes from.
    struct Result
    {
        bool direct = false, ambient = false;
        Rgb directColor, ambientColor;
        From from = From::kNone;
        bool lightColour = false;   ///< the MOLT light's colour used (its colour x intensity past 1)
    };

    /// Whether the newer clients light the doodad otherwise than the client (any of the flags 0x2, 0x4, 0x8, 0x10,
    /// 0x40, 0x80): the rest are left as the client lights them.
    inline bool Differs(uint8_t flags) { return (flags & 0xDE) != 0; }
    Result Compute(const Input& in);

    void Configure(bool enabled);
    bool Enabled();

    /// After the client made the doodad of an interior def group of a newer root: its colours written, its direction
    /// kept (CMapDoodadDef::SelectLights reads it).
    void Apply(const RootSide& side, gen::CMapObj* root, gen::CMapObjDef* def, gen::CMapObjDefGroup* defGroup, uint16_t ref,
               const gen::SMODoodadDef& record, gen::CMapDoodadDef* doodad);
    const gen::C3Vector* Direction(const gen::CMapDoodadDef* doodad);
    void Forget(const gen::CMapDoodadDef* doodad);
    void Clear();

    struct Counters
    {
        uint32_t relit = 0, mddi = 0, blackAmbient = 0, flag2 = 0, flag8 = 0, flag40 = 0, flag80 = 0;
        uint32_t moltDirection = 0, moltColour = 0, moltMissing = 0, directions = 0;
    };
    const Counters& Now();
    /// The map's line of doodads relit by case, its counters started again.
    void Summary();
}
