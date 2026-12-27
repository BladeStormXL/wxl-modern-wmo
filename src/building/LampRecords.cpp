// SPDX-License-Identifier: GPL-3.0-or-later
// The light records read by offset, each value held to what wxl.gxlamps takes: one lamp it does not take refuses its whole list.

#include "building/LampRecords.hpp"

#include "draw/MapLightRows.hpp"

#include "wxl/formats/Chunks.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace wxl_modern_wmo::building::lamps
{
    namespace
    {
        using wxl::formats::Chunk;
        using wxl::formats::Chunks;
        using wxl::formats::Tag;

        constexpr float kMost = WXL_GX_LAMPS_MAX_VALUE;
        constexpr float kQuarterTurn = 1.5707963f;

        /// A record of the root's list (MNLD).
        namespace root_light
        {
            constexpr size_t kSize = 184;
            constexpr size_t kKind = 0x00, kNumber = 0x04, kSet = 0x0C, kColour = 0x10, kPlace = 0x14, kRotation = 0x20, kStart = 0x2C,
                             kEnd = 0x30, kStrength = 0x34, kEdgePower = 0x7C, kInner = 0x80, kOuter = 0x84, kTimes = 0x8A;
            constexpr uint32_t kPoint = 0, kSpot = 1;
        }

        /// A record of a group's list (MOLP): the distances come before the strength.
        namespace group_light
        {
            constexpr size_t kSize = 44;
            constexpr size_t kNumber = 0x00, kColour = 0x04, kPlace = 0x08, kStart = 0x14, kEnd = 0x18, kStrength = 0x1C;
        }

        template <class T>
        T At(const uint8_t* record, size_t offset)
        {
            T value;
            std::memcpy(&value, record + offset, sizeof value);
            return value;
        }

        /// A finite number the service takes (false for a NaN).
        bool Told(float value) { return std::fabs(value) <= kMost; }

        /// A half-precision number.
        float Half(uint16_t bits)
        {
            const int exponent = bits >> 10 & 0x1F;
            const auto fraction = static_cast<float>(bits & 0x3FF);
            const float value = exponent == 0    ? std::ldexp(fraction, -24)
                                : exponent == 31 ? INFINITY
                                                 : std::ldexp(fraction + 1024.0f, exponent - 25);
            return bits & 0x8000 ? -value : value;
        }

        /// What every record has: a place, a colour (the bytes blue, green, red, as they are) times its strength, and its two
        /// distances. False: it lights nothing, or no such lamp can be told.
        bool Make(const uint8_t* record, size_t place, size_t colour, float strength, float start, float end, WXL_GxLamp& out)
        {
            if (!Told(strength) || !Told(start) || !Told(end) || !(strength > 0.0f) || !(end > 0.0f))
                return false;
            float at[3], light[3];
            for (size_t i = 0; i < 3; ++i)
            {
                at[i] = At<float>(record, place + 4 * i);
                light[i] = static_cast<float>(record[colour + 2 - i]) / 255.0f * strength;
                if (!Told(at[i]))
                    return false;
            }
            if (light[0] + light[1] + light[2] <= 0.0f)
                return false;
            out = wxl::GxLamps::Lamp(at, light, std::clamp(start, 0.0f, end), end);
            return true;
        }

        /// The way a spot shines: up, turned about x, then y, then z; the angles of the file are whole openings. No document says either:
        /// it is how the spots of the map light files stand (some open past a quarter turn, up to which a cone goes from its axis), and the
        /// one known building with such a light has walls in its reach that way and none the other way.
        bool MakeSpot(const uint8_t* record, WXL_GxLamp& lamp)
        {
            float turn[3];
            for (size_t i = 0; i < 3; ++i)
                if (turn[i] = At<float>(record, root_light::kRotation + 4 * i); !Told(turn[i]))
                    return false;
            const float inner = At<float>(record, root_light::kInner) * 0.5f, outer = At<float>(record, root_light::kOuter) * 0.5f;
            if (!Told(inner) || !Told(outer) || !(outer > 0.0f))
                return false;
            const float up[3] = {0.0f, -std::sin(turn[0]), std::cos(turn[0])};
            const float about[3] = {std::sin(turn[1]) * up[2], up[1], std::cos(turn[1]) * up[2]};
            lamp.direction[0] = std::cos(turn[2]) * about[0] - std::sin(turn[2]) * about[1];
            lamp.direction[1] = std::sin(turn[2]) * about[0] + std::cos(turn[2]) * about[1];
            lamp.direction[2] = about[2];
            lamp.outerAngle = std::min(outer, kQuarterTurn);
            lamp.innerAngle = std::clamp(inner, 0.0f, lamp.outerAngle);
            const float power = At<float>(record, root_light::kEdgePower);
            lamp.edgePower = Told(power) && power > 0.0f ? power : 1.0f;
            lamp.flags = WXL_GX_LAMP_CONE;
            return true;
        }

        FileLamp FromRoot(const uint8_t* record)
        {
            using namespace root_light;
            FileLamp made;
            made.number = At<uint32_t>(record, kNumber);
            made.set = At<uint32_t>(record, kSet);
            const uint32_t kind = At<uint32_t>(record, kKind);
            const float times = Half(At<uint16_t>(record, kTimes));   // 0 stands for 1
            made.good = (kind == kPoint || kind == kSpot) &&
                        Make(record, kPlace, kColour, At<float>(record, kStrength) * (times == 0.0f ? 1.0f : times), At<float>(record, kStart),
                             At<float>(record, kEnd), made.lamp) &&
                        (kind == kPoint || MakeSpot(record, made.lamp));
            return made;
        }

        FileLamp FromGroup(const uint8_t* record)
        {
            using namespace group_light;
            FileLamp made;
            made.number = At<uint32_t>(record, kNumber);
            made.good = Make(record, kPlace, kColour, At<float>(record, kStrength), At<float>(record, kStart), At<float>(record, kEnd), made.lamp);
            return made;
        }

        /// The doodad set of the record at `index`: that of the run (first, count: one a set) it stands in; 0 without one.
        uint32_t SetOf(std::span<const uint8_t> runs, uint32_t index)
        {
            for (size_t set = 0; (set + 1) * 8 <= runs.size(); ++set)
            {
                const auto first = At<uint32_t>(runs.data(), set * 8), count = At<uint32_t>(runs.data(), set * 8 + 4);
                if (index >= first && index - first < count)
                    return static_cast<uint32_t>(set);
            }
            return 0;
        }
    }

    bool RootLamps(std::span<const uint8_t> file, std::vector<FileLamp>& out)
    {
        out.clear();
        Chunk list;
        if (!Chunks(file).Find(Tag("MNLD"), list) || list.data.size() < root_light::kSize)
            return false;
        const size_t count = list.data.size() / root_light::kSize;
        out.reserve(count);
        for (size_t i = 0; i < count; ++i)
            out.push_back(FromRoot(list.data.data() + i * root_light::kSize));
        return true;
    }

    bool GroupLamps(std::span<const uint8_t> body, std::vector<FileLamp>& out)
    {
        Chunk list, runs;
        const Chunks chunks(body);
        if (!chunks.Find(Tag("MOLP"), list))
            return false;
        chunks.Find(Tag("MLSP"), runs);
        const size_t before = out.size();
        for (size_t i = 0; (i + 1) * group_light::kSize <= list.data.size(); ++i)
        {
            FileLamp made = FromGroup(list.data.data() + i * group_light::kSize);
            if (std::any_of(out.begin(), out.end(), [&](const FileLamp& other) { return other.number == made.number; }))
                continue;
            made.set = SetOf(runs.data, static_cast<uint32_t>(i));
            out.push_back(made);
        }
        return out.size() != before;
    }

    bool Place(const WXL_GxLamp& lamp, const float* m, float scale, WXL_GxLamp& out)
    {
        out = lamp;
        draw::maplight::Point(m, lamp.place, out.place);
        out.start = lamp.start * scale;
        out.end = lamp.end * scale;
        if (!Told(out.place[0]) || !Told(out.place[1]) || !Told(out.place[2]) || !Told(out.end) || !(out.end > 0.0f))
            return false;
        if (!(lamp.flags & WXL_GX_LAMP_CONE))
            return true;
        draw::maplight::Direction(m, lamp.direction, out.direction);
        const float length = std::hypot(out.direction[0], out.direction[1], out.direction[2]);
        if (!Told(length) || !(length > 1e-6f))
            return false;
        for (float& part : out.direction)
            part /= length;
        return true;
    }
}
