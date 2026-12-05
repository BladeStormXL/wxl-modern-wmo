// SPDX-License-Identifier: GPL-3.0-or-later
// One batch of a map object group drawn by the unified colour pass: textures, shader id, shared states, then the
// passes of an ordinary or a transition batch, each ending with the device's draw (see UnifiedRenderBatch.hpp).

#include "native/UnifiedRenderBatch.hpp"

#include "bind/Batches.hpp"
#include "draw/Config.hpp"
#include "draw/DrawStats.hpp"
#include "draw/GreenWatch.hpp"
#include "draw/PassTrace.hpp"
#include "native/UnifiedRenderStock.hpp"

namespace wxl_modern_wmo::native::unified
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace stats = ::wxl_modern_wmo::draw::stats;
        namespace trace = ::wxl_modern_wmo::draw::trace;

        // A material's flags (SMOMaterial::m_flags).
        constexpr uint32_t kUnlit = 0x1;
        constexpr uint32_t kUnfogged = 0x2;
        constexpr uint32_t kTwoSided = 0x4;
        constexpr uint32_t kNightGlow = 0x10;
        constexpr uint32_t kWindowLight = 0x20;
        constexpr uint32_t kClampS = 0x40;
        constexpr uint32_t kClampT = 0x80;

        /// A group lit as an exterior (CMapObjGroup::m_flags 0x8 or 0x40).
        constexpr int32_t kExteriorLit = 0x48;

        // The blending modes of a transition batch's passes.
        constexpr int32_t kFirstPassBlend = 9;
        constexpr int32_t kSecondPassBlend = 7;
        constexpr int32_t kThirdPassBlend = 10;

        // The fog modes of the passes.
        constexpr int32_t kExteriorFog = 2;
        constexpr int32_t kVertexAlphaFog = 6;
        constexpr int32_t kFogFlag4 = 0x4;

        // Lighting modes.
        constexpr uint32_t kLightingNone = 0;
        constexpr uint32_t kLightingInterior = 3;

        /// The client's shader id a diffuse material without blending takes when its first texture is not opaque.
        constexpr uint32_t kTranslucentDiffuse = 4;

        /// a + b saturated at 255, halved.
        uint8_t HalfSaturated(uint8_t a, uint8_t b)
        {
            const uint32_t sum = uint32_t{a} + b;
            return static_cast<uint8_t>((sum > 255 ? 255 : sum) >> 1);
        }

        CTexture* Handle(uint32_t word) { return reinterpret_cast<CTexture*>(static_cast<uintptr_t>(word)); }
    }

    /// What one batch's draw reads.
    struct GroupDraw::Item
    {
        uint32_t index;
        const SMOBatch& batch;
        uint32_t materialIndex;
        const SMOMaterial& material;
        CGxTex* texture0;
        CGxTex* texture1;
        uint32_t shader;
        bool transition;
    };

    GroupDraw::GroupDraw(CMapObj* root, CMapObjGroup* group, const bind::RootSide* side, bool sample, bool fresh,
                         const uint8_t* decals, int32_t fogMode, CGxTex* defaultTexture)
        : m_root(root), m_group(group), m_side(side), m_decals(decals), m_defaultTexture(defaultTexture), m_fogMode(fogMode),
          m_sample(sample), m_fresh(fresh)
    {
        draw::NewGroup();
    }

    void GroupDraw::Batch(uint32_t index)
    {
        const SMOBatch& batch = m_group->m_batchList[index];
        const uint32_t materialIndex = bind::BatchMaterial(batch, m_root);
        const SMOMaterial& material = m_root->m_materialList[materialIndex];
        CTexture* const handle0 = Handle(material.m_runTimeData[2]);
        CTexture* const handle1 = Handle(material.m_runTimeData[3]);

        // The textures: the default texture stands in for one not loaded; without it the batch is not drawn.
        CGxTex* texture0 = calls::TextureGetGxTex(handle0, 0);
        if (!texture0)
            texture0 = m_defaultTexture;
        if (!texture0)
        {
            if (m_sample)
                stats::LeftOut(stats::Left::kNoTexture);
            return;
        }
        CGxTex* texture1 = nullptr;
        if (handle1)
        {
            texture1 = calls::TextureGetGxTex(handle1, 0);
            if (!texture1)
                texture1 = m_defaultTexture;
            if (!texture1)
            {
                if (m_sample)
                    stats::LeftOut(stats::Left::kNoTexture);
                return;
            }
        }

        uint32_t shader = material.m_shader;
        if (material.m_shader == 0 && material.m_blendMode == 0 && !calls::TextureIsOpaque(handle0))
            shader = kTranslucentDiffuse;

        const bool transition = index < uint32_t{m_group->m_transparencyBatchesCount};
        const Item item{index, batch, materialIndex, material, texture0, texture1, shader, transition};
        CommonStates(item);

        const uint32_t flags = material.m_flags;
        if (!transition)
        {
            if (m_group->m_flags & kExteriorLit)
            {
                calls::SetLighting(m_group, (flags & kUnlit) ? 0 : 1);
                Shadow(false);
                calls::SetFog(kExteriorFog);
            }
            else
            {
                calls::SetLighting(m_group, (flags & kWindowLight) ? 2 : 3);
                Shadow(true);
                calls::SetFog(m_fogMode);
            }
            calls::SetState(GxRs_BlendingMode, static_cast<int32_t>(material.m_blendMode));
            calls::SetAlphaRefDefault();
            Select(item);
            Draw(item);
            return;
        }

        // A transition batch: its passes' fog is none for an unfogged material.
        const auto fog = [&](int32_t mode) { calls::SetFog((flags & kUnfogged) ? 0 : mode); };
        const uint32_t batchLighting = (flags & kUnlit) ? 0 : (flags & kWindowLight) ? 2 : 1;
        if (calls::ShadersOn())
        {
            fog(m_fogMode);
            Shadow(false);
            calls::SetLighting(m_group, batchLighting);
            fog(kExteriorFog);
            calls::SetState(GxRs_BlendingMode, kFirstPassBlend);
            calls::SetAlphaRefDefault();
            Select(item);
            Draw(item);

            calls::SetLighting(m_group, kLightingInterior);
            fog(m_fogMode);
            Shadow(true);
            calls::SetState(GxRs_BlendingMode, kSecondPassBlend);
            calls::SetAlphaRefDefault();
            Select(item);
            Draw(item);
            return;
        }

        // Without the client's shaders: three passes over the transparency and vertex buffers, no programs.
        fog(m_fogMode);
        Shadow(false);
        calls::SetState(GxRs_ColorMaterial, 0);
        calls::SetTransparencyVB(m_group);
        calls::SetLighting(m_group, batchLighting);
        fog(kVertexAlphaFog);
        calls::SetState(GxRs_BlendingMode, kFirstPassBlend);
        calls::SetAlphaRefDefault();
        Draw(item);

        calls::SetLighting(m_group, kLightingInterior);
        fog(m_fogMode | kFogFlag4);
        calls::SetState(GxRs_BlendingMode, kSecondPassBlend);
        calls::SetAlphaRefDefault();
        Draw(item);

        calls::SetVertexVB(m_group);
        calls::SetLighting(m_group, kLightingNone);
        fog(m_fogMode);
        calls::SetState(GxRs_BlendingMode, kThirdPassBlend);
        calls::SetAlphaRefDefault();
        Draw(item);
        calls::SetState(GxRs_ColorMaterial, 2);
    }

    void GroupDraw::CommonStates(const Item& item)
    {
        const SMOMaterial& material = item.material;
        const uint32_t flags = material.m_flags;
        calls::SetState(GxRs_Culling, (flags & kTwoSided) ? 0 : 1);

        // The emissive colour: the ambient, plus the night glow of a material that has one; b, g and r saturated and
        // halved, a wrapped.
        const CImVector ambient = calls::EmissiveAmbient();
        const CImVector glow = (flags & kNightGlow) ? material.m_frameSidnColor : CImVector{};
        CImVector emissive{};
        emissive.b = HalfSaturated(ambient.b, glow.b);
        emissive.g = HalfSaturated(ambient.g, glow.g);
        emissive.r = HalfSaturated(ambient.r, glow.r);
        emissive.a = static_cast<uint8_t>(uint32_t{ambient.a} + glow.a);
        calls::SetEmissiveColor(emissive);

        draw::gx::Wrap(item.texture0, (flags & kClampS) != 0, (flags & kClampT) != 0);
        calls::RsSet(GxRs_Texture0, item.texture0);
        calls::RsSet(GxRs_Texture1, item.texture1);
        calls::SetEffect(calls::UnifiedShader(item.shader));
        Decal(item.index);
    }

    void GroupDraw::Decal(uint32_t index)
    {
        if (!m_decals && !m_slope)
            return;
        const bool decal = m_decals && m_decals[index] != 0;
        calls::SetStateFloat(GxRs_PolygonOffset, decal ? draw::g_config.decalBias : 0.0f);
        if (decal != m_slope && draw::g_config.decalSlope > 0.0f)
        {
            draw::gx::SlopeScaleDepthBias(decal ? -draw::g_config.decalSlope : 0.0f);
            m_slope = decal;
        }
    }

    void GroupDraw::Shadow(bool interior)
    {
        const int32_t want = interior ? 1 : 0;
        int32_t& current = calls::ShadowInterior();
        if (current == want)
            return;
        current = want;
        calls::SetShadowMapGenericInterior(want);
        const uint32_t value = calls::GetShadowValue();
        calls::ShadowValue() = interior ? (value != 0 ? 1u : 0u) : value;
    }

    void GroupDraw::Select(const Item& item)
    {
        calls::SelectWorldShaders();
        if (!calls::ShadersOn())
        {
            m_bound = {};
            return;
        }
        const bool streamsWereOn = m_streams;
        m_bound = draw::BindRetail(m_root, m_group, item.material, item.materialIndex, item.shader, &m_streams);
        if (streamsWereOn && !m_bound.streams)
        {
            calls::SetVertexVB(m_group);
            m_streams = false;
        }
    }

    void GroupDraw::Draw(const Item& item)
    {
        if (m_bound.skip)
        {
            m_bound = {};
            return;
        }

        draw::green::Batch watched;
        watched.root = m_root;
        watched.group = m_group;
        watched.material = item.materialIndex;
        watched.clientShader = item.material.m_shader;
        watched.fileShader = m_side && m_side->savedMaterials && item.materialIndex < m_side->materialCount
                                 ? m_side->materials[item.materialIndex].shader
                                 : item.material.m_shader;
        watched.texture1 = item.material.m_texture1;
        watched.transition = item.transition;
        watched.client = &item.material;
        watched.sample = m_sample;
        const uint64_t greenAt = m_sample ? stats::Now() : 0;
        draw::green::BeforeDraw(watched);
        if (m_sample)
        {
            stats::AddGreen(stats::Now() - greenAt);
            stats::BeforeDraw(item.transition ? stats::Place::kTransition
                              : m_deferred    ? stats::Place::kBlendedLast
                                              : stats::Place::kOpaque);
        }

        const uint32_t pending = m_fresh ? trace::PendingTextures() : 0;
        const bool timed = m_sample || m_fresh;
        const uint64_t drawAt = timed ? trace::Now() : 0;
        const SMOBatch& batch = item.batch;
        calls::DrawBatch(calls::Triangles(batch.m_indexStart, batch.m_indexCount, batch.m_vertexStart, batch.m_vertexEnd));
        if (timed)
        {
            const uint64_t took = trace::Now() - drawAt;
            if (m_sample)
                stats::AfterDraw(took);
            if (m_fresh)
            {
                trace::Add(trace::Part::kFreshDraw, took);
                if (pending)
                    trace::Add(trace::Part::kFreshPending, took);
            }
        }
        ++m_draws;
        draw::Unbind(m_group, m_bound, true);
        m_bound = {};
    }

    void GroupDraw::Finish()
    {
        if (m_streams)
            calls::SetVertexVB(m_group);
        m_streams = false;
    }
}
