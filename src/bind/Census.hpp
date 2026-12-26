// SPDX-License-Identifier: GPL-3.0-or-later
// What the map objects of a map are made of, counted as their files are read and their placements come: the buildings
// (roots) and groups in memory at once, their vertices and indices, the batches by the shader and the blend their
// file gives, and the buildings the later client's own map object programs could not draw whole, by reason. Shaders
// and blends are taken from the root's file as it is loaded: the client writes over them once a material is made.
// `map objects of map` in the log when the map is left, and once a minute on it.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wxl_modern_wmo::bind::census
{
    /// Why a building would stay on the client's drawing, all of it: its groups are drawn one way or the other together.
    enum class Reason : uint8_t
    {
        kShader,      ///< a batch of shader 10 or 14 (windows on water), 22 (parallax) or past 24: no program draws it
        kBlend,       ///< a batch blended in a way the programs do not have (they know opaque, cut out, by alpha, added)
        kBlended,     ///< a batch blended by alpha or added: drawn after the solid ones, elsewhere
        kScale,       ///< a placement whose scale is not the same on its three axes
        kStockRoot,   ///< a root of the client's own layout, without a FileDataID: its colours are read otherwise
        kCount
    };
    inline constexpr uint32_t kReasons = static_cast<uint32_t>(Reason::kCount);

    /// The reasons of a material (bit 1 << Reason), from its file's shader and blend; 0: the programs draw it. And a reason in words.
    uint8_t ReasonsOf(uint32_t shader, uint32_t blend);
    const char* NameOf(Reason reason);

    /// A root's file read (its materials as the file has them; `newer`: laid out by a newer client), and the root freed.
    void RootRead(const client::CMapObj* root, bool newer);
    void RootFreed(const client::CMapObj* root);

    /// A group made from its file (`level`: a far level's), and freed.
    void GroupMade(const client::CMapObjGroup* group, const client::CMapObj* root, bool level);
    void GroupFreed(const client::CMapObjGroup* group);

    /// A placement prepared from its root.
    void Placed(const client::CMapObjDef* def, const client::CMapObj* root);

    /// The world's map object pass: its placed groups counted one by one. PassEnd writes the lines once a minute, and
    /// says when it did.
    void PassBegin();
    void GroupInView();
    bool PassEnd(uint32_t map, uint64_t nowMs);

    /// The map is left: its lines, then the counts start again (what is still in memory stays known).
    void MapLeft(uint32_t map);

    /// The lines as the log takes them; none when no building was loaded and no group seen.
    std::vector<std::string> Lines(uint32_t map, bool left);
}
