// SPDX-License-Identifier: GPL-3.0-or-later
// Which of a frame's placed groups the renderer draws (wxl.gxbuilding), and why the client draws the others. A place goes to the
// renderer whole, in the first frame all its groups in view are ready, and stays with it as long as the renderer keeps it: so no
// building shows two looks side by side while it loads. A group of it that comes in view later and is not ready is the client's
// for those frames. No client code: an object is its address.

#pragma once

#include "building/LeftOut.hpp"
#include "building/Teller.hpp"

#include "wxl/GxBuilding.hpp"

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::building
{
    /// A placed group in view.
    struct InView
    {
        const void* place;      ///< its placement
        const void* matrix;     ///< what the client gives its draw beside the index
        uint32_t index;         ///< in the root
        const void* group;      ///< what is drawn of it, all its pixels or most of them; null: nothing, most of a fade being empty
        const void* other;      ///< the other level of a fade, or null
        uint32_t marks;         ///< WXL_GX_BUILDING_MARK_*
    };

    /// Why the client draws a placed group.
    enum class Kept : uint8_t
    {
        Untold,        ///< it or its place waits to be told
        NotReady,      ///< told, its bit not set
        Whole,         ///< ready, in a building that waits for another of its groups
        Refused,       ///< of a building that is not to be told
        Texture,       ///< in a pass drawn into a texture
        NotReplaced,   ///< the client's draw of a group is not observed: none can be left out
        Frame,         ///< in a frame the renderer did not take
        Count,
    };

    class Choice
    {
    public:
        /// Shares `seen` out, g_leftOut filled with the renderer's. `none`: the client draws them all, for that reason;
        /// Kept::Count: as they are ready.
        void Make(const std::vector<InView>& seen, const Teller& teller, const wxl::GxBuilding::Bits& bits, Kept none);

        /// The renderer took the frame: the places that began in it are its own from now on. Or it did not: the client draws all.
        void Taken(Teller& teller);
        void NotTaken();

        /// The told ones as a frame lists them, each once, those the renderer draws first.
        const std::vector<WXL_GxBuildingVisible>& List() const { return m_list; }
        uint32_t DrawCount() const { return m_drawCount; }

        uint32_t Drawn() const { return m_drawn; }         ///< placed groups the renderer draws
        uint32_t Ready() const { return m_ready; }         ///< entries of the list whose bit is set
        uint32_t Twice() const { return m_twice; }         ///< placed groups whose pair was in the list already
        uint32_t KeptFor(Kept why) const { return m_kept[static_cast<size_t>(why)]; }

    private:
        struct Numbers
        {
            uint32_t place, group;
            Kept why;                   ///< Kept::Count: ready
        };
        bool Marked(const std::vector<uint32_t>& at, uint32_t place) const { return place < at.size() && at[place] == m_frame; }
        void Mark(std::vector<uint32_t>& at, uint32_t place);
        void Keep(Kept why) { ++m_kept[static_cast<size_t>(why)]; }

        std::vector<WXL_GxBuildingVisible> m_list, m_others;
        std::vector<Numbers> m_numbers;
        std::vector<uint32_t> m_waits, m_goes;   // the frame in which a place had a group not ready, had one drawn; by its number
        std::vector<uint32_t> m_begins;
        Pairs m_listed;
        uint32_t m_frame = 0;
        uint32_t m_drawCount = 0, m_drawn = 0, m_ready = 0, m_twice = 0;
        uint32_t m_kept[static_cast<size_t>(Kept::Count)] = {};
    };
}
