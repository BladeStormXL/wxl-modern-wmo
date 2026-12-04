// SPDX-License-Identifier: GPL-3.0-or-later
// Map object groups left undrawn when the scene (wxl.scene.occlusion of wxl-modern-scene) says they are surely hidden
// behind what was drawn of the terrain and the map objects in the frames before: the map object pass framed (its camera
// given to the scene before; the boxes of what may move or is seen through named to it during the pass, since the scene
// takes the depth of the terrain and the map objects itself when the pass returns), each group's draw asked, the counters
// and their log line.

#pragma once

#include "client/Types.hpp"
#include "lod/Draw.hpp"

#include <cstdint>

struct ModernWmoOcclusionSettings;

namespace wxl_modern_wmo::occlusion
{
    /// The settings (read again every frame: the occlusion follows a change at once).
    void Configure(const ModernWmoOcclusionSettings* settings);
    bool Wanted();

    /// CWorldScene::RenderMapObjDefGroups, the map object pass of the world: before and after the client's.
    void BeginPass();
    void EndPass(double passMicroseconds);

    /// Whether the client's draw of group `index` of `root` under `invMat` (the def's m_invMat, as CMapObj::RenderGroup
    /// is given it) at `pick` may be left out. Counts every group it is asked about.
    bool Hidden(client::CMapObj* root, uint32_t index, const client::C44Matrix* invMat, const lod::Pick& pick);

    /// A segment of an antiportal group given to the client's own occluders (CWorldView::AddOccluder), counted.
    void NoteClientOccluder();

    /// The counters of the whole session (when the last root goes).
    void Summary();
}
