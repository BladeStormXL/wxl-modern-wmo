// SPDX-License-Identifier: GPL-3.0-or-later
// A newer group's blended batches (blend mode past alpha key: alpha, add, mod...) drawn after the group's other
// batches and without writing depth. The client draws a group's batches in their file's order with depth written,
// an additive batch kept from alpha 1/255 up (CGxDevice::s_alphaRef): one laid in front of the surface it glows on
// but stored before it in the file (a neon sign's halo before its wall) then hides that surface wherever the halo's
// texture is not quite transparent, and what was drawn before shows through instead.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::draw::blend
{
    /// EGxBlend past GxBlend_AlphaKey: the batch mixes with what lies behind it.
    inline bool Mixes(uint32_t blendMode) { return blendMode >= 2; }

    /// The batches of a group set aside for after the others, in their file's order; past kMax one is drawn in place
    /// (as the client draws it).
    class Later
    {
    public:
        static constexpr uint32_t kMax = 64;

        explicit Later(bool on) : m_on(on) {}

        /// Whether batch `index` waits: blending, on, and room left.
        bool Defer(uint32_t index, uint32_t blendMode)
        {
            if (!m_on || !Mixes(blendMode) || m_count == kMax)
                return false;
            m_items[m_count++] = static_cast<uint16_t>(index);
            return true;
        }

        uint32_t Count() const { return m_count; }
        uint32_t At(uint32_t k) const { return m_items[k]; }

    private:
        bool m_on;
        uint32_t m_count = 0;
        uint16_t m_items[kMax] = {};
    };
}
