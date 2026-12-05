// SPDX-License-Identifier: GPL-3.0-or-later
// One batch of a map object group drawn by the unified colour pass, the batch already tested and marked drawn: its
// textures (the default texture standing in for a missing one), the client's shader id, the states every pass shares,
// then one pass (an ordinary batch) or two or three (a transition batch), each ending with the device's draw. Ours:
// the wide batch material, the decals' depth bias, our programs and second stream, the green placeholder's guard,
// draws skipped in a level cross-fade, the draws counted, statistics and trace.

#pragma once

#include "bind/RootSide.hpp"
#include "client/Types.hpp"
#include "draw/Retail.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native::unified
{
    /// The draw of one group's batches, made once the group's buffers and states are set (draw::NewGroup is called as it
    /// is made).
    class GroupDraw
    {
    public:
        /// `side`: the root's side or null; `sample`: a measured frame (draw/DrawStats.hpp); `fresh`: a group traced as
        /// drawn for the first time (draw/PassTrace.hpp); `decals`: one flag per batch or null; `fogMode`: the group's
        /// fog mode (1 interior, 2 exterior); `defaultTexture`: what stands in for a texture not loaded, or null.
        GroupDraw(client::CMapObj* root, client::CMapObjGroup* group, const bind::RootSide* side, bool sample, bool fresh,
                  const uint8_t* decals, int32_t fogMode, client::CGxTex* defaultTexture);

        /// Draws batch `index` of the group.
        void Batch(uint32_t index);

        /// The batches set aside for after the others are being drawn (their statistics' place).
        void BeginDeferred() { m_deferred = true; }

        /// The group's batches are drawn: the client's vertex format back if our second stream is still bound.
        void Finish();

        /// The decals' slope-scaled bias is set on the device (to be put back to 0 at the group's end).
        bool SlopeSet() const { return m_slope; }
        /// The device draws made.
        uint32_t Draws() const { return m_draws; }
        /// The batches set aside are being drawn.
        bool Deferred() const { return m_deferred; }

    private:
        struct Item;

        void CommonStates(const Item& item);
        void Decal(uint32_t index);
        void Shadow(bool interior);
        void Select(const Item& item);
        void Draw(const Item& item);

        client::CMapObj* m_root;
        client::CMapObjGroup* m_group;
        const bind::RootSide* m_side;
        const uint8_t* m_decals;
        client::CGxTex* m_defaultTexture;
        int32_t m_fogMode;
        bool m_sample;
        bool m_fresh;
        bool m_deferred = false;
        bool m_slope = false;
        bool m_streams = false;
        uint32_t m_draws = 0;
        draw::Bound m_bound{};
    };
}
