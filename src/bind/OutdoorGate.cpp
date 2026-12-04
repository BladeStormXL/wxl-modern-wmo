// SPDX-License-Identifier: GPL-3.0-or-later
// The rule over the client's fields: group flags 0x40 (exterior-lit), 0x2000 (indoor), 0x20000000 (exterior portal),
// its transition batch count; the portal view's rect at +0 and its view depth at +0x10.

#include "bind/OutdoorGate.hpp"

#include "wxl/offsets/CWorldScene.hpp"

#include <cstring>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        namespace off = wxl::offsets;

        constexpr int32_t kExteriorLit = 0x40, kIndoor = 0x2000;
        constexpr uint32_t kExteriorPortal = 0x20000000;
        bool g_reopened = false;
    }

    bool GroupReopensExterior(const client::CMapObjGroup& group)
    {
        if (group.m_flags & kExteriorLit)
            return true;
        if (!(group.m_flags & kIndoor))
            return false;
        if (static_cast<uint32_t>(group.m_flags) & kExteriorPortal)
            return true;
        return group.m_transparencyBatchesCount != 0;
    }

    bool AfterViewerTraversal(const client::CMapObjDef* def, const void* groups)
    {
        if (groups != reinterpret_cast<const void*>(off::CWorldScene::s_viewerMapObjGroups) || !def || !def->m_owner)
            return false;
        auto* view = reinterpret_cast<float*>(off::CWorldScene::frustumPortalView);
        if (view[4] >= 0.0f)
            return false;   // the client's traversal saw the exterior already
        const client::CMapObj& root = *def->m_owner;
        const auto& list = *static_cast<const client::TSBaseArray_unsignedint*>(groups);
        for (uint32_t i = 0; i < list.m_count; ++i)
        {
            const uint32_t index = list.m_data[i];
            if (index >= 512 || index >= static_cast<uint32_t>(root.m_groupInfoCount))
                continue;
            const client::CMapObjGroup* group = root.m_mapObjGroupArray[index];
            if (!group || !(group->m_unkLoadedFlag & 1) || !GroupReopensExterior(*group))
                continue;
            // What the client's outdoor branch writes: the whole screen, an open view.
            const float full[5] = {0.0f, 0.0f, 1.0f, 1.0f, 0.0f};
            std::memcpy(view, full, sizeof full);
            g_reopened = true;
            return true;
        }
        return false;
    }

    void BeforeCullSortTable()
    {
        if (!g_reopened)
            return;
        g_reopened = false;
        *reinterpret_cast<float*>(off::CWorldScene::s_occlusionNearDepth) = -10000.0f;
    }
}
