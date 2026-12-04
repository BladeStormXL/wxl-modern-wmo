// SPDX-License-Identifier: GPL-3.0-or-later
// The counts, and a cap on the lines a kind of message logs.

#include "bind/Counts.hpp"

namespace wxl_modern_wmo::bind
{
    namespace
    {
        Counts g_counts;
    }

    Counts& GetCounts() { return g_counts; }

    bool LogFew(uint32_t& told, uint32_t limit) { return told++ < limit; }
}
