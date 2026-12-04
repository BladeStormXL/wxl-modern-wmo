// SPDX-License-Identifier: GPL-3.0-or-later
// The exterior reopened from open-sided interiors: an indoor group the viewer stands in that is exterior-lit, carries
// the exterior-portal flag or has transition batches shows the outside world as the client's outdoor path does.

#pragma once

#include "client/Types.hpp"

namespace wxl_modern_wmo::bind
{
    /// Whether a group opens the exterior to a viewer inside it.
    bool GroupReopensExterior(const client::CMapObjGroup& group);

    /// After the client's portal traversal of the viewer's groups: the portal view the client left closed is opened
    /// (the full screen, a view depth of 0) when one of those groups reopens the exterior. True when it did.
    bool AfterViewerTraversal(const client::CMapObjDef* def, const void* groups);

    /// Before the client culls its sort table: the near band of a reopened exterior starts where the client's own
    /// outdoor path starts it (-10000), so the first 33 yards are not left out.
    void BeforeCullSortTable();
}
