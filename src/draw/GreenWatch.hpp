// SPDX-License-Identifier: GPL-3.0-or-later
// The client's green placeholder (createcrappygreentexture.blp, which wxl::offsets::CMapObj::CreateMaterial loads
// for a material whose texture_1 is 0) kept off the device for a newer material: at each draw of the colour pass a
// stage holding it is emptied (GreenGuard) and the draw is logged once for each root and material (file, group, base or
// level, the cross-fade's role, the material's own shader and the client's). A newer material reads its first texture
// as an environment map at most (shader 23, the only one the corpus leaves at 0): an empty stage adds nothing.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw::green
{
    /// CreateMaterial loaded the placeholder for a material: its texture kept, to know it on the device. The first one
    /// noted is held by a reference of our own (HandleDuplicate), so that it outlives the roots that loaded it.
    void Note(client::CTexture* placeholder);

    /// What the draw in progress is, for the log.
    struct Batch
    {
        const client::CMapObj* root = nullptr;
        const client::CMapObjGroup* group = nullptr;
        uint32_t material = 0, fileShader = 0, clientShader = 0, texture1 = 0;
        bool transition = false;
        const client::SMOMaterial* client = nullptr;   ///< the client's material (its two textures)
        bool sample = false;                   ///< a measured frame (DrawStats): the level groups' draws told once each
    };

    /// Just before the device's draw: the stages holding the placeholder emptied (a newer material, GreenGuard on) and
    /// the draw logged; the stages emptied. With Debug, on a measured frame, a level group's draw is told once for each
    /// root, group and material (`map object level draw:`): its textures as the device holds them.
    uint32_t BeforeDraw(const Batch& batch);

    /// A frame passed: the minute's count logged.
    void Frame();
}
