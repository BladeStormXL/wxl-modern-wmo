// SPDX-License-Identifier: GPL-3.0-or-later
// A building and a group as wxl.gxbuilding takes them, made from what their files hold: the client writes over much of it in
// memory, so each value is taken where the file's is still there (the root's side, the group's file, the copy of its colours).

#pragma once

#include "client/Types.hpp"

#include "wxl/GxBuilding.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wxl_modern_wmo::building
{
    /// Why a building, a group or a place is not told: the client draws it.
    enum class Refusal : uint8_t
    {
        None,
        Shader,      ///< a material whose shader no program draws (bind::census::Reason::kShader)
        Blend,       ///< a material blended in a way the programs do not have
        Blended,     ///< a material blended by alpha or added
        Stock,       ///< a root of the client's own layout
        Large,       ///< more materials or ambient colours than a building is told with
        Number,      ///< past the last number
        List,        ///< a group's list missing or shorter than its vertices
        Material,    ///< a batch of a material the building does not have
        Batch,       ///< a batch out of the group's indices, or not of whole triangles
        Strips,      ///< a group whose batches the client turned to its strips in the file's memory
        Bytes,       ///< a group of more bytes than a renderer takes
        Colours,     ///< a group read before the renderer was there: its colours are the client's by now
        NoGroup,     ///< no group of it is made: none read yet, or none its load keeps
        Shape,       ///< a place whose axes are not at right angles with one scale
        Renderer,    ///< the renderer refused it
        Count,
    };
    const char* NameOf(Refusal refusal);

    /// A building's message; its names and lists are in it.
    struct BuildingMessage
    {
        WXL_GxBuilding building;
        std::vector<WXL_GxBuildingMaterial> materials;
        std::vector<WXL_GxBuildingAmbient> ambients;
        std::string names;
        uint32_t unnamed = 0;   ///< pictures whose path nothing gives
    };

    /// A group's: its lists stay in the group's file and in the copy of its colours.
    struct GroupMessage
    {
        WXL_GxBuildingGroup group;
        std::vector<WXL_GxBuildingBatch> batches;
        uint32_t bytes = 0;     ///< as the renderer counts them
    };

    /// Whether a root of a newer client can be told: from its materials as its file gives them, so before the client makes
    /// them (CMapObj::Load).
    Refusal CheckRoot(const client::CMapObj* root);

    /// A newer root's message. False: the client has not made its materials yet, their file's values are not kept.
    bool MakeBuilding(const client::CMapObj* root, uint32_t number, BuildingMessage& out);

    /// The light a material gives itself now: the client's colour of the hour (CMapObj::UpdateMaterials, Wow.exe 0x007A8520),
    /// not the full one of the file. False: this material gives none at any hour.
    bool GlowOf(const client::SMOMaterial& material, uint8_t (&out)[4]);

    /// How many batches a group's file has: the load sets the client's count of an unreachable group (MOGP 0x80) to none, so that
    /// the client draws nothing of it, where newer clients draw it as any other.
    uint32_t FileBatches(const client::CMapObjGroup* group);

    /// The ambient colour of a group's own file (MDAL, four bytes), or null.
    const uint8_t* OwnAmbient(const client::CMapObjGroup* group);

    /// A group's message, with the batches of its file; `flat` has a flag for each (draw/DecalCache.hpp), null for none.
    Refusal MakeGroup(const client::CMapObjGroup* group, const client::CMapObj* root, uint32_t number, uint32_t building,
                      const uint8_t* flat, GroupMessage& out);

    /// Whether a place's matrix is one the renderer takes: right angles, right handed, one scale.
    bool Upright(const float (&m)[16]);
}
