// SPDX-License-Identifier: GPL-3.0-or-later
// The placed groups of a frame shared between the renderer and the client.

#include "building/Choice.hpp"

#include <algorithm>
#include <iterator>

namespace wxl_modern_wmo::building
{
    void Choice::Mark(std::vector<uint32_t>& at, uint32_t place)
    {
        if (place >= at.size())
            at.resize(place + 1u, 0u);
        at[place] = m_frame;
    }

    void Choice::Make(const std::vector<InView>& seen, const Teller& teller, const wxl::GxBuilding::Bits& bits, Kept none)
    {
        g_leftOut.Clear(), m_listed.Clear();
        m_list.clear(), m_others.clear(), m_numbers.clear(), m_begins.clear();
        m_drawCount = m_drawn = m_ready = m_twice = 0;
        std::fill(std::begin(m_kept), std::end(m_kept), 0u);
        if (!++m_frame)   // gone round: no mark of an old frame is one of this
            m_waits.clear(), m_goes.clear(), m_frame = 1;

        // What each of them is, and the places that wait for one.
        for (const InView& one : seen)
        {
            Numbers& n = m_numbers.emplace_back();
            const Teller::State place = teller.PlaceOf(one.place, n.place);
            const Teller::State group = one.group ? teller.GroupOf(one.group, n.group) : Teller::State::Told;
            if (place == Teller::State::Told && group == Teller::State::Told)
                n.why = !one.group || wxl::GxBuilding::IsReady(bits, n.group) ? Kept::Count : Kept::NotReady;
            else if (group == Teller::State::Waiting || (group == Teller::State::Told && place == Teller::State::Waiting))
                n.why = Kept::Untold;
            else
                n.why = Kept::Refused;
            if (place == Teller::State::Told && n.why != Kept::Count)
                Mark(m_waits, n.place);
        }

        for (size_t i = 0; i < seen.size(); ++i)
        {
            const InView& one = seen[i];
            const Numbers& n = m_numbers[i];
            if (!one.group)
                continue;
            const bool told = n.why == Kept::Count || n.why == Kept::NotReady;
            const bool ready = n.why == Kept::Count, started = ready && teller.Started(n.place);
            bool draws = ready && none == Kept::Count && (started || !Marked(m_waits, n.place));
            if (told && m_listed.Has(n.place, n.group))
                ++m_twice;   // a frame that lists a pair twice is refused whole
            else if (told && m_list.size() + m_others.size() < WXL_GX_BUILDING_MAX_VISIBLE)
            {
                m_listed.Add(n.place, n.group);
                (draws ? m_list : m_others).push_back({n.place, n.group, one.marks});
                m_ready += ready;
            }
            else
                draws = false;   // no renderer is told of more: the client's
            if (!draws)
            {
                Keep(!ready ? n.why : none != Kept::Count ? none : Kept::Whole);
                continue;
            }
            if (!started && !Marked(m_goes, n.place))
                m_begins.push_back(n.place);
            Mark(m_goes, n.place);
            g_leftOut.Add(one.matrix, one.index);
            ++m_drawn;
        }
        m_drawCount = static_cast<uint32_t>(m_list.size());
        m_list.insert(m_list.end(), m_others.begin(), m_others.end());

        // Most of a fade is empty: nothing is drawn of it beside the renderer's groups, nor its other level.
        if (none == Kept::Count)
            for (size_t i = 0; i < seen.size(); ++i)
                if (!seen[i].group && m_numbers[i].why == Kept::Count && (teller.Started(m_numbers[i].place) || Marked(m_goes, m_numbers[i].place)))
                    g_leftOut.Add(seen[i].matrix, seen[i].index);
    }

    void Choice::Taken(Teller& teller)
    {
        for (const uint32_t place : m_begins)
            teller.Start(place);
    }

    void Choice::NotTaken()
    {
        g_leftOut.Clear();
        m_kept[static_cast<size_t>(Kept::Frame)] += m_drawn;
        m_drawn = 0;
    }
}
