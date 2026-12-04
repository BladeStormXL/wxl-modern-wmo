// SPDX-License-Identifier: GPL-3.0-or-later
// Split groups, device-free, on the family table of Floodgate's 11du_floodgate_dam_01 (MOGP flags2 and split indices
// as its group files hold them): a child's parent read from its header, a parent's children, a child's parent and
// siblings, and a viewer standing in a child starting from its parent too.

#include "bind/SplitGroups.hpp"

#include <algorithm>
#include <cstdio>
#include <vector>

using namespace wxl_modern_wmo::bind::split;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }

    bool Same(std::vector<uint32_t> a, std::vector<uint32_t> b)
    {
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        return a == b;
    }
}

int main()
{
    // (flags2, parentOrFirstChildSplitGroupIndex | nextSplitChildGroupIndex << 16) of the dam's 16 groups.
    struct Header
    {
        uint32_t flags2;
        int16_t  first, next;
    };
    const Header dam[16] = { { 0x40, 3, -1 }, { 0x80, 0, -1 }, { 0x80, 0, 1 }, { 0x80, 0, 2 }, { 0x40, 5, -1 }, { 0x80, 4, -1 },
                             { 0x40, 9, -1 }, { 0x80, 6, -1 }, { 0x80, 6, 7 }, { 0x80, 6, 8 }, { 0x40, 13, -1 }, { 0x80, 10, -1 },
                             { 0x80, 10, 11 }, { 0x80, 10, 12 }, { 0x0, -1, -1 }, { 0x0, -1, -1 } };
    uint16_t parent[16];
    for (uint32_t g = 0; g < 16; ++g)
    {
        const uint32_t indices = static_cast<uint16_t>(dam[g].first) | (static_cast<uint32_t>(static_cast<uint16_t>(dam[g].next)) << 16);
        parent[g] = ParentPlus1(dam[g].flags2, indices, 16);
    }
    Check(parent[1] == 1 && parent[2] == 1 && parent[3] == 1 && parent[5] == 5 && parent[9] == 7 && parent[13] == 11,
          "each child's parent read from its header (0x40 low half)");
    Check(!parent[0] && !parent[4] && !parent[6] && !parent[10] && !parent[14] && !parent[15], "parents and plain groups are no child");
    Check(ParentPlus1(0x80, 16, 16) == 0 && ParentPlus1(0x80, 0xFFFF, 16) == 0, "a parent index out of the root is refused");
    Check(ParentPlus1(0xC0, 0, 16) == 0, "a group flagged both parent and child is taken as no child");

    std::vector<uint32_t> family;
    Family(parent, 16, 6, family);
    Check(Same(family, { 7, 8, 9 }), "Hallway01 (6), reached through its portals, brings its children 7, 8, 9");
    Family(parent, 16, 8, family);
    Check(Same(family, { 6, 7, 9 }), "PoolRoom (8), a child, brings its parent 6 and its siblings 7, 9");
    Family(parent, 16, 14, family);
    Check(family.empty(), "a group of no family brings nothing");
    Family(parent, 16, 99, family);
    Check(family.empty(), "an index past the root brings nothing");

    std::vector<uint32_t> starts;
    const uint32_t viewer[2] = { 2, 14 };
    ViewerStarts(parent, 16, viewer, 2, starts);
    Check(Same(starts, { 2, 14, 0 }), "a viewer in Boss04 (2, a child of 0, no portal) starts from 0 too");
    const uint32_t both[2] = { 0, 3 };
    ViewerStarts(parent, 16, both, 2, starts);
    Check(starts.size() == 2, "a parent already among the viewer's groups is not added twice");
    ViewerStarts(nullptr, 16, viewer, 2, starts);
    Check(starts.size() == 2, "a root without split groups keeps the client's list");

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
