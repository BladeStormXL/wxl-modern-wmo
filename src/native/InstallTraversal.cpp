// SPDX-License-Identifier: GPL-3.0-or-later
// The viewer's traversal of a placement's groups observed: the exterior reopened from open-sided interiors after it, a
// split child the viewer stands in started from its parent too, and the rest of a split group's family given to the
// sort table with the group the client reaches (low_level).

#include "native/InstallParts.hpp"

#include "bind/OutdoorGate.hpp"
#include "bind/RootSide.hpp"
#include "bind/SplitGroups.hpp"
#include "draw/BatchCull.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <algorithm>
#include <vector>

namespace wxl_modern_wmo::install
{
    // The exterior reopened from open-sided interiors: after the client's traversal of the viewer's groups, and
    // before its sort table cull (observed, then passed on).
    wxl::Hook<decltype(&RenderWithCallback)> g_renderWithCallback;
    wxl::Hook<decltype(&CullSortTable)> g_cullSortTable;

    bool g_outdoorGate = false, g_splitGroups = false;   // set when their hooks are made

    namespace
    {
        std::vector<uint32_t> g_starts, g_family;

        uint32_t GroupsOf(const client::CMapObj* root) { return std::min<uint32_t>(512u, static_cast<uint32_t>(std::max(0, root->m_groupInfoCount))); }
    }

    void __fastcall RenderWithCallback(client::CMapObjDef* def, void* edx, void* groups)
    {
        // A viewer standing in a split child (no portal) starts the traversal from its parent too.
        auto* list = static_cast<client::TSBaseArray_unsignedint*>(groups);
        const bind::RootSide* side = g_splitGroups && def && def->m_owner ? bind::SideOf(def->m_owner) : nullptr;
        if (side && side->split && list && list->m_data) {
            bind::split::ViewerStarts(side->splitParentPlus1, GroupsOf(def->m_owner), list->m_data, list->m_count, g_starts);
            if (g_starts.size() != list->m_count) {
                client::TSBaseArray_unsignedint starts{static_cast<uint32_t>(g_starts.size()), static_cast<uint32_t>(g_starts.size()), g_starts.data()};
                g_renderWithCallback(def, edx, &starts);
                if (g_outdoorGate)
                    bind::AfterViewerTraversal(def, groups);
                return;
            }
        }
        g_renderWithCallback(def, edx, groups);
        if (g_outdoorGate)
            bind::AfterViewerTraversal(def, groups);
    }

    // CMapObjDef::GroupRenderCallback (wxl::offsets::CWorldScene::AddMapObjDefGroupToSortTable, cdecl: the group's index, the def), which the client's portal
    // traversal calls for each group it reaches (the def group linked to the render list with the current portal
    // frustum): called again for the rest of a split group's family (observed, then passed on).
    wxl::Hook<decltype(&GroupCallback)> g_groupCallback;

    namespace
    {
        inline const auto CMapObj_GetGroup = reinterpret_cast<client::CMapObjGroup*(__fastcall*)(client::CMapObj*, void*, int32_t, int32_t)>(wxl::offsets::CMapObj::GetGroup);
    }

    void __cdecl GroupCallback(uint32_t index, client::CMapObjDef* def)
    {
        g_groupCallback(index, def);
        if (!g_splitGroups || !def || !def->m_owner)
            return;
        const bind::RootSide* side = bind::SideOf(def->m_owner);
        if (!side || !side->split)
            return;
        client::CMapObj* root = def->m_owner;
        bind::split::Family(side->splitParentPlus1, GroupsOf(root), index, g_family);
        auto& groups = def->m_defGroups;
        const bool dynamic = groups.m_count == 0xFFFFFFFFu;
        const uint32_t defCount = dynamic ? groups.m_dynamic.m_count : groups.m_count;
        for (const uint32_t g : g_family) {
            // What the client checks before it calls back for a group: its def group there, the group made.
            if (g >= defCount || side->Refused(g))
                continue;
            const client::CMapObjDefGroup* defGroup = dynamic ? groups.m_dynamic.m_data[g] : groups.m_inline[g];
            if (!defGroup || defGroup->m_groupNum != g || !CMapObj_GetGroup(root, nullptr, static_cast<int32_t>(g), 0))
                continue;
            // Seen only through the view the one reached is seen through: the client's current frustum (the portal's,
            // or the whole view for the viewer's own groups), in the world as the def group's box.
            const bool outside =
                                 reinterpret_cast<wxl::offsets::CWorldScene::FrustumCullFn>(wxl::offsets::CWorldScene::FrustumCull)(
                                     const_cast<client::CAaBox*>(&defGroup->m_bbox));
            draw::NoteSplitMember(outside);
            if (outside)
                continue;
            g_groupCallback(g, def);
        }
    }

    void __cdecl CullSortTable(void* rect)
    {
        bind::BeforeCullSortTable();
        g_cullSortTable(rect);
    }
}
