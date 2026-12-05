// SPDX-License-Identifier: GPL-3.0-or-later
// Which map object groups may be left undrawn, with no client: the rule over a group's state (in a cross-fade, moving,
// an interior one, checked seen not long ago), the groups found seen by the scene's check and drawn again for a while,
// the box a group is tested by, and the camera the client draws the map objects with. The client side (occlusion/
// Groups.cpp, Hidden.cpp, Undrawn.cpp) feeds them.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <unordered_map>

namespace wxl_modern_wmo::occlusion
{
    /// Why a group is drawn, or that it is not.
    enum class Verdict : uint8_t
    {
        Hidden,    ///< surely hidden: not drawn
        Off,       ///< the occlusion is off, or this group's draw is not the frame's map object pass
        Unknown,   ///< no occlusion this frame (no snapshot yet, a camera that jumped, no scene)
        Fading,    ///< a cross-fade between two levels is under way: both are drawn as the fade wants
        Moving,    ///< a placement of a game object (it may move): never hidden, and none of its pixels occlude
        Interior,  ///< an interior group while interiors are left to the client's portals (OcclusionInteriors off)
        Missed,    ///< the scene's check found it seen while called hidden not long ago: drawn for a while
        Seen,      ///< the test says it may be seen
        Count
    };

    struct Inputs
    {
        bool enabled = false;          ///< the setting, and the pass is the map object pass of the world
        bool ready = false;            ///< the scene built an occlusion for this frame
        bool fading = false;
        bool moving = false;
        bool interior = false;
        bool interiors = true;         ///< OcclusionInteriors
        bool missed = false;
        bool hidden = false;           ///< what the scene's box test answered (asked only when everything else allows)
    };

    /// The verdict, in the order above: a group is hidden only when nothing keeps it.
    Verdict Decide(const Inputs& in);
    /// Whether the box test is to be asked at all (everything but its answer allows hiding).
    bool Testable(const Inputs& in);

    /// Groups the check found seen, kept drawn for `frames` frames from the last miss.
    class Missed
    {
    public:
        static constexpr uint32_t kFrames = 120;
        void Note(uint32_t key, uint32_t frame) { m_until[key] = frame + kFrames; }
        bool Has(uint32_t key, uint32_t frame) const
        {
            const auto it = m_until.find(key);
            return it != m_until.end() && static_cast<int32_t>(it->second - frame) > 0;
        }
        /// Forgets the misses that ran out (now and then: the map stays small).
        void Expire(uint32_t frame);
        void Clear() { m_until.clear(); }
        size_t Size() const { return m_until.size(); }

    private:
        std::unordered_map<uint32_t, uint32_t> m_until;
    };

    struct Box
    {
        float min[3] = { 0, 0, 0 }, max[3] = { 0, 0, 0 };
    };

    /// The world box of a group's local box under a placement's matrix (row vectors: p' = p * m): the box of its eight
    /// corners.
    Box WorldBox(const client::CAaBox& local, const client::C44Matrix& m);
    Box FromAaBox(const client::CAaBox& box);
    Box Union(const Box& a, const Box& b);
    Box Inflate(const Box& b, float yards);

    /// The world into view space as the client draws the map objects: the world matrix of a group takes the camera's
    /// position off (CWorldScene::RenderMapObjDefGroups: C44Matrix::Translate(-camPos) after the placement's
    /// matrix), then the view (the device's GxXform_View). Row vectors, row-major.
    void WorldToView(const float view[16], const float camera[3], float out[16]);
}
