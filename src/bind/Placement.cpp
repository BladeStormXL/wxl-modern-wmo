// SPDX-License-Identifier: GPL-3.0-or-later
// What does not follow a placement's matrix by itself once the matrix carries a uniform scale.

#include "bind/Placement.hpp"

#include <algorithm>
#include <cmath>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        /// The rotation rows of a matrix are unit vectors within a few float steps when it carries no scale.
        bool Unscaled(float s) { return std::fabs(s - 1.0f) <= 1e-4f; }
    }

    float MatrixScale(const client::C44Matrix& m)
    {
        return std::sqrt(m.a0 * m.a0 + m.a1 * m.a1 + m.a2 * m.a2);
    }

    bool UnevenScale(const client::C44Matrix& m)
    {
        const float lengths[] = {MatrixScale(m), std::sqrt(m.b0 * m.b0 + m.b1 * m.b1 + m.b2 * m.b2),
                                 std::sqrt(m.c0 * m.c0 + m.c1 * m.c1 + m.c2 * m.c2)};
        const auto [least, most] = std::minmax({lengths[0], lengths[1], lengths[2]});
        return most - least > 0.001f * most;
    }

    bool NeedsNormalize(const client::C44Matrix& m) { return std::fabs(MatrixScale(m) - 1.0f) > 0.001f; }

    void ScaleBounds(client::CMapObjDef* def)
    {
        const float s = MatrixScale(def->m_mat);
        if (Unscaled(s))
            return;
        def->m_sphere.r *= s;
        auto& groups = def->m_defGroups;
        const bool dynamic = groups.m_count == 0xFFFFFFFFu;
        const uint32_t count = dynamic ? groups.m_dynamic.m_count : groups.m_count;
        for (uint32_t i = 0; i < count; ++i)
            if (client::CMapObjDefGroup* group = dynamic ? groups.m_dynamic.m_data[i] : groups.m_inline[i])
                group->m_sphere.r *= s;
    }

    void ScaleDoodad(client::CMapDoodadDef* doodad, float ownScale, const client::C44Matrix& parent)
    {
        const float s = MatrixScale(parent);
        if (!doodad || Unscaled(s) || doodad->m_scale != ownScale)
            return;
        doodad->m_scale = ownScale * s;
    }
}
