// SPDX-License-Identifier: GPL-3.0-or-later

#include "occlusion/Decide.hpp"

#include <algorithm>

namespace wxl_modern_wmo::occlusion
{
    bool Testable(const Inputs& in)
    {
        return in.enabled && in.ready && !in.fading && !in.moving && !(in.interior && !in.interiors) && !in.missed;
    }

    Verdict Decide(const Inputs& in)
    {
        if (!in.enabled) return Verdict::Off;
        if (!in.ready) return Verdict::Unknown;
        if (in.fading) return Verdict::Fading;
        if (in.moving) return Verdict::Moving;
        if (in.interior && !in.interiors) return Verdict::Interior;
        if (in.missed) return Verdict::Missed;
        return in.hidden ? Verdict::Hidden : Verdict::Seen;
    }

    void Missed::Expire(uint32_t frame)
    {
        for (auto it = m_until.begin(); it != m_until.end();)
            it = static_cast<int32_t>(it->second - frame) > 0 ? std::next(it) : m_until.erase(it);
    }

    Box WorldBox(const client::CAaBox& local, const client::C44Matrix& m)
    {
        Box out;
        for (int k = 0; k < 3; ++k) out.min[k] = 3.4e38f, out.max[k] = -3.4e38f;
        for (int c = 0; c < 8; ++c)
        {
            const float x = (c & 1) ? local.t.x : local.b.x;
            const float y = (c & 2) ? local.t.y : local.b.y;
            const float z = (c & 4) ? local.t.z : local.b.z;
            const float w[3] = { x * m.a0 + y * m.b0 + z * m.c0 + m.d0, x * m.a1 + y * m.b1 + z * m.c1 + m.d1,
                                 x * m.a2 + y * m.b2 + z * m.c2 + m.d2 };
            for (int k = 0; k < 3; ++k) out.min[k] = std::min(out.min[k], w[k]), out.max[k] = std::max(out.max[k], w[k]);
        }
        return out;
    }

    Box FromAaBox(const client::CAaBox& box)
    {
        Box out;
        out.min[0] = box.b.x, out.min[1] = box.b.y, out.min[2] = box.b.z;
        out.max[0] = box.t.x, out.max[1] = box.t.y, out.max[2] = box.t.z;
        return out;
    }

    Box Union(const Box& a, const Box& b)
    {
        Box out;
        for (int k = 0; k < 3; ++k) out.min[k] = std::min(a.min[k], b.min[k]), out.max[k] = std::max(a.max[k], b.max[k]);
        return out;
    }

    Box Inflate(const Box& b, float yards)
    {
        Box out = b;
        for (int k = 0; k < 3; ++k) out.min[k] -= yards, out.max[k] += yards;
        return out;
    }

    void WorldToView(const float view[16], const float camera[3], float out[16])
    {
        // p_view = (p - cam) * V: the rows of V, and a translation row of V's minus cam * V.
        for (int i = 0; i < 12; ++i) out[i] = view[i];
        for (int c = 0; c < 4; ++c)
            out[12 + c] = view[12 + c] - (camera[0] * view[c] + camera[1] * view[4 + c] + camera[2] * view[8 + c]);
    }
}
