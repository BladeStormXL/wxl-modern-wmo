// SPDX-License-Identifier: GPL-3.0-or-later
// A group's batches drawn by the native UnifiedRender: the state of the group's draw that its batches share, and the
// draw of one batch (its states, then the device's draws, bound to our programs where the material's shader has them).

#pragma once

#include "client/Types.hpp"
#include "bind/RootSide.hpp"
#include "draw/GreenWatch.hpp"
#include "draw/Retail.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native::unified
{
    class GroupDraw
    {
    public:
        GroupDraw(client::CMapObj* root, client::CMapObjGroup* group, const bind::RootSide* side, bool sample, bool fresh,
                  const uint8_t* decals, int32_t fogMode, client::CGxTex* defaultTex);

        /// The batch's material, textures and states set, then its draws made (a transition batch's two or three).
        void DrawBatch(uint32_t i, client::SMOBatch& batch);

        /// The group's draw ends: the client's vertex format back where our second stream is on it.
        void End();

        bool slopeSet = false;        ///< the slope-scaled depth bias is set (a decal batch was drawn last)
        uint32_t draws = 0;           ///< the device's draws made for the group
        bool drawingLater = false;    ///< the blended batches drawn after the others are being drawn

    private:
        /// Our programs over the client's choice (CMapObj::SelectWorldShaders made it) for the draws of the batch that follow,
        /// where its material's shader is a newer one; `shader` is the client's own id the batch draws by.
        void Select(client::SMOBatch& batch, uint32_t shader);

        /// The device's draw of a batch (its slot 42): counted and timed on a measured frame. Not made for a batch a
        /// cross-fade leaves to the other level.
        void Issue(client::CGxBatch& gxBatch, uint32_t i);

        client::CMapObj* _root;
        client::CMapObjGroup* _group;
        const bind::RootSide* _side;
        bool _sample;                 ///< a measured frame (DrawStats)
        bool _fresh;                  ///< a group drawn for the first time (PassTrace)
        const uint8_t* _decals;       ///< the batches lying on another's surface, null when none are looked for
        int32_t _fogMode;
        client::CGxTex* _defaultTex;
        ::wxl_modern_wmo::draw::Bound _bound;   ///< our programs bound for the draw about to be issued
        bool _streamsOn = false;      ///< our second vertex stream is on the device's vertex format
        ::wxl_modern_wmo::draw::green::Batch _greenBatch;   ///< the batch in progress, for the green placeholder's watch
    };
}
