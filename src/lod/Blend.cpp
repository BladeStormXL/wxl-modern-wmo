// SPDX-License-Identifier: GPL-3.0-or-later
// The level shown by its distance band and the fade's pace, the camera's orbit held, the pair of levels drawn.

#include "lod/Blend.hpp"

#include <algorithm>
#include <cmath>

namespace wxl_modern_wmo::lod::blend
{
    namespace
    {
        // lod/Fade.hpp's Bayer thresholds run from 0.5/16 to 15.5/16: a share at or under the first keeps no pixel of
        // the level coming in, one over the last none of the level going out.
        constexpr float kFirstThreshold = 0.5f / 16.0f, kLastThreshold = 15.5f / 16.0f;

        uint32_t Whole(float level)
        {
            return static_cast<uint32_t>(std::clamp(std::floor(level), 0.0f, static_cast<float>(kMaxLevels - 1)));
        }
    }

    float HoldOrbit(float held, float orbit, float seconds, float fall, float rise)
    {
        orbit = std::max(orbit, 0.0f);
        seconds = std::max(seconds, 0.0f);
        if (held > orbit)
            return fall > 0.0f ? std::max(orbit, held - fall * seconds) : orbit;
        return rise > 0.0f ? std::min(orbit, held + rise * seconds) : orbit;
    }

    float ViewDistance(float player, float camera, float heldOrbit, float maxOrbit, bool orbit)
    {
        if (orbit && heldOrbit <= maxOrbit)
            return std::max(player - heldOrbit, 0.0f);
        return std::max(std::min(camera, player), 0.0f);
    }

    float BandWidth(float start, float below, float yards, float share)
    {
        const float width = std::max(std::max(yards, 0.0f), std::max(share, 0.0f) * start);
        return std::max(std::min(width, start - below), 0.0f);
    }

    float Target(const float* starts, const float* widths, uint32_t levels, float distance, float hysteresis, float shown)
    {
        levels = std::min(levels, kMaxLevels);
        float level = 0.0f;
        for (uint32_t l = 1; l < levels; ++l) {
            const float start = starts[l - 1], width = widths[l - 1];
            if (width > 0.0f)
                level += std::clamp((distance - (start - width)) / width, 0.0f, 1.0f);
            else
                level += distance > start || (shown >= static_cast<float>(l) && distance > hysteresis * start) ? 1.0f : 0.0f;
        }
        return level;
    }

    Moved Step(Shown& s, float target, uint32_t ready, float seconds, float rate, bool snap)
    {
        Moved m;
        ready |= 1;
        // The levels shown have to be drawable: a level that can no longer be is left at once for the nearest lower one.
        uint32_t lo = Whole(s.level);
        if (!(ready >> lo & 1)) {
            while (lo && !(ready >> lo & 1))
                --lo;
            s.level = static_cast<float>(lo), s.way = 0, m.cut = true;
        } else if (s.level > static_cast<float>(lo) && !(ready >> (lo + 1) & 1)) {
            s.level = static_cast<float>(lo), s.way = 0, m.cut = true;
        }
        // How far it may go this frame: through the ready levels next to it, up and down.
        uint32_t up = lo, down = lo;
        while (up + 1 < kMaxLevels && (ready >> (up + 1) & 1))
            ++up;
        while (down && (ready >> (down - 1) & 1))
            --down;
        const float goal = std::clamp(target, static_cast<float>(down), static_cast<float>(up));
        m.held = goal != target;
        const float from = s.level;
        if (s.waiting && !m.held)
            m.late = true, m.lateGap = std::fabs(goal - from);
        s.waiting = m.held;
        if (snap || !(rate > 0.0f)) {
            s.level = goal;
            m.snapped = snap && goal != from;
        } else {
            const float most = rate * std::max(seconds, 0.0f), gap = goal - from;
            if (std::fabs(gap) <= most)
                s.level = goal;
            else
                s.level = from + (gap > 0.0f ? most : -most), m.timed = true;
        }
        const bool wasWhole = from == std::floor(from), whole = s.level == std::floor(s.level);
        m.started = wasWhole && !whole;
        m.ended = !wasWhole && whole;
        const int8_t way = s.level > from ? 1 : s.level < from ? -1 : 0;
        m.reversed = way && s.way && way != s.way && !wasWhole;
        if (whole)
            s.way = 0;
        else if (way)
            s.way = way;
        return m;
    }

    Pair PairOf(float level)
    {
        Pair p;
        const uint32_t lo = Whole(std::max(level, 0.0f));
        const float mix = std::max(level, 0.0f) - static_cast<float>(lo);
        if (mix <= kFirstThreshold || lo + 1 >= kMaxLevels)
            p.lo = p.hi = lo;
        else if (mix > kLastThreshold)
            p.lo = p.hi = lo + 1, p.mix = 1.0f;
        else
            p.lo = lo, p.hi = lo + 1, p.mix = mix, p.both = true;
        return p;
    }

    uint32_t Ahead(const float* starts, const float* widths, uint32_t levels, float distance, float yards, float hysteresis, float shown)
    {
        yards = std::max(yards, 0.0f);
        return Needed(Target(starts, widths, levels, std::max(distance - yards, 0.0f), hysteresis, shown),
                      Target(starts, widths, levels, distance + yards, hysteresis, shown));
    }

    uint32_t Needed(float shown, float target)
    {
        const uint32_t lo = Whole(std::min(shown, target));
        const uint32_t hi = std::min<uint32_t>(static_cast<uint32_t>(std::max(std::ceil(std::max(shown, target)), 0.0f)), kMaxLevels - 1);
        uint32_t mask = 0;
        for (uint32_t l = lo; l <= hi; ++l)
            mask |= 1u << l;
        return mask;
    }
}
