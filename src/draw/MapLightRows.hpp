// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group's map lights from the wxl.maplight service (wxl::MapLight, the SDK's contract) as our vertex programs
// read them: the lights reaching the group's box placed in the world, asked with the camera at 0 (a row's position is then
// the light's world position), kept for the placement while the service's Generation and ColourStamp stay and the box and
// the group's own transform do, and moved into the group's model space. Device-free: the group's transform, box and the
// camera are given.
//
// A C44Matrix as the client applies it to a point (row vector: p' = x * row0 + y * row1 + z * row2 + row3; 16 floats, a row
// each four). The group's world transform is the placement's own matrix times the camera's translation, so its 3 x 3 is the
// placement's and does not follow the camera.

#pragma once

#include "wxl/MapLight.hpp"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace wxl_modern_wmo::draw::maplight
{
    /// The most lights a group is given: the vertex programs' MAX_MAP_LIGHTS.
    inline constexpr uint32_t kMaxLights = 44;

    static_assert(sizeof(WXL_MapLightRows) == 16 * sizeof(float), "a light is four rows of four floats");

    /// The point `p` through `m`.
    void Point(const float* m, const float* p, float* out);
    /// The direction `d` through `m`'s 3 x 3.
    void Direction(const float* m, const float* d, float* out);
    /// The inverse of an affine `m` (its last column 0 0 0 1); false when its 3 x 3 cannot be inverted.
    bool InvertAffine(const float* m, float* inverse);
    /// The box (least corner `low`, greatest `high`) through `m`, plus `offset`: the box of its eight corners (box[0..2]
    /// least, box[3..5] greatest).
    void PlaceBox(const float* m, const float* low, const float* high, const float* offset, float* box);

    /// One light moved into the model's space through `inverse` (the world transform undone): its position and its
    /// direction (a point's stays zero); the rest is kept.
    void ToModel(const float* inverse, WXL_MapLightRows& light);

    /// Whether the table carries Generation and ColourStamp (its structSize covers them): rows are kept only then, a table
    /// older than the header gives no way to tell that kept rows are still the colours a new call would write.
    bool CanKeep(const WXL_MapLightApi* table);

    struct Options
    {
        bool keep = true;        ///< the rows kept for the placement while they are valid
        bool modelRows = true;   ///< and kept in the group's space too (needs keep)
    };

    /// A group's lights for one draw.
    struct Placed
    {
        const WXL_MapLightRows* rows = nullptr;   ///< in the group's space; valid until the next call
        uint32_t count = 0;                       ///< the rows
        uint32_t reached = 0;                     ///< the lights reaching the group's box (more than count: the weakest left out)
        bool singular = false;                    ///< the world transform cannot be inverted: no lights
    };

    /// What the keeper did since the last TakeCounts.
    struct Counts
    {
        uint64_t asked = 0;         ///< the service asked
        uint64_t askedNew = 0;      ///< of those: a placement not kept yet
        uint64_t askedLights = 0;   ///< of those: Generation or ColourStamp changed
        uint64_t kept = 0;          ///< draws given the rows kept
        uint64_t modelMade = 0;     ///< rows placed in the group's space for a kept placement
        uint64_t modelKept = 0;     ///< draws given the rows already in the group's space
        uint64_t singular = 0;
        uint64_t forgotten = 0;     ///< placements forgotten with their group
    };

    /// The rows kept by group and placement. A group is drawn at each placement of its root (a building placed several
    /// times), each with its own box, so a placement is named by its placed box and its transform's 3 x 3.
    class Keeper
    {
    public:
        /// The lights of the group whose local box is `low`..`high` (model space) drawn through `world` (16 floats) with
        /// the camera at `camera`. `group` names what is kept: only its address is used.
        Placed Place(const wxl::MapLight& service, const void* group, const float* world, const float* low, const float* high,
                     const float* camera, Options options);

        /// A group the client frees: the rows kept for its placements forgotten.
        void Forget(const void* group);

        /// Everything forgotten.
        void Clear();

        /// The placements kept, all groups.
        size_t Kept() const { return _kept; }

        /// The counts since the last call, then reset.
        Counts TakeCounts();

        /// The most placements kept for one group; past it the oldest is replaced (a placement that moves makes a new box at
        /// each frame).
        static constexpr size_t kMaxPlacements = 64;
        /// Past this many placements, all kept rows are forgotten (a safeguard: a freed group takes its own with it).
        static constexpr size_t kMaxKept = 32768;
        /// The placed box comes back from the world transform with the camera's translation in it, so it moves by rounding as
        /// the camera moves (some 1/5000 of a yard); a box within this of the kept one is the same box.
        static constexpr float kSameBox = 0.01f;
        /// A transform's 3 x 3 within this of the kept one is the same.
        static constexpr float kSameRotation = 0.0001f;

    private:
        struct Entry
        {
            float box[6] = {};
            float rotation[9] = {};
            uint32_t generation = 0;
            uint32_t stamp = 0;
            uint32_t reached = 0;
            bool filled = false;
            bool modelMade = false;
            std::vector<WXL_MapLightRows> rows;    ///< as the service gave them: positions in the world
            std::vector<WXL_MapLightRows> model;   ///< the same in the group's space
        };
        struct Placements
        {
            std::vector<Entry> entries;
            size_t next = 0;   ///< the entry replaced next once full
        };

        static bool Same(const Entry& entry, const float* box, const float* world);
        /// The entry of the placement, a new one (or the oldest replaced) when none matches.
        Entry& Find(Placements& placements, const float* box, const float* world, bool& found);
        /// `count` lights with positions in the world moved into the group's space (`world` undone, the camera's
        /// translation taken off first); `to` may be `from`. False when `world` cannot be inverted.
        static bool Move(const float* world, const float* camera, const WXL_MapLightRows* from, uint32_t count,
                         WXL_MapLightRows* to);

        std::unordered_map<const void*, Placements> _groups;
        size_t _kept = 0;
        Counts _counts;
        std::vector<WXL_MapLightRows> _scratch = std::vector<WXL_MapLightRows>(kMaxLights);
    };
}
