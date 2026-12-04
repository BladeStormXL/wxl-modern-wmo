// SPDX-License-Identifier: GPL-3.0-or-later
// Our programs of a newer shader over the client's choice for one batch.

#include "draw/Retail.hpp"

#include "bind/Counts.hpp"
#include "bind/RootSide.hpp"
#include "draw/Config.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/Gx.hpp"
#include "draw/MapLights.hpp"
#include "draw/Programs.hpp"
#include "draw/Streams.hpp"
#include "limits/Shaders.hpp"
#include "lod/Fade.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <algorithm>

namespace wxl_modern_wmo::draw
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace fade = ::wxl_modern_wmo::lod::fade;

        uint32_t g_toldLayers = 0, g_toldStream = 0;
        bool g_tintSet = false;   // the form 23 row is on the device for the group being drawn (made once a group, see NewGroup)
        bool g_lightsSet = false; // the map lights of the group being drawn are on the device
        float g_tint = -1.0f;

        /// The role of the draw in a cross-fade our programs dither: none for a draw of one level whole.
        fade::Role ActiveRole() { return fade::Dithering() ? fade::CurrentRole() : fade::Role::kNone; }

        /// The grey form 23 fades its layers to (Layer23FadeTint, followed at once).
        float LayerTint()
        {
            const ModernWmoDrawSettings* live = Live();
            return live ? live->Layer23FadeTint : g_config.layerTint;
        }

        CTexture** ClientTextures(const SMOMaterial& material)
        {
            return reinterpret_cast<CTexture**>(const_cast<uint32_t*>(&material.m_runTimeData[2]));
        }

        /// The client's permutations of the batch, as CMapObj::SelectWorldShaders makes them.
        uint32_t VertexPermutation()
        {
            const int32_t lighting = *reinterpret_cast<int32_t*>(off::CMapObj::s_lightingMode);
            const uint32_t lights = *reinterpret_cast<uint32_t*>(off::CWorldScene::s_fogPermute);
            const uint32_t shadow = std::min(*reinterpret_cast<uint32_t*>(off::CShaderEffect::s_shadowValue), 2u);
            return (lighting != 0) + 2 * (lights + 15 * shadow);
        }
        uint32_t PixelPermutation() { return reinterpret_cast<off::CShaderEffect::SelectShadowShaderFn>(off::CShaderEffect::SelectShadowShader)(); }

        /// The row of the draw in progress, made once a draw (its batches share it) and only read by the fade variants of
        /// our programs: nothing is set back afterwards.
        void SetFadeRow(fade::Role role, float mix, bool mirrored)
        {
            static uint32_t told = 0;
            if (told == fade::Serial())
                return;
            told = fade::Serial();
            const fade::Row row = fade::RowOf(role, mix, mirrored);
            const float values[4] = {row.x, row.y, row.z, row.w};
            gx::PixelConstants(kFadeRegister, values, 1);
        }

        /// Whether a newer material is drawn by our program of its own shader (as BindRetailInner's own path decides).
        bool OursDraws(const CMapObj* root, uint32_t index)
        {
            const bind::RootSide* side = bind::SideOf(root);
            if (!side || !side->savedMaterials || index >= side->materialCount)
                return false;
            const uint32_t shader = side->materials[index].shader;
            return shader >= limits::kStockShaders && programs::Usable(shader);
        }

        /// The material's slots past the client's first, bound on our samplers (the first colour texture standing in for a
        /// colour layer the file names but the content lacks).
        void BindTextures(const SMOMaterial& material, const bind::MaterialSide& ms, const limits::Retail& retail)
        {
            CTexture* const* client = ClientTextures(material);
            const bool clampS = (material.m_flags & 0x40) != 0, clampT = (material.m_flags & 0x80) != 0;
            CTexture* layers[9] = {};
            for (uint32_t slot = 1; slot < retail.effect.textures; ++slot)
                layers[slot] = slot == 1 && client[1] ? client[1] : ms.textures[slot];
            // A colour texture the file names but the content lacks would sample nothing, which the device reads as black:
            // the surface then draws black where that layer (or the second texture) weighs. That layer takes the first colour
            // texture the material does have instead (the first texture; a form's height textures, whose alpha an unbound
            // slot reads as 1, are left as they are). A slot the material leaves at FileDataID 0 is a layer it does not use:
            // a material short of a texture draws as its first layer alone, which the same first texture bound there gives
            // (a two-layer mix or the four layers' shares of it then give that layer's colour whatever weight the unused
            // layer carries), counted apart. The level shader's second texture is a light map added as an emission: absent,
            // it adds nothing (it is not a colour).
            const uint32_t colors = retail.effect.shader == 23 ? 5 : retail.effect.shader == 21 ? 1 : retail.effect.textures;
            CTexture* stand = nullptr;
            for (uint32_t slot = 1; slot < colors && !stand; ++slot)
                stand = layers[slot];
            if (!stand && material.m_texture1)
                stand = client[0];
            for (uint32_t slot = 1; slot < colors; ++slot)
                if (!layers[slot] && stand) {
                    layers[slot] = stand;
                    const uint32_t id = slot == 1 ? material.m_texture2 : slot - 2 < ms.extraCount ? ms.extra[slot - 2] : 0;
                    ++(id ? bind::GetCounts().programSlotsStoodIn : bind::GetCounts().programSlotsUnused);
                }
            for (uint32_t slot = 1; slot < retail.effect.textures; ++slot) {
                CGxTex* tex = gx::GxTex(layers[slot]);
                if (tex)
                    gx::Wrap(tex, clampS, clampT);
                gx::Bind(static_cast<EGxRenderState>(GxRs_Texture0 + kSlotSampler[slot]), tex);
            }
            // The four layers' first slot is an environment map: the client's placeholder for a material without a first
            // texture (green) would light the surface green; it is left empty.
            if (retail.effect.shader == 23 && !material.m_texture1)
                gx::Bind(static_cast<EGxRenderState>(GxRs_Texture0 + kSlotSampler[0]), nullptr);
        }

        Bound BindRetailInner(const CMapObj* root, CMapObjGroup* group, const SMOMaterial& material, uint32_t index, uint32_t stockShader,
                              bool* streamsOn)
        {
            Bound bound;
            const fade::Role role = ActiveRole();
            // The client's own materials of a level cross-fade: our program of their form over the client's pixel program
            // (its vertex program, textures and constants stay), told which pixels to keep. Not a newer material our program
            // of its own shader draws: CreateMaterial gave it a stock family (material.m_shader) and the client's textures of
            // that family, a shader 23's first one the client's green placeholder when its texture_1 is 0: its own program's
            // fade variant draws it below, as it is drawn outside the fade.
            if (role != fade::Role::kNone && FadeForm(stockShader) && material.m_shader < limits::kStockShaders && !OursDraws(root, index)) {
                if (CGxShader* pixel = programs::Pixel(stockShader, PixelPermutation(), true)) {
                    gx::Bind(GxRs_PixelShader, pixel);
                    SetFadeRow(role, fade::CurrentMix(), fade::CurrentMirrored());
                    bound.fade = true;
                }
                bound.why = 1;
                return bound;
            }
            bound.why = 2;
            if (!programs::Active())
                return bound;
            bound.why = 3;
            const bind::RootSide* side = bind::SideOf(root);
            if (!side || !side->savedMaterials || index >= side->materialCount)
                return bound;
            const bind::MaterialSide& ms = side->materials[index];
            bound.why = 4;
            if (ms.shader < limits::kStockShaders)
                return bound;
            const limits::Retail retail = limits::RetailOf(ms.shader);
            bound.why = 5;
            if (!retail.drawn || !programs::Usable(ms.shader)) {
                ++bind::GetCounts().programFallbacks;
                return bound;
            }
            const limits::Kind kind = retail.effect.kind;
            bound.why = 6;
            if (limits::TwoLayers(kind) && !(group->m_unkLoadedFlag & 0x8)) {
                ++bind::GetCounts().programFallbacks;
                if (bind::LogFew(g_toldLayers))
                    wxl::Log::Warn("map objects: {} group {}: shader {} without the two-layer vertices: drawn by its stock family",
                                   root->m_wmoName, group->m_groupName, ms.shader);
                return bound;
            }
            CGxShader* vertex = programs::Vertex(kind, VertexPermutation());
            CGxShader* pixel = programs::Pixel(ms.shader, PixelPermutation(), role != fade::Role::kNone);
            bound.why = 7;
            if (!vertex || !pixel) {
                ++bind::GetCounts().programFallbacks;
                return bound;
            }
            bound.why = 8;
            if (limits::Streams(kind)) {
                // On the device's vertex format already from a batch of this group before (nothing sets another format
                // between two batches of a group but our own caller, which then clears the flag).
                if (!(streamsOn && *streamsOn)) {
                    if (!streams::Bind(group)) {
                        ++bind::GetCounts().programFallbacks;
                        if (bind::LogFew(g_toldStream))
                            wxl::Log::Warn("map objects: {} group {}: no room for its third and fourth coordinates: shader {} drawn by its stock family",
                                           root->m_wmoName, group->m_groupName, ms.shader);
                        return bound;
                    }
                    if (streamsOn)
                        *streamsOn = true;
                }
                bound.streams = true;
            }
            // The map lights of the group (wxl.maplight) written once a group, before its first batch of ours: the count row
            // the vertex programs read is zero where the service is absent or no light reaches the group, and is never left
            // as another extension wrote it.
            if (!g_lightsSet) {
                maplight::Upload(group);
                g_lightsSet = true;
            }
            BindTextures(material, ms, retail);
            bound.textures = retail.effect.textures;
            bound.shader = static_cast<uint8_t>(ms.shader);
            gx::Bind(GxRs_VertexShader, vertex);
            gx::Bind(GxRs_PixelShader, pixel);
            bound.ours = true, bound.why = 0;
            // The grey form 23 fades its layers to: set when it changes or once a group drawn (another extension may write the
            // register between groups), not for each batch.
            if (ms.shader == 23 && (!g_tintSet || g_tint != LayerTint())) {
                const float tint = LayerTint();
                const float row[4] = {tint, tint, tint, 0.0f};
                gx::PixelConstants(kLayerTintRegister, row, 1);
                g_tintSet = true, g_tint = tint;
            }
            if (role != fade::Role::kNone) {
                SetFadeRow(role, fade::CurrentMix(), fade::CurrentMirrored());
                bound.fade = true;
            }
            ++bind::GetCounts().programBatches;
            return bound;
        }
    }

    bool ReadsTwoLayers(const CMapObj* root, uint32_t index)
    {
        const bind::RootSide* side = bind::SideOf(root);
        if (!side || !side->savedMaterials || index >= side->materialCount)
            return false;
        const uint32_t shader = side->materials[index].shader;
        if (shader < limits::kStockShaders || !programs::Usable(shader))
            return false;
        return limits::TwoLayers(limits::RetailOf(shader).effect.kind);
    }

    Bound BindRetail(const CMapObj* root, CMapObjGroup* group, const SMOMaterial& material, uint32_t index, uint32_t stockShader,
                     bool* streamsOn)
    {
        Bound bound = BindRetailInner(root, group, material, index, stockShader, streamsOn);
        if (const fade::Role role = ActiveRole(); role != fade::Role::kNone) {
            bind::Counts& counts = bind::GetCounts();
            ++(role == fade::Role::kEnter ? counts.fadeEnter : counts.fadeLeave);
            const uint32_t id = bound.ours ? bound.shader : material.m_shader;   // a newer material by its own shader id
            ++(bound.fade ? counts.fadeDithered : counts.fadeExcluded)[id < limits::kShaderIds ? id : limits::kShaderIds - 1];
            // Not dithered: drawn by one level only, the one holding most of the pixels.
            if (!bound.fade && (role == fade::Role::kEnter) != (fade::CurrentMix() >= 0.5f)) {
                bound.skip = true;
                ++counts.fadeSkipped;
            }
        }
        return bound;
    }

    void NewGroup() { g_tintSet = false, g_lightsSet = false; }

    void Unbind(CMapObjGroup* group, const Bound& bound, bool streamsKept)
    {
        if (!bound.ours)
            return;
        for (uint32_t slot = 2; slot < bound.textures; ++slot)
            gx::Bind(static_cast<EGxRenderState>(GxRs_Texture0 + kSlotSampler[slot]), nullptr);
        if (bound.streams && !streamsKept)
            reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(off::CMapObjGroup::SetVertexVB)(group, nullptr);
    }
}
