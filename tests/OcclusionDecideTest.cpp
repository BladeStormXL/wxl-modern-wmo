// SPDX-License-Identifier: GPL-3.0-or-later
// Which map object groups may be left undrawn, device-free: the verdict over every state a group can be in (a group in
// a cross-fade, a game object's, an interior one, one found seen not long ago is drawn whatever the test says), the
// misses kept drawn for a while and then forgotten, a group's world box under a placement's matrix, and the client's
// camera (the world matrix taking the camera's position off, then the view) against a look-at built by hand.

#include "occlusion/Decide.hpp"

#include <cmath>
#include <cstdio>

using namespace wxl_modern_wmo::occlusion;
using wxl_modern_wmo::client::C44Matrix;
using wxl_modern_wmo::client::CAaBox;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }

    bool Near(float a, float b, float tolerance = 1e-3f) { return std::fabs(a - b) <= tolerance; }
}

int main()
{
    // The verdict.
    {
        Inputs all;
        all.enabled = all.ready = true;
        all.hidden = true;
        Check(Decide(all) == Verdict::Hidden && Testable(all), "a group nothing keeps, said hidden: hidden");
        Inputs seen = all;
        seen.hidden = false;
        Check(Decide(seen) == Verdict::Seen, "said seen: drawn");
        struct Case
        {
            void (*set)(Inputs&);
            Verdict expected;
            const char* what;
        };
        const Case cases[] = {
            { [](Inputs& i) { i.enabled = false; }, Verdict::Off, "the occlusion off: drawn, not tested" },
            { [](Inputs& i) { i.ready = false; }, Verdict::Unknown, "no occlusion this frame (no snapshot, a jump): drawn, not tested" },
            { [](Inputs& i) { i.fading = true; }, Verdict::Fading, "a group in a cross-fade between two levels: drawn, not tested" },
            { [](Inputs& i) { i.moving = true; }, Verdict::Moving, "a game object's placement (it may move): drawn, not tested" },
            { [](Inputs& i) { i.interior = true, i.interiors = false; }, Verdict::Interior, "an interior group with interiors left to the portals: drawn" },
            { [](Inputs& i) { i.missed = true; }, Verdict::Missed, "a group found seen not long ago: drawn, not tested" },
        };
        for (const Case& c : cases)
        {
            Inputs in = all;
            c.set(in);
            Check(Decide(in) == c.expected && !Testable(in), c.what);
        }
        Inputs interior = all;
        interior.interior = true;
        Check(Decide(interior) == Verdict::Hidden && Testable(interior), "an interior group with OcclusionInteriors on is tested like the others");
    }

    // The misses.
    {
        Missed missed;
        missed.Note(42, 100);
        Check(missed.Has(42, 100) && missed.Has(42, 100 + Missed::kFrames - 1), "a miss keeps its group drawn for its frames");
        Check(!missed.Has(42, 100 + Missed::kFrames) && !missed.Has(7, 100), "and no longer; other groups are not kept");
        missed.Note(42, 150);
        Check(missed.Has(42, 150 + Missed::kFrames - 1), "a new miss starts the frames again");
        missed.Note(9, 0xFFFFFFF0u);
        Check(missed.Has(9, 5), "the frames run on past the counter's wrap");
        missed.Note(5, 200);
        missed.Expire(150 + Missed::kFrames);
        Check(missed.Size() == 1, "the runs that ended are forgotten, the others kept");
    }

    // A group's world box under a placement: a quarter turn about z, then a move.
    {
        C44Matrix m{};
        m.a1 = 1.0f, m.b0 = -1.0f, m.c2 = 1.0f, m.d3 = 1.0f; // x -> y, y -> -x
        m.d0 = 1000.0f, m.d1 = -2000.0f, m.d2 = 50.0f;
        CAaBox local{ { 0, 0, 0 }, { 10, 2, 3 } };
        const Box b = WorldBox(local, m);
        Check(Near(b.min[0], 998) && Near(b.max[0], 1000) && Near(b.min[1], -2000) && Near(b.max[1], -1990) && Near(b.min[2], 50) &&
                  Near(b.max[2], 53),
              "a group's box turned and moved: the box of its corners");
        const Box u = Union(b, FromAaBox(CAaBox{ { 990, -1995, 40 }, { 999, -1991, 45 } }));
        Check(Near(u.min[0], 990) && Near(u.max[1], -1990) && Near(u.min[2], 40), "a level's box joined to the base's");
        const Box g = Inflate(u, 0.25f);
        Check(Near(g.min[0], 989.75f) && Near(g.max[2], 53.25f), "a margin around it");
    }

    // The client's camera: (p - cam) * view equals the world into view space of a look-at from cam.
    {
        const float cam[3] = { -8000.5f, 2300.25f, 40.0f };
        // A view that looks along +x (world z up): rows of the look-at's rotation, no translation (the client's view
        // is the camera's rotation; its position is in the world matrix).
        const float view[16] = { 0, 0, 1, 0, -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1 };
        float worldToView[16];
        WorldToView(view, cam, worldToView);
        const float p[3] = { -7990.5f, 2301.25f, 42.0f }; // 10 ahead, 1 to the left, 2 up
        float v[3];
        for (int c = 0; c < 3; ++c) v[c] = p[0] * worldToView[c] + p[1] * worldToView[4 + c] + p[2] * worldToView[8 + c] + worldToView[12 + c];
        Check(Near(v[2], 10.0f, 2e-3f) && Near(v[0], -1.0f, 2e-3f) && Near(v[1], 2.0f, 2e-3f),
              "a point 10 yards ahead, 1 to the left and 2 up lands there in view space");
        float camAt[3];
        for (int c = 0; c < 3; ++c) camAt[c] = cam[0] * worldToView[c] + cam[1] * worldToView[4 + c] + cam[2] * worldToView[8 + c] + worldToView[12 + c];
        Check(Near(camAt[0], 0, 2e-3f) && Near(camAt[1], 0, 2e-3f) && Near(camAt[2], 0, 2e-3f), "the camera's position is the view's origin");
    }

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
