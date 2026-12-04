// SPDX-License-Identifier: GPL-3.0-or-later
// The newer clients' doodad light (the lighting parameters and the MOLT colour applied to a doodad), written over the
// client's AdjustLightmap result; the directions by doodad.

#include "bind/DoodadLight.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace wxl_modern_wmo::bind::doodadlight
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        bool g_enabled = true;
        std::unordered_map<const CMapDoodadDef*, C3Vector> g_directions;
        Counters g_counters;

        float Biggest(const Rgb& c) { return std::max(c.r, std::max(c.g, c.b)); }
        Rgb Scale(const Rgb& c, float s) { return {c.r * s, c.g * s, c.b * s}; }
        Rgb Add(const Rgb& a, const Rgb& b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }

        /// A sum brought back under 1 by its largest channel.
        Rgb Norm(const Rgb& c)
        {
            const float big = Biggest(c);
            const Rgb s = big > 1.0f ? Scale(c, 1.0f / big) : c;
            return {std::min(s.r, 1.0f), std::min(s.g, 1.0f), std::min(s.b, 1.0f)};
        }

        /// The direct colour's value raised to at least `limit` / 255 (the hue kept).
        Rgb Fix(const Rgb& c, uint8_t limit)
        {
            float big = Biggest(c);
            if (big <= 0.00001f)
                big = 1.0f / 255.0f;
            const float l = limit / 255.0f;
            return big < l ? Scale(c, l / big) : c;
        }

        /// The ambient's value lowered to at most `limit` / 255.
        Rgb Cap(const Rgb& c, uint8_t limit)
        {
            float big = Biggest(c);
            if (big <= 0.00001f)
                big = 1.0f / 255.0f;
            const float l = limit / 255.0f;
            return big > l ? Scale(c, l / big) : c;
        }

        Rgb FromImVector(const CImVector& c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f}; }

        void Write(CImVector& out, const Rgb& c)
        {
            auto channel = [](float v) { return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
            out.r = channel(c.r), out.g = channel(c.g), out.b = channel(c.b);
        }

        /// The WMO's interior ambient: MAVG's first record of a doodad set the placement shows (set 0 or its own), else
        /// its first; MAVD's first; else MOHD's.
        Rgb Ambient(const RootSide& side, const CMapObj* root, const CMapObjDef* def)
        {
            if (side.globalAmbient && side.globalAmbientCount) {
                const uint8_t* entry = side.globalAmbient;
                for (uint32_t i = 0; i < side.globalAmbientCount; ++i) {
                    uint16_t set;
                    std::memcpy(&set, side.globalAmbient + 48 * i + 0x24, 2);
                    if (set == 0 || set == static_cast<uint16_t>(def->m_doodadSet)) {
                        entry = side.globalAmbient + 48 * i;
                        break;
                    }
                }
                CImVector c;
                std::memcpy(&c, entry + 0x14, 4);
                return FromImVector(c);
            }
            CImVector c;
            std::memcpy(&c, &root->m_header->m_ambColor, 4);
            return FromImVector(c);
        }

        C3Vector Transform(const C3Vector& p, const C44Matrix& m)
        {
            return {p.x * m.a0 + p.y * m.b0 + p.z * m.c0 + m.d0, p.x * m.a1 + p.y * m.b1 + p.z * m.c1 + m.d1,
                    p.x * m.a2 + p.y * m.b2 + p.z * m.c2 + m.d2};
        }
    }

    Result Compute(const Input& in)
    {
        Result out;
        Rgb color = in.color;
        const uint8_t f = in.flags;
        const bool has4 = (f & 0x4) || (f & 0x40);
        Rgb ambients = in.ambient;
        if (f & 0x8) {
            ambients = color;
            out.ambient = true, out.ambientColor = color;
        }
        if (has4) {
            if (f & 0x40) {
                color = {};
                out.direct = true, out.directColor = {};
            } else if (in.alpha != 255 && in.light) {
                out.from = From::kLight;
                if (Biggest(in.lightColor) > 1.0f) {
                    color = Norm(in.lightColor);
                    out.lightColour = true;
                }
                if (!(f & 0x2))
                    out.direct = true, out.directColor = Fix(color, 112);
            }
        }
        if (f & 0x2)
            out.from = in.alpha == 255 ? From::kGroupCentre : (in.light ? From::kLight : From::kNone);
        if (has4 && (f & 0x8))
            return out;
        auto lit = [&] { return (f & 0x80) ? Rgb{} : Scale(color, std::max(in.mddi, 1.0f)); };
        if (f & 0x2) {
            if ((f & 0x10) && !has4)
                color = Norm(Add(lit(), ambients));
        } else {
            if (f & 0x10) {
                ambients = Norm(Add(lit(), ambients));
                color = ambients;
            } else {
                ambients = color;
            }
            color = Fix(color, 112);
            ambients = Cap(ambients, 96);
        }
        if (!has4)
            out.direct = true, out.directColor = color;
        if (!(f & 0x8))
            out.ambient = true, out.ambientColor = ambients;
        return out;
    }

    void Configure(bool enabled) { g_enabled = enabled; }
    bool Enabled() { return g_enabled; }

    void Apply(const RootSide& side, CMapObj* root, CMapObjDef* def, CMapObjDefGroup* defGroup, uint16_t ref,
               const SMODoodadDef& record, CMapDoodadDef* doodad)
    {
        const uint8_t flags = static_cast<uint8_t>(record.m_flags >> 24);
        if (!g_enabled || !doodad || !(doodad->m_flags & 0x2) || !Differs(flags))
            return;
        Input in;
        in.color = FromImVector(record.m_color);
        in.alpha = record.m_color.a;
        in.flags = flags;
        if ((flags & 0x10) && ref < side.doodadColorScaleCount)
            in.mddi = side.doodadColorScales[ref];
        in.ambient = Ambient(side, root, def);
        const SMOLight* light = nullptr;
        if (in.alpha != 255) {
            if (in.alpha < side.lightCount && root->m_lightList) {
                light = &root->m_lightList[in.alpha];
                in.light = true;
                in.lightColor = Scale(FromImVector(light->m_color), light->m_intensity);
            } else if ((flags & 0x4) || (flags & 0x2)) {
                ++g_counters.moltMissing;
            }
        }
        const Result out = Compute(in);
        if (out.direct)
            Write(doodad->m_m2DiffuseColor, out.directColor);
        if (out.ambient)
            Write(doodad->m_m2AmbientColor, out.ambientColor);
        ++g_counters.relit;
        g_counters.mddi += (flags & 0x10) && Biggest(in.color) > 0.0f;
        g_counters.blackAmbient += (flags & 0x10) && Biggest(in.color) <= 0.0f;
        g_counters.flag2 += (flags & 0x2) != 0, g_counters.flag8 += (flags & 0x8) != 0;
        g_counters.flag40 += (flags & 0x40) != 0, g_counters.flag80 += (flags & 0x80) != 0;
        g_counters.moltColour += out.lightColour, g_counters.moltDirection += out.from == From::kLight && !out.lightColour;
        // The direction the newer clients light it from: the light's place or the group's centre, toward the doodad.
        C3Vector from{};
        if (out.from == From::kLight && light)
            from = Transform(light->m_position, def->m_mat);
        else if (out.from == From::kGroupCentre)
            from = {(defGroup->m_bbox.b.x + defGroup->m_bbox.t.x) * 0.5f, (defGroup->m_bbox.b.y + defGroup->m_bbox.t.y) * 0.5f,
                    (defGroup->m_bbox.b.z + defGroup->m_bbox.t.z) * 0.5f};
        else
            return;
        const C3Vector at = Transform(record.m_position, def->m_mat);
        C3Vector d{at.x - from.x, at.y - from.y, at.z - from.z};
        const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        if (length > 0.0001f) {
            g_directions[doodad] = {d.x / length, d.y / length, d.z / length};
            ++g_counters.directions;
        }
    }

    const C3Vector* Direction(const CMapDoodadDef* doodad)
    {
        const auto it = g_directions.find(doodad);
        return it == g_directions.end() ? nullptr : &it->second;
    }

    void Forget(const CMapDoodadDef* doodad) { g_directions.erase(doodad); }

    void Clear()
    {
        g_directions.clear();
        g_counters = {};
    }

    const Counters& Now() { return g_counters; }

    void Summary()
    {
        const Counters& c = g_counters;
        if (c.relit)
            wxl::Log::Info("map object doodads: {} relit as the newer clients light them (MDDI {}, black with MDDI: the ambient {}, "
                           "0x2 {}, 0x8 {}, 0x40 {}, 0x80 {}; MOLT: direction {}, colour {}, index past MOLT {}), {} with a direction "
                           "of their own", c.relit, c.mddi, c.blackAmbient, c.flag2, c.flag8, c.flag40, c.flag80, c.moltDirection,
                           c.moltColour, c.moltMissing, c.directions);
        g_counters = {};
    }
}
