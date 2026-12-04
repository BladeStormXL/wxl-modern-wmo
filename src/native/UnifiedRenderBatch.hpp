// SPDX-License-Identifier: GPL-3.0-or-later
// A group's batches drawn by the native UnifiedRender: the state of the group's draw that its batches share, and the
// draw of one batch (its states, then the device's draws).

#pragma once

#include "gen/Types.gen.hpp"
#include "bind/RootSide.hpp"
#include "draw/GreenWatch.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native::unified
{
    class GroupDraw
    {
    public:
        GroupDraw(gen::CMapObj* root, gen::CMapObjGroup* group, const bind::RootSide* side, bool sample, bool fresh,
                  const uint8_t* decals, int32_t fogMode, gen::CGxTex* defaultTex);

        /// The batch's material, textures and states set, then its draws made (a transition batch's two or three).
        void DrawBatch(uint32_t i, gen::SMOBatch& batch);

        bool slopeSet = false;        ///< the slope-scaled depth bias is set (a decal batch was drawn last)
        uint32_t draws = 0;           ///< the device's draws made for the group
        bool drawingLater = false;    ///< the blended batches drawn after the others are being drawn

    private:
        /// The device's draw of a batch (its slot 42): counted and timed on a measured frame.
        void Issue(gen::CGxBatch& gxBatch, uint32_t i);

        gen::CMapObj* _root;
        gen::CMapObjGroup* _group;
        const bind::RootSide* _side;
        bool _sample;                 ///< a measured frame (DrawStats)
        bool _fresh;                  ///< a group drawn for the first time (PassTrace)
        const uint8_t* _decals;       ///< the batches lying on another's surface, null when none are looked for
        int32_t _fogMode;
        gen::CGxTex* _defaultTex;
        ::wxl_modern_wmo::draw::green::Batch _greenBatch;   ///< the batch in progress, for the green placeholder's watch
    };
}
