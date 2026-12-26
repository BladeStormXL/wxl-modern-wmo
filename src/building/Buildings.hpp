// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings told to a renderer that draws them from their files (wxl.gxbuilding): the roots, their groups and their places
// followed, told once each, and at the client's map object pass the light and the groups in view. The renderer is asked to draw
// none of them yet (drawCount 0): the client draws them all. Without the service nothing is followed; switched off
// (BuildingsByRenderer), nothing is told and no colour is kept.

#pragma once

#include "client/Types.hpp"

#include "wxl/GxBuilding.hpp"
#include "wxl/abi/Light.h"

#include <cstdint>
#include <string>
#include <vector>

namespace wxl_modern_wmo::building
{
    /// Where the module takes what is not the map objects' (a test puts its own in).
    struct Sources
    {
        /// The renderer's service, or null.
        const wxl::GxBuilding* (*renderer)();
        /// The retail light at the camera; false: none.
        bool (*light)(WXL_LightState& out);
        /// Whether a pass of the screen fogs the solid world this frame (the client's fog is then off it).
        bool (*screenFog)();
    };
    extern Sources g_sources;

    /// Follows the map objects from now on: called once the client's frees of a root, a group and a placement and its map object
    /// pass are all observed (one not told gone would be read freed).
    void Start();

    /// A root's file is read, its materials as the file has them (`newer`: laid out by a newer client); and it is freed.
    void RootRead(const client::CMapObj* root, bool newer);
    void RootFreed(const client::CMapObj* root);

    /// A group is about to be made: nothing is kept of the one its address held.
    void GroupBegins(const client::CMapObjGroup* group);
    /// Its first list of colours is about to be the client's to write over.
    void ColoursRead(const client::CMapObjGroup* group, const client::CMapObj* root, const uint8_t* list, uint32_t size);
    /// It is made (a far level's as another); and its file is about to be given back.
    void GroupMade(const client::CMapObjGroup* group, const client::CMapObj* root);
    void GroupFreed(const client::CMapObjGroup* group);

    /// The client is about to free a placement.
    void PlaceFreed(const client::CMapObjDef* def);
    /// The client leaves the map.
    void MapLeft(uint32_t map);

    /// Around the client's draw of its placed groups in view (CWorldScene::RenderMapObjDefGroups, Wow.exe 0x007964A0): the
    /// renderer is told what is new, then the frame. The level of each group is chosen here and kept for its draw.
    void PassBegin();
    void PassEnd();

    /// What the frames counted, for the lines of a minute.
    struct Counters
    {
        uint64_t frames = 0, refusedFrames = 0;
        uint64_t listed = 0, ready = 0, untold = 0, clients = 0;   ///< placed groups in view: told, of these ready, to be told, never told
        uint64_t buildings = 0, groups = 0, places = 0, gone = 0, glows = 0, unnamed = 0;
        uint64_t bytes = 0, putOff = 0, ownLight = 0;              ///< putOff: frames that left something for the next one
        uint32_t mostBytes = 0, mostListed = 0;
        uint64_t ticks = 0, worst = 0;
    };
    const Counters& Now();
    /// The lines as the log takes them; none without a frame told.
    std::vector<std::string> Lines(uint32_t map, bool left);
}
