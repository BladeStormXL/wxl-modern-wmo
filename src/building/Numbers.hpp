// SPDX-License-Identifier: GPL-3.0-or-later
// Dense numbers given to the client's objects, by their address: a number freed is given again last, and an object past the
// last number has a record all the same, whose number is none (Fits).

#pragma once

#include <cstdint>
#include <deque>
#include <unordered_map>
#include <vector>

namespace wxl_modern_wmo::building
{
    template <class Record, uint32_t Most>
    class Numbers
    {
    public:
        static constexpr uint32_t kNone = 0xFFFFFFFF;
        static bool Fits(uint32_t number) { return number < Most; }

        /// A new record for `key`, which has none.
        uint32_t Take(const void* key)
        {
            std::deque<uint32_t>& free = !m_free.empty() ? m_free : m_past;
            uint32_t number = static_cast<uint32_t>(m_records.size());
            if (!free.empty() && (&free == &m_free || number >= Most))
            {
                number = free.front();
                free.pop_front();
            }
            else
                m_records.emplace_back();
            m_records[number] = Record{};
            m_records[number].key = key;
            m_byKey[key] = number;
            return number;
        }

        void Free(uint32_t number)
        {
            m_byKey.erase(m_records[number].key);
            m_records[number] = Record{};
            (Fits(number) ? m_free : m_past).push_back(number);
        }

        uint32_t Find(const void* key) const
        {
            const auto at = m_byKey.find(key);
            return at == m_byKey.end() ? kNone : at->second;
        }

        Record& operator[](uint32_t number) { return m_records[number]; }
        const Record& operator[](uint32_t number) const { return m_records[number]; }

        /// Every record in use, by number.
        template <class Fn>
        void Each(Fn&& fn)
        {
            for (uint32_t number = 0; number < m_records.size(); ++number)
                if (m_records[number].key)
                    fn(number, m_records[number]);
        }
        template <class Fn>
        void Each(Fn&& fn) const
        {
            for (uint32_t number = 0; number < m_records.size(); ++number)
                if (m_records[number].key)
                    fn(number, m_records[number]);
        }

        uint32_t Count() const { return static_cast<uint32_t>(m_byKey.size()); }

    private:
        std::vector<Record> m_records;
        std::unordered_map<const void*, uint32_t> m_byKey;
        std::deque<uint32_t> m_free, m_past;   // the longest unused first; those past the last number apart
    };
}
