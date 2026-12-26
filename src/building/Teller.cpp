// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings, groups and places followed, their numbers, and what is sent of them each frame.

#include "building/Teller.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>

namespace wxl_modern_wmo::building
{
    namespace
    {
        constexpr uint32_t kNone = 0xFFFFFFFF;
    }

    /// A record leaves its number: the renderer forgets it first.
    void Teller::Drop(Record& record, uint32_t number, std::vector<uint32_t>& gone)
    {
        if (record.known && !m_clear)
            gone.push_back(number);
        record.known = false;
    }

    /// A building is not told any more, nor its groups and its places: they wait for the day it is.
    void Teller::Withdraw(uint32_t building)
    {
        Building& b = m_buildings[building];
        Drop(b, building, m_goneBuildings);
        if (b.state == State::Told)
            b.state = State::Waiting;
        // The renderer drops them with their building.
        const auto wait = [&](uint32_t, auto& record) {
            if (record.building != building)
                return;
            record.known = false;
            if (record.state == State::Told)
                record.state = State::Waiting;
        };
        m_groups.Each(wait);
        m_places.Each(wait);
    }

    void Teller::RefuseGroup(uint32_t number, Refusal why)
    {
        Group& group = m_groups[number];
        group.state = State::Refused, group.why = why;
        Building& building = m_buildings[group.building];
        if (!building.refused++ && building.known)
            Withdraw(group.building);
    }

    /// The group refused is one no more: its building may be told again.
    void Teller::ReleaseGroup(Group& group)
    {
        if (group.state != State::Refused)
            return;
        --m_buildings[group.building].refused;
        m_groupsWait = m_placesWait = true;
    }

    void Teller::RootRead(const void* root, Refusal why)
    {
        RootGone(root);
        const uint32_t number = m_buildings.Take(root);
        Building& building = m_buildings[number];
        building.why = !m_buildings.Fits(number) ? Refusal::Number : why;
        building.state = building.why == Refusal::None ? State::Waiting : State::Refused;
    }

    void Teller::RootGone(const void* root)
    {
        const uint32_t number = m_buildings.Find(root);
        if (number == kNone)
            return;
        // The client frees its groups and its places first; one left would name a building that is not.
        std::vector<const void*> groups, places;
        m_groups.Each([&](uint32_t, const Group& g) { if (g.building == number) groups.push_back(g.key); });
        m_places.Each([&](uint32_t, const Place& p) { if (p.building == number) places.push_back(p.key); });
        for (const void* group : groups)
            GroupGone(group);
        for (const void* place : places)
            PlaceGone(place);
        Drop(m_buildings[number], number, m_goneBuildings);
        m_buildings.Free(number);
    }

    void Teller::GroupMade(const void* group, const void* root, const float (&middle)[3], Refusal why)
    {
        GroupGone(group);
        const uint32_t building = m_buildings.Find(root);
        if (building == kNone)
            return;
        const uint32_t number = m_groups.Take(group);
        Group& g = m_groups[number];
        g.building = building;
        std::memcpy(g.middle, middle, sizeof g.middle);
        if (!m_groups.Fits(number))
            why = Refusal::Number;
        if (why != Refusal::None)
            RefuseGroup(number, why);
        m_groupsWait = true;
    }

    void Teller::GroupGone(const void* group)
    {
        const uint32_t number = m_groups.Find(group);
        if (number == kNone)
            return;
        ReleaseGroup(m_groups[number]);
        Drop(m_groups[number], number, m_goneGroups);
        m_groups.Free(number);
    }

    void Teller::PlaceSeen(const void* place, const void* root, const float* matrix, uint32_t doodadSet)
    {
        const uint32_t building = m_buildings.Find(root);
        if (building == kNone)
            return;
        uint32_t number = m_places.Find(place);
        if (number != kNone && m_places[number].building != building)
        {
            PlaceGone(place);
            number = kNone;
        }
        const bool fresh = number == kNone;
        if (fresh)
            number = m_places.Take(place);
        Place& p = m_places[number];
        if (!fresh && p.doodadSet == doodadSet && std::memcmp(p.matrix, matrix, sizeof p.matrix) == 0)
            return;
        p.building = building, p.doodadSet = doodadSet;
        std::memcpy(p.matrix, matrix, sizeof p.matrix);
        p.why = !m_places.Fits(number) ? Refusal::Number : Upright(p.matrix) ? Refusal::None : Refusal::Shape;
        p.state = p.why == Refusal::None ? State::Waiting : State::Refused;
        if (p.why != Refusal::None)
            Drop(p, number, m_gonePlaces);   // the one it was before
        m_placesWait = true;
    }

    void Teller::PlaceGone(const void* place)
    {
        const uint32_t number = m_places.Find(place);
        if (number == kNone)
            return;
        Drop(m_places[number], number, m_gonePlaces);
        m_places.Free(number);
    }

    bool Teller::Known() const
    {
        bool known = m_clear || !m_goneBuildings.empty() || !m_goneGroups.empty() || !m_gonePlaces.empty();
        // Nothing is known of a group or a place without its building.
        m_buildings.Each([&](uint32_t, const Building& b) { known |= b.known; });
        return known;
    }

    void Teller::AllWaiting()
    {
        m_goneBuildings.clear(), m_goneGroups.clear(), m_gonePlaces.clear();
        const auto wait = [](auto& record) {
            record.known = false;
            if (record.state == State::Told)
                record.state = State::Waiting;
        };
        // What the files refuse stays so: only the renderer's own refusals are asked again.
        m_groups.Each([&](uint32_t, Group& g) {
            wait(g);
            if (g.state == State::Refused && g.why == Refusal::Renderer)
                ReleaseGroup(g), g.state = State::Waiting, g.why = Refusal::None;
        });
        const auto again = [&](uint32_t, auto& record) {
            wait(record);
            if (record.state == State::Refused && record.why == Refusal::Renderer)
                record.state = State::Waiting, record.why = Refusal::None;
        };
        m_buildings.Each(again);
        m_places.Each(again);
        m_groupsWait = m_placesWait = true;
    }

    void Teller::MapLeft()
    {
        m_clear = Known();
        std::vector<const void*> places;
        m_places.Each([&](uint32_t, const Place& p) { places.push_back(p.key); });
        for (const void* place : places)
            PlaceGone(place);
        AllWaiting();
        m_putOff = nullptr;
    }

    bool Teller::Forget(const wxl::GxBuilding& renderer)
    {
        // A new session has forgotten by itself.
        if (renderer.Session() != m_session || !Known())
            return true;
        m_clear = true;
        AllWaiting();
        Sent sent;
        return SendGone(renderer, sent);
    }

    bool Teller::SendGone(const wxl::GxBuilding& renderer, Sent& sent)
    {
        if (m_clear)
        {
            if (renderer.Clear() != WXL_GX_BUILDING_OK)
                return false;
            m_clear = false;
        }
        const auto send = [&](std::vector<uint32_t>& gone, uint32_t (wxl::GxBuilding::*say)(uint32_t) const) {
            while (!gone.empty())
            {
                const uint32_t result = (renderer.*say)(gone.back());
                // A number the renderer finds wrong is not in its store: nothing to say again.
                if (result != WXL_GX_BUILDING_OK && result != WXL_GX_BUILDING_INVALID)
                    return false;
                gone.pop_back();
                ++sent.gone;
            }
            return true;
        };
        return send(m_gonePlaces, &wxl::GxBuilding::PlaceGone) && send(m_goneGroups, &wxl::GxBuilding::GroupGone) &&
               send(m_goneBuildings, &wxl::GxBuilding::BuildingGone);
    }

    void Teller::Refused(const char* what, uint32_t number, const wxl::GxBuilding& renderer, bool& told)
    {
        if (!told)
            wxl::Log::Warn("buildings: the renderer refused {} {}: {}; the client draws it (further ones are counted)", what, number,
                           renderer.LastError());
        told = true;
    }

    /// The groups to be told into m_order: the one put off first, then the nearest to the eye in any of their building's places, then
    /// those of a building without a place yet.
    void Teller::Order(const float (&eye)[3])
    {
        m_order.clear();
        std::vector<std::vector<const Place*>> places;
        m_places.Each([&](uint32_t, const Place& p) {
            if (p.building >= places.size())
                places.resize(p.building + 1u);
            places[p.building].push_back(&p);
        });
        m_groups.Each([&](uint32_t number, const Group& g) {
            if (g.state != State::Waiting || !Kept(m_buildings[g.building]))
                return;
            float nearest = std::numeric_limits<float>::max();
            if (g.building < places.size())
                for (const Place* p : places[g.building])
                {
                    float away = 0.0f;
                    for (int axis = 0; axis < 3; ++axis)
                    {
                        const float* m = p->matrix + axis;
                        const float d = g.middle[0] * m[0] + g.middle[1] * m[4] + g.middle[2] * m[8] + m[12] - eye[axis];
                        away += d * d;
                    }
                    nearest = std::min(nearest, away);
                }
            m_order.emplace_back(g.key == m_putOff ? -1.0f : nearest, number);
        });
        std::make_heap(m_order.begin(), m_order.end(), std::greater<>());
    }

    /// A group told, its building before it. False: no more in this frame.
    bool Teller::SendGroup(const wxl::GxBuilding& renderer, uint32_t number, const Maker& maker, Sent& sent)
    {
        Group& group = m_groups[number];
        Building& building = m_buildings[group.building];
        if (!Kept(building))
            return true;   // a group before this one was refused, and the building with it
        bool later = false;
        if (building.state == State::Waiting)
        {
            BuildingMessage message;
            const Refusal refusal = maker.building(building.key, group.building, message, later);
            if (later)
                return true;
            uint32_t result = WXL_GX_BUILDING_INVALID;
            if (refusal == Refusal::None)
                result = renderer.BuildingMade(message.building);
            if (result == WXL_GX_BUILDING_INVALID)
            {
                if (refusal == Refusal::None)
                    Refused("building", group.building, renderer, m_toldBuilding);
                building.state = State::Refused;
                building.why = refusal == Refusal::None ? Refusal::Renderer : refusal;
                return true;
            }
            if (result != WXL_GX_BUILDING_OK)
                return false;
            building.state = State::Told, building.known = true;
            building.glows.clear();
            for (uint32_t i = 0; i < message.materials.size(); ++i)
                if (Glow glow{i, {}}; maker.glow(building.key, i, glow.colour))
                {
                    std::memcpy(glow.colour, message.materials[i].glow, sizeof glow.colour);
                    building.glows.push_back(glow);
                }
            ++sent.buildings;
            sent.bytes += static_cast<uint32_t>(message.materials.size() * 16u + message.names.size() + message.ambients.size() * 8u);
            sent.unnamed += message.unnamed;
            m_placesWait = true;
        }

        GroupMessage message;
        const Refusal refusal = maker.group(group.key, building.key, number, group.building, message, later);
        if (later)
            return true;
        if (refusal != Refusal::None)
        {
            RefuseGroup(number, refusal);
            return true;
        }
        const uint32_t result = renderer.GroupMade(message.group);
        if (result == WXL_GX_BUILDING_INVALID)
        {
            Refused("group", number, renderer, m_toldGroup);
            RefuseGroup(number, Refusal::Renderer);
            return true;
        }
        if (result != WXL_GX_BUILDING_OK)
            return false;
        group.state = State::Told, group.known = true;
        ++sent.groups;
        sent.bytes += message.bytes;
        return true;
    }

    void Teller::SendPlaces(const wxl::GxBuilding& renderer, Sent& sent)
    {
        bool stopped = false;
        m_places.Each([&](uint32_t number, Place& p) {
            if (stopped || p.state != State::Waiting || m_buildings[p.building].state != State::Told)
                return;
            const uint32_t result = renderer.PlaceMade(wxl::GxBuilding::Place(number, p.building, p.matrix, p.doodadSet));
            if (result == WXL_GX_BUILDING_INVALID)
            {
                Refused("place", number, renderer, m_toldPlace);
                p.state = State::Refused, p.why = Refusal::Renderer;
                Drop(p, number, m_gonePlaces);   // the one it was before
                return;
            }
            stopped = result != WXL_GX_BUILDING_OK;
            if (stopped)
                return;
            // One the renderer has already keeps what it was: it moved.
            p.started = p.started && p.known;
            p.state = State::Told, p.known = true;
            ++sent.places;
        });
        m_placesWait = stopped;
    }

    Teller::Sent Teller::Send(const wxl::GxBuilding& renderer, const float (&eye)[3], const Maker& maker)
    {
        Sent sent;
        if (const uint32_t session = renderer.Session(); session != m_session)
        {
            m_session = session;
            m_clear = false;
            AllWaiting();
        }
        // First what is gone: its numbers may be those of the new ones.
        if (!SendGone(renderer, sent))
            return sent;

        if (m_groupsWait)
        {
            Order(eye);
            m_groupsWait = false;
            m_putOff = nullptr;
            for (; !m_order.empty(); m_order.pop_back())
            {
                std::pop_heap(m_order.begin(), m_order.end(), std::greater<>());
                const uint32_t number = m_order.back().second;
                // No room, or no frame to say it in: the next one starts with this group.
                if (!renderer.Room() || !SendGroup(renderer, number, maker, sent))
                {
                    m_putOff = m_groups[number].key;
                    m_groupsWait = sent.putOff = true;
                    break;
                }
                // One that could not be made yet is asked again.
                const Group& group = m_groups[number];
                m_groupsWait |= group.state == State::Waiting && Kept(m_buildings[group.building]);
            }
        }
        // A building withdrawn since (a group of it refused) goes in this frame too: its places are not to be told.
        SendGone(renderer, sent);
        if (m_placesWait)
            SendPlaces(renderer, sent);
        return sent;
    }

    Teller::State Teller::GroupOf(const void* group, uint32_t& number) const
    {
        number = m_groups.Find(group);
        if (number == kNone)
            return State::Unknown;
        const Group& g = m_groups[number];
        return Kept(m_buildings[g.building]) ? g.state : State::Refused;
    }

    Teller::State Teller::PlaceOf(const void* place, uint32_t& number) const
    {
        number = m_places.Find(place);
        if (number == kNone)
            return State::Unknown;
        const Place& p = m_places[number];
        return Kept(m_buildings[p.building]) ? p.state : State::Refused;
    }

    const std::vector<WXL_GxBuildingGlow>& Teller::ChangedGlows(const Maker& maker)
    {
        m_glows.clear();
        m_buildings.Each([&](uint32_t number, const Building& b) {
            if (b.state != State::Told)
                return;
            for (const Glow& glow : b.glows)
            {
                WXL_GxBuildingGlow now{number, glow.material, {}};
                if (m_glows.size() < WXL_GX_BUILDING_MAX_GLOWS && maker.glow(b.key, glow.material, now.colour) &&
                    std::memcmp(now.colour, glow.colour, sizeof now.colour) != 0)
                    m_glows.push_back(now);
            }
        });
        return m_glows;
    }

    void Teller::GlowsTaken()
    {
        for (const WXL_GxBuildingGlow& taken : m_glows)
            for (Glow& glow : m_buildings[taken.building].glows)
                if (glow.material == taken.material)
                    std::memcpy(glow.colour, taken.colour, sizeof glow.colour);
        m_glows.clear();
    }

    Teller::Tally Teller::Count() const
    {
        Tally t;
        t.buildings = m_buildings.Count(), t.groups = m_groups.Count(), t.places = m_places.Count();
        // Why the building of a refused group is not told: the first such group's reason.
        std::vector<std::pair<uint32_t, Refusal>> byGroup;
        std::vector<bool> hasGroup;
        m_groups.Each([&](uint32_t, const Group& g) {
            if (g.building >= hasGroup.size())
                hasGroup.resize(g.building + 1u);
            hasGroup[g.building] = true;
            t.toldGroups += g.state == State::Told;
            t.waiting += g.state == State::Waiting && Kept(m_buildings[g.building]);
            if (g.state == State::Refused)
                byGroup.emplace_back(g.building, g.why);
        });
        std::stable_sort(byGroup.begin(), byGroup.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        const auto refuse = [&](Refusal why, const void* root) {
            const auto i = static_cast<size_t>(why);
            if (!t.refused[i]++)
                t.first[i] = root;
        };
        m_buildings.Each([&](uint32_t number, const Building& b) {
            t.toldBuildings += b.state == State::Told;
            if (b.why != Refusal::None)
                refuse(b.why, b.key);
            else if (b.refused)
                refuse(std::lower_bound(byGroup.begin(), byGroup.end(), number, [](const auto& a, uint32_t n) { return a.first < n; })->second, b.key);
            else if (number >= hasGroup.size() || !hasGroup[number])
                refuse(Refusal::NoGroup, b.key);   // a building is told just before its first group
        });
        m_places.Each([&](uint32_t, const Place& p) {
            t.toldPlaces += p.state == State::Told;
            t.startedPlaces += p.state == State::Told && p.started;
            if (p.state == State::Refused)
                refuse(p.why, m_buildings[p.building].key);
        });
        return t;
    }
}
