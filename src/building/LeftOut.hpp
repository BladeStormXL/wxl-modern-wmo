// SPDX-License-Identifier: GPL-3.0-or-later
// The placed groups left out of the client's map object pass, because the buildings' renderer draws them: filled before the
// client's CWorldScene::RenderMapObjDefGroups, asked by the draw of each group, emptied after. Render thread only. No client
// code: a placed group is what the client gives its draw, the address of its placement's matrix and its index.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::building
{
    /// A set of pairs of numbers, in a table at most half full.
    class Pairs
    {
    public:
        /// False: the pair was in the set already.
        bool Add(uint32_t a, uint32_t b)
        {
            if (2 * (static_cast<size_t>(m_count) + 1) > m_table.size())
                Grow();
            uint64_t& place = m_table[Place(Key(a, b))];
            const bool fresh = !place;
            m_count += fresh;
            place = Key(a, b);
            return fresh;
        }

        bool Has(uint32_t a, uint32_t b) const { return m_count && m_table[Place(Key(a, b))]; }

        void Clear()
        {
            if (m_count)
                m_table.assign(m_table.size(), 0);
            m_count = 0;
        }

    private:
        static uint64_t Key(uint32_t a, uint32_t b) { return (uint64_t{a} << 32 | b) + 1; }   // 0: a free place

        /// Where `key` lies in the table, or the free place where it would.
        size_t Place(uint64_t key) const
        {
            const size_t mask = m_table.size() - 1;
            size_t at = static_cast<size_t>(key * 0x9E3779B97F4A7C15u >> 40) & mask;
            while (m_table[at] && m_table[at] != key)
                at = (at + 1) & mask;
            return at;
        }

        void Grow()
        {
            std::vector<uint64_t> old(m_table.empty() ? 512 : 2 * m_table.size(), 0);
            old.swap(m_table);
            for (const uint64_t key : old)
                if (key)
                    m_table[Place(key)] = key;
        }

        std::vector<uint64_t> m_table;   // a power of two
        uint32_t m_count = 0;
    };

    class LeftOut
    {
    public:
        /// The placed groups put in, one the client lists twice counted twice; and how many draws came to one of them since.
        uint32_t Asked() const { return m_asked; }
        uint32_t Met() const { return m_met; }

        void Add(const void* matrix, uint32_t index)
        {
            m_pairs.Add(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(matrix)), index);
            ++m_asked;
        }

        bool Has(const void* matrix, uint32_t index) const
        {
            return m_asked && m_pairs.Has(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(matrix)), index);
        }

        /// Whether the draw of this group is the renderer's; it is then counted as met.
        bool Take(const void* matrix, uint32_t index)
        {
            if (!Has(matrix, index))
                return false;
            ++m_met;
            return true;
        }

        void Clear() { m_pairs.Clear(), m_asked = m_met = 0; }

    private:
        Pairs m_pairs;
        uint32_t m_asked = 0, m_met = 0;
    };

    inline LeftOut g_leftOut;
}
