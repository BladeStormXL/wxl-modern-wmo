// SPDX-License-Identifier: GPL-3.0-or-later
// A batch of a newer shader drawn by our programs: bound over the client's once it chose its own for the batch
// (its permutation, alpha reference, lighting, fog and shadows stay the client's), then the client's state back.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    struct Bound
    {
        bool ours = false;      ///< our programs bound for the draw
        bool streams = false;   ///< our second vertex stream bound beside the client's
        bool fade = false;      ///< the cross-fade row set for the draw
        bool skip = false;      ///< not drawn: a batch a cross-fade cannot dither, at the level holding fewer of the pixels
        uint8_t textures = 0;   ///< the material slots bound
        uint8_t shader = 0;     ///< the material's shader id (our programs)
        uint8_t why = 0;        ///< not ours: why (WhyName)
    };

    /// Why a batch is not drawn by our programs (Bound::why).
    inline const char* WhyName(uint8_t why)
    {
        static const char* const kNames[] = {"ours", "the client's own material in a cross-fade (our program of its form)",
            "no programs", "no root side or material past it", "the client's own material", "a newer shader without a program of ours",
            "no two-layer vertices", "a program not made", "no room for its stream"};
        return why < sizeof kNames / sizeof kNames[0] ? kNames[why] : "?";
    }

    /// After CMapObj::SelectWorldShaders for the batch: our programs of the material's newer shader, its textures
    /// and our stream; nothing for a material of the client's own or when ours cannot be had (its stock family draws).
    /// `stockShader` is the client's own shader id the batch draws by (the material's, 0 made 4 for a translucent
    /// texture without blending). During a level cross-fade drawn by two levels (lod/Fade.hpp) a batch of the client's own
    /// diffuse, opaque, env, env metal or composite shader is drawn by our program of the same form, which keeps the pixels
    /// the fade leaves it; the others (1, 2) are not dithered: drawn whole by the level holding most of the pixels (the
    /// entering one from half the fade on), not by the other (both drawn whole fight for the same depth).
    /// `streamsOn` (the group's): whether our second stream is on the device's vertex format already, from a batch of the
    /// group before; it is then not set again, and a batch that binds it sets the flag. The caller puts the client's
    /// format back (CMapObjGroup::SetVertexVB) before a batch that does not read it and at the group's end. Null: our
    /// stream bound for this batch alone, Unbind putting the client's format back.
    Bound BindRetail(const client::CMapObj* root, client::CMapObjGroup* group, const client::SMOMaterial& material, uint32_t index,
                     uint32_t stockShader, bool* streamsOn = nullptr);

    /// The pixel register of the cross-fade row.
    inline constexpr uint32_t kFadeRegister = 14;
    /// The pixel register of the colour form 23 fades its layers to by MOC2's alpha.
    inline constexpr uint32_t kLayerTintRegister = 15;

    /// The vertex register of the map lights' count (x the lights, y 1 when given); the light rows follow it (draw/MapLights.hpp).
    /// Zero: none, the client's own lights then light the vertices.
    inline constexpr uint32_t kMapLightRegister = 40;

    /// Whether our program of a client shader id can stand in for it in a cross-fade.
    inline bool FadeForm(uint32_t shader) { return shader == 0 || (shader >= 3 && shader <= 6); }

    /// A material our programs draw with a second colour or coordinates: its groups carry the client's two-layer
    /// vertices (as for its composite). False when its programs are not made.
    bool ReadsTwoLayers(const client::CMapObj* root, uint32_t material);

    /// A group's draw begins: the constants of ours are set again at its first batch (another extension may have written them).
    void NewGroup();

    /// After the batch's draw: our samplers emptied and, unless `streamsKept`, the client's vertex format back (see BindRetail).
    void Unbind(client::CMapObjGroup* group, const Bound& bound, bool streamsKept = false);

    /// The sampler of a material slot in our programs (s4-s7 are the client's shadow maps).
    inline constexpr uint32_t kSlotSampler[9] = {0, 1, 2, 3, 8, 9, 10, 11, 12};
}
