// SPDX-License-Identifier: GPL-3.0-or-later
// The LOD level rule: starts by distance and radius, the way up at once and down past the hysteresis band, the
// placement the camera is in, files missing at a level, interiors, and corrected thresholds.

#include "Check.hpp"
#include "lod/Fade.hpp"
#include "lod/Select.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace
{
    using namespace wxl_modern_wmo::lod;
    using test::Check;

    /// The first defaults (300 / 600 / 1200 yards, 12 / 24 / 48 radii): the rule's cases below are worked on them.
    Thresholds Classic()
    {
        Thresholds t;
        t.minimum[0] = 300.0f, t.minimum[1] = 600.0f, t.minimum[2] = 1200.0f;
        t.factor[0] = 12.0f, t.factor[1] = 24.0f, t.factor[2] = 48.0f;
        return t;
    }

    void Starts()
    {
        const Thresholds t = Classic();
        const Thresholds defaults;
        Check(Start(defaults, 1, 10.0f) == 550.0f && Start(defaults, 2, 10.0f) == 900.0f && Start(defaults, 3, 10.0f) == 1200.0f &&
                  Start(defaults, 1, 40.0f) == 800.0f && Start(defaults, 2, 40.0f) == 1440.0f,
              "the defaults: 550 / 900 / 1200 yards, 20 / 36 / 48 radii");
        Check(Start(t, 1, 10.0f) == 300.0f && Start(t, 1, 40.0f) == 480.0f, "level 1 starts past max(300, 12 x radius)");
        Check(Start(t, 2, 10.0f) == 600.0f && Start(t, 2, 40.0f) == 960.0f, "level 2 past max(600, 24 x radius)");
        Check(Start(t, 3, 10.0f) == 1200.0f && Start(t, 3, 40.0f) == 1920.0f, "level 3 past max(1200, 48 x radius)");
        Thresholds half = t;
        half.scale = 0.5f;
        Check(Start(half, 1, 10.0f) == 150.0f && Start(half, 1, 40.0f) == 240.0f && Start(half, 4, 10.0f) == 1200.0f,
              "LodDistanceScale 0.5: every start halved, the levels past the third still doubling");
        Thresholds fog = Classic();
        fog.scale = 0.5f, fog.fog = 490.0f, fog.view[0] = 0.55f, fog.view[1] = 0.8f, fog.view[2] = 1.0f;
        Check(std::fabs(Start(fog, 1, 1.0f) - 269.5f) < 0.01f && std::fabs(Start(fog, 2, 1.0f) - 392.0f) < 0.01f && Start(fog, 3, 1.0f) == 490.0f &&
                  Start(fog, 1, 30.0f) == 269.5f && Start(fog, 1, 60.0f) == 360.0f && Start(fog, 3, 60.0f) == 490.0f && Start(fog, 4, 1.0f) == 490.0f,
              "the fog's rule: shares of where the fog starts, the radii's term kept, none past the fog");
        Check(Start(t, 4, 10.0f) == 2400.0f && Start(t, 5, 10.0f) == 4800.0f && Start(t, 4, 40.0f) == 3840.0f,
              "each level past the third twice as far as the one before");
    }

    void Levels()
    {
        const Thresholds t = Classic();
        Check(Select(t, 200.0f, 10.0f, 4, 0, false) == 0 && Select(t, 302.0f, 10.0f, 4, 0, false) == 1 &&
                  Select(t, 602.0f, 10.0f, 4, 0, false) == 2 && Select(t, 1202.0f, 10.0f, 4, 0, false) == 3,
              "the highest level whose start the distance passes");
        Check(Select(t, 10000.0f, 10.0f, 3, 0, false) == 2 && Select(t, 10000.0f, 10.0f, 1, 0, false) == 0,
              "no level past the root's (numLod counts the base)");
        Check(Select(t, 10000.0f, 10.0f, 4, 2, true) == 0, "the placement the camera is in draws its base");
        Check(Select(t, 1400.0f, 10.0f, 4, 0, false) == 3, "going up: at once, several levels at a time");
        Check(Select(t, 2000.0f, 10.0f, 5, 0, false) == 3 && Select(t, 2402.0f, 10.0f, 5, 0, false) == 4,
              "a root with a fourth level draws its third between 1,200 and 2,400 yards, its fourth past them");
        // Down: level 2 (start 600) is kept down to 0.85 x 600 = 510.
        Check(Select(t, 580.0f, 10.0f, 4, 2, false) == 2 && Select(t, 512.0f, 10.0f, 4, 2, false) == 2,
              "going down: a level kept inside its hysteresis band");
        Check(Select(t, 508.0f, 10.0f, 4, 2, false) == 1 && Select(t, 240.0f, 10.0f, 4, 2, false) == 0,
              "going down: below the band, the highest level still inside its own band");
        Check(Select(t, 256.0f, 10.0f, 4, 1, false) == 1 && Select(t, 254.0f, 10.0f, 4, 1, false) == 0,
              "level 1 kept down to 0.85 x 300 = 255");
        // A big group starts later.
        Check(Select(t, 400.0f, 50.0f, 4, 0, false) == 0 && Select(t, 602.0f, 50.0f, 4, 0, false) == 1,
              "the start follows the group's radius (50: level 1 at 600)");
    }

    void Files()
    {
        // Files at levels 0, 1, 3 (none at 2).
        const uint32_t mask = 0b1011;
        auto same = [](Choice c, bool drawn, uint32_t level) { return c.drawn == drawn && c.level == level; };
        Check(same(Resolve(0, mask, true), true, 0) && same(Resolve(1, mask, false), true, 1) &&
                  same(Resolve(3, mask, true), true, 3),
              "a group with a file at the level draws it");
        Check(same(Resolve(2, mask, false), true, 1), "an exterior group without a file at the level draws the nearest lower one");
        Check(same(Resolve(2, mask, true), false, 2), "an interior group without a file at the level is not drawn there");
        Check(same(Resolve(3, 0, false), true, 0), "a group with no level files draws its base");
    }

    void Corrected()
    {
        Thresholds t;
        Check(Sanitize(t), "the defaults need no correction");
        Thresholds bad;
        bad.minimum[0] = -5.0f, bad.minimum[1] = 100.0f, bad.minimum[2] = 50.0f;
        bad.factor[0] = NAN, bad.factor[1] = 3.0f, bad.factor[2] = 2.0f;
        bad.hysteresis = 1.5f;
        Check(!Sanitize(bad) && bad.minimum[0] == 0.0f && bad.minimum[2] == 100.0f && bad.factor[0] == 0.0f &&
                  bad.factor[2] == 3.0f && bad.hysteresis == 1.0f,
              "thresholds corrected: none negative or NaN, each level no earlier than the one below, hysteresis at most 1");
        Thresholds zero;
        zero.hysteresis = 0.0f;
        Check(!Sanitize(zero) && zero.hysteresis == 0.85f, "a hysteresis of 0 back to the default");
    }

    void Lead()
    {
        Thresholds t = Classic();
        t.lead = 40.0f;
        Check(Select(t, 250.0f, 10.0f, 4, 0, false) == 0 && Select(t, 262.0f, 10.0f, 4, 0, false) == 1,
              "the band: level 1 chosen 40 yards before its start (300)");
        Check(Select(t, 562.0f, 10.0f, 4, 0, false) == 2 && Select(t, 1162.0f, 10.0f, 4, 0, false) == 3,
              "the band applies to every level");
        // Down keeps the hysteresis band whatever the lead: level 1 kept down to 255.
        Check(Select(t, 256.0f, 10.0f, 4, 1, false) == 1 && Select(t, 254.0f, 10.0f, 4, 1, false) == 0,
              "going down: the hysteresis band as before");
        // A camera standing still anywhere never changes the level it reached: no flicker at the limit.
        bool steady = true;
        for (float lead : {0.0f, 40.0f, 200.0f}) {
            Thresholds u = Classic();
            u.lead = lead;
            for (float d = 0.0f; d < 1500.0f; d += 1.0f) {
                uint32_t current = 0;
                for (int n = 0; n < 4; ++n)
                    current = Select(u, d, 10.0f, 4, current, false);
                steady &= Select(u, d, 10.0f, 4, current, false) == current;
            }
        }
        Check(steady, "a still camera at any distance keeps its level (lead 0, 40, 200)");
        // Walking out and back across a limit changes the level once each way, not at every step.
        uint32_t current = 0, changes = 0;
        for (float d = 200.0f; d < 400.0f; d += 0.5f) {
            const uint32_t next = Select(t, d, 10.0f, 4, current, false);
            changes += next != current, current = next;
        }
        for (float d = 400.0f; d > 200.0f; d -= 0.5f) {
            const uint32_t next = Select(t, d, 10.0f, 4, current, false);
            changes += next != current, current = next;
        }
        Check(changes == 2 && current == 0, "out and back across level 1: one change each way");
        Thresholds bad;
        bad.lead = -3.0f;
        Check(!Sanitize(bad) && bad.lead == 0.0f, "a negative lead corrected to 0");
    }

    void Fades()
    {
        using namespace fade;
        // Every pixel of a 4x4 block has its own threshold, each rank once.
        bool seen[16] = {};
        for (uint32_t y = 0; y < 4; ++y)
            for (uint32_t x = 0; x < 4; ++x)
                seen[static_cast<uint32_t>(Bayer(x, y) * 16.0f)] = true;
        bool all = true;
        for (bool b : seen)
            all &= b;
        Check(all && Bayer(0, 0) == 0.5f / 16.0f && Bayer(4, 4) == Bayer(0, 0) && Bayer(1, 0) == 8.5f / 16.0f,
              "the Bayer thresholds: sixteen ranks per 4x4 block, repeating");
        // Complementary: exactly one of the two draws keeps a pixel, at every mix.
        bool complementary = true, share = true, unfaded = true;
        for (int step = 0; step <= 64; ++step) {
            const float mix = static_cast<float>(step) / 64.0f;
            uint32_t entering = 0;
            for (uint32_t y = 0; y < 4; ++y)
                for (uint32_t x = 0; x < 4; ++x) {
                    const float b = Bayer(x, y);
                    const bool in = Keep(Role::kEnter, mix, b), out = Keep(Role::kLeave, mix, b);
                    complementary &= in != out;
                    unfaded &= Keep(Role::kNone, mix, b);
                    entering += in;
                }
            share &= entering == static_cast<uint32_t>(std::max(0.0f, std::ceil(mix * 16.0f - 0.5f)));
        }
        Check(complementary, "the entering and the leaving draws keep complementary pixels at every mix");
        Check(share, "the entering level keeps the 16 x mix (rounded) pixels of each 16 whose threshold is below it");
        Check(unfaded, "a draw outside a fade keeps every pixel");
        Check(!Keep(Role::kEnter, 0.0f, Bayer(3, 3)) && Keep(Role::kLeave, 0.0f, Bayer(3, 3)) &&
                  Keep(Role::kEnter, 1.0f, Bayer(3, 3)) && !Keep(Role::kLeave, 1.0f, Bayer(3, 3)),
              "mix 0: only the leaving level; mix 1: only the entering one");
        // The pixel row (x * threshold + y >= 0 keeps the pixel) is the rule of Keep, for every threshold, role, mirror and mix.
        bool rowRule = true;
        for (int step = 0; step <= 64; ++step) {
            const float mix = static_cast<float>(step) / 64.0f + 0.001f;   // off the thresholds' own values
            for (uint32_t y = 0; y < 4; ++y)
                for (uint32_t x = 0; x < 4; ++x)
                    for (Role role : {Role::kEnter, Role::kLeave})
                        for (bool mirrored : {false, true}) {
                            const float b = Bayer(x, y);
                            const Row row = RowOf(role, std::min(mix, 1.0f), mirrored);
                            rowRule &= (row.x * b + row.y >= 0.0f) == Keep(role, std::min(mix, 1.0f), b, mirrored);
                        }
        }
        Check(rowRule, "the pixel row as a slope and an offset keeps the pixels Keep keeps");
        const Row none = RowOf(Role::kNone, 0.25f);
        Check(none.x == 0.0f && none.y >= 0.0f, "no role: the row keeps everything");
        // A draw that keeps no pixel is not made.
        bool draws = true;
        for (int step = 0; step <= 64; ++step) {
            const float mix = static_cast<float>(step) / 64.0f;
            for (Role role : {Role::kEnter, Role::kLeave}) {
                uint32_t kept = 0, keptMirrored = 0;
                for (uint32_t y = 0; y < 4; ++y)
                    for (uint32_t x = 0; x < 4; ++x)
                        kept += Keep(role, mix, Bayer(x, y)), keptMirrored += Keep(role, mix, Bayer(x, y), true);
                draws &= Draws(role, mix) == (kept > 0) && Draws(role, mix) == (keptMirrored > 0);
            }
        }
        Check(draws, "a draw is made exactly when it keeps a pixel (the entering level at mix 0, the leaving one at 1: none)");
        Check(!Draws(Role::kEnter, 0.0f) && Draws(Role::kLeave, 0.0f) && Draws(Role::kEnter, 1.0f) && !Draws(Role::kLeave, 1.0f),
              "the ends of a fade draw one level");
        // Time.
        float mix = 0.0f;
        int frames = 0;
        while (mix < 1.0f && frames < 1000)
            mix = Advance(mix, 1.0f / 60.0f, 0.6f), ++frames;
        Check(frames >= 35 && frames <= 37, "a 0.6 second fade ends after 36 frames at 60 fps");
        Check(Advance(0.2f, 0.1f, 0.0f) == 1.0f && Advance(0.2f, 0.1f, -1.0f) == 1.0f, "duration 0: at once");
        Check(Advance(0.5f, -1.0f, 1.0f) == 0.5f && Advance(0.9f, 5.0f, 1.0f) == 1.0f, "never backwards, never past 1");
        Check(Reverse(0.3f) == 0.7f && Reverse(Reverse(0.3f)) == 0.3f,
              "a fade turned round: the level now entering keeps the share it had on screen");
        // Turned round mid-way: the pixels on screen at the turn are the same ones before and after.
        bool continuous = true;
        for (uint32_t y = 0; y < 4; ++y)
            for (uint32_t x = 0; x < 4; ++x) {
                const float b = Bayer(x, y);
                const float before = 0.4f;   // A entering at 0.4, B leaving; then B comes back in, A going out
                continuous &= Keep(Role::kEnter, before, b) == Keep(Role::kLeave, Reverse(before), b, true);
                continuous &= Keep(Role::kLeave, before, b) == Keep(Role::kEnter, Reverse(before), b, true);
            }
        Check(continuous, "turned round (thresholds mirrored), no pixel changes level at the turn");

        // Whether a cross-fade is dithered: the programs ready, and the draw in progress one of the two draws.
        Check(!ProgramsReady() && !Dithering(), "no programs ready, no dithered draw");
        SetPrograms(true);
        Check(ProgramsReady(), "the pixel programs of the fade ready");
        {
            const Scope alone(Role::kEnter, 0.7f);
            Check(CurrentRole() == Role::kEnter && !Dithering(), "a level drawn whole in a fade's role is not dithering");
            {
                const Scope both(Role::kLeave, 0.7f, false, true);
                Check(CurrentRole() == Role::kLeave && Dithering(), "one of the two draws of a dithered fade");
            }
        }
        Check(CurrentRole() == Role::kNone && !Dithering(), "the scope ends the dithered draw");
        SetPrograms(false);
    }
}

int main()
{
    Starts();
    Levels();
    Files();
    Corrected();
    Lead();
    Fades();
    return test::Result();
}
