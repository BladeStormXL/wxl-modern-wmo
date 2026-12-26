// SPDX-License-Identifier: GPL-3.0-or-later
// Which buildings, groups and places there are, the number of each, and what the renderer was told of them (wxl.gxbuilding).
// The groups are told nearest first as far as the frame has room (Room), a building just before its first group, a place once
// its building is; what is gone at once; all of it again for a new session. A building with a part the renderer does not draw
// is not told at all, nor its groups and places, as long as the part is there. No client code: an object is its address.

#pragma once

#include "building/Message.hpp"
#include "building/Numbers.hpp"

#include "wxl/GxBuilding.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace wxl_modern_wmo::building
{
    class Teller
    {
    public:
        enum class State : uint8_t
        {
            Unknown,   ///< no such object here
            Waiting,   ///< to be told
            Told,
            Refused,   ///< not to be told, or of a building that is not
        };

        /// What a message is made with: the object's address, and what it is called. `later`: it cannot be made in this frame.
        struct Maker
        {
            Refusal (*building)(const void* root, uint32_t number, BuildingMessage& out, bool& later);
            Refusal (*group)(const void* group, const void* root, uint32_t number, uint32_t building, GroupMessage& out, bool& later);
            /// A material's light of now; false: it has none at any hour.
            bool (*glow)(const void* root, uint32_t material, uint8_t (&out)[4]);
        };

        /// What one Send did.
        struct Sent
        {
            uint32_t buildings = 0, groups = 0, places = 0, gone = 0, bytes = 0, unnamed = 0;
            bool putOff = false;   ///< a building or a group waits for the next frame's room
        };

        /// A root is read; `why`: it is never told. One already known was read again.
        void RootRead(const void* root, Refusal why);
        void RootGone(const void* root);
        /// A group of a known root is made, its middle in the file's space; `why`: the client draws its whole building. One of
        /// an unknown root is not followed. An address known already is another group.
        void GroupMade(const void* group, const void* root, const float (&middle)[3], Refusal why);
        void GroupGone(const void* group);
        /// A place is in view this frame, there (its matrix, m[16]) and with this doodad set: told the first time, again when one
        /// of them changed.
        void PlaceSeen(const void* place, const void* root, const float* matrix, uint32_t doodadSet);
        void PlaceGone(const void* place);

        /// The map is left: its places are gone, the renderer is to forget everything. The buildings still in memory stay known.
        void MapLeft();
        /// Makes the renderer forget what it was told, everything then waiting here. True once it has nothing of it left; else to
        /// be called again in the next frame.
        bool Forget(const wxl::GxBuilding& renderer);

        /// Tells the renderer what it does not know yet, seen from `eye`. Inside a frame, on the render thread.
        Sent Send(const wxl::GxBuilding& renderer, const float (&eye)[3], const Maker& maker);

        State GroupOf(const void* group, uint32_t& number) const;
        State PlaceOf(const void* place, uint32_t& number) const;

        /// Whether the renderer has drawn this told place since it has it (Start): it stays the renderer's while it moves or
        /// changes its doodad set, and no more once it is withdrawn or told to a new session.
        bool Started(uint32_t place) const { return m_places[place].started; }
        void Start(uint32_t place) { m_places[place].started = true; }

        /// The night lights of the told buildings that are not those told: at most as many as a frame takes, the others next
        /// time. GlowsTaken: the renderer has them.
        const std::vector<WXL_GxBuildingGlow>& ChangedGlows(const Maker& maker);
        void GlowsTaken();

        /// What there is now.
        struct Tally
        {
            uint32_t buildings = 0, groups = 0, places = 0;               ///< known
            uint32_t toldBuildings = 0, toldGroups = 0, toldPlaces = 0;
            uint32_t startedPlaces = 0;                                   ///< of the told: drawn by the renderer when in view
            uint32_t waiting = 0;                                         ///< groups to be told
            uint32_t refused[static_cast<size_t>(Refusal::Count)] = {};   ///< buildings not told, and places (Shape), by reason
            const void* first[static_cast<size_t>(Refusal::Count)] = {};  ///< one of these buildings each (its root)
        };
        Tally Count() const;

    private:
        /// The counts and the state all three kinds have. `known`: the renderer has the number.
        struct Record
        {
            const void* key = nullptr;
            State state = State::Waiting;
            Refusal why = Refusal::None;
            bool known = false;
        };
        struct Glow
        {
            uint32_t material;
            uint8_t colour[4];
        };
        struct Building : Record
        {
            uint32_t refused = 0;       ///< its groups that are
            std::vector<Glow> glows;    ///< as told
        };
        struct Group : Record
        {
            uint32_t building = 0;
            float middle[3] = {};
        };
        struct Place : Record
        {
            uint32_t building = 0, doodadSet = 0;
            float matrix[16] = {};
            bool started = false;
        };

        /// Whether a building is told, in this frame or a later one.
        static bool Kept(const Building& building) { return building.why == Refusal::None && !building.refused; }
        void RefuseGroup(uint32_t number, Refusal why);
        void ReleaseGroup(Group& group);
        void Withdraw(uint32_t building);
        void Drop(Record& record, uint32_t number, std::vector<uint32_t>& gone);
        void AllWaiting();
        bool Known() const;
        bool SendGone(const wxl::GxBuilding& renderer, Sent& sent);
        bool SendGroup(const wxl::GxBuilding& renderer, uint32_t number, const Maker& maker, Sent& sent);
        void SendPlaces(const wxl::GxBuilding& renderer, Sent& sent);
        void Order(const float (&eye)[3]);
        void Refused(const char* what, uint32_t number, const wxl::GxBuilding& renderer, bool& told);

        Numbers<Building, WXL_GX_BUILDING_MAX_BUILDINGS> m_buildings;
        Numbers<Group, WXL_GX_BUILDING_MAX_GROUPS> m_groups;
        Numbers<Place, WXL_GX_BUILDING_MAX_PLACES> m_places;
        std::vector<uint32_t> m_goneBuildings, m_goneGroups, m_gonePlaces;   // to be told so before anything else
        std::vector<std::pair<float, uint32_t>> m_order;                     // Send's
        std::vector<WXL_GxBuildingGlow> m_glows;
        const void* m_putOff = nullptr;                                      // the group the next frame starts with
        uint32_t m_session = 0;
        bool m_clear = false;
        bool m_groupsWait = false, m_placesWait = false;                     // something may have to be told
        bool m_toldBuilding = false, m_toldGroup = false, m_toldPlace = false;
    };
}
