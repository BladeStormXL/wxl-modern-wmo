// SPDX-License-Identifier: GPL-3.0-or-later
// The lamps of the buildings that stand in the world, told to a renderer that lights with them (wxl.gxlamps): each light of a
// building's files once a placement, in world axes. Worked out again only for a placement that comes, moves, is hidden or shown or
// takes another doodad set, and when a group read brings a light not known yet; told when the list or the renderer's session is
// another one. Until such a renderer is available nothing is read and nothing is kept.

#pragma once

#include "client/Types.hpp"

#include "wxl/GxLamps.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wxl_modern_wmo::building::lamps
{
    /// The renderer's service, or null (a test puts its own in).
    extern const wxl::GxLamps* (*g_service)();

    /// Lamps may be told from now on: called once the client's frees of a root and of a placement are observed.
    void Start();

    /// A placement is prepared from its root (CMap::PrepareMapObjDef, Wow.exe 0x007B5D00), and is about to be freed.
    void PlaceReady(const client::CMapObjDef* def, const client::CMapObj* root);
    void PlaceFreed(const client::CMapObjDef* def);

    /// A group, or a far level of one, is made: its file is in memory. And a root is about to be freed.
    void GroupMade(const client::CMapObjGroup* group, const client::CMapObj* root);
    void RootFreed(const client::CMapObj* root);

    /// The world is about to be drawn (before CGWorldFrame::OnWorldRender, Wow.exe 0x004F8EA0): its placements are prepared
    /// (CGWorldFrame::OnWorldUpdate comes before), its ground is not told yet (CWorldScene::RenderChunks 0x00798DA0 comes in it).
    void Frame();

    /// What the frames counted, for the lines of a minute.
    struct Counters
    {
        uint64_t frames = 0, made = 0, lists = 0, refused = 0, putOff = 0;   ///< made: the list worked out again
        uint32_t most = 0;                                                   ///< lamps in the world at once
        uint64_t ticks = 0, worst = 0;
    };
    const Counters& Now();

    /// The line of a minute, or of a map left: none without a frame.
    std::vector<std::string> Lines(uint32_t map, bool left);
    /// Written, and the counts start again. What stands in the world stays known: the client frees it itself.
    void Log(uint32_t map, bool left);
}
