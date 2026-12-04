// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UnifiedRender's draw of one batch: its material and textures, the client's states, the decal depth bias, the
// green placeholder's watch, our programs of a newer shader, and the device's draws, timed on the frames the draw
// statistics and the pass trace measure.

#include "native/UnifiedRenderBatch.hpp"

#include "native/UnifiedRenderStock.hpp"
#include "bind/Batches.hpp"
#include "draw/Config.hpp"
#include "draw/DrawStats.hpp"
#include "draw/Gx.hpp"
#include "draw/PassTrace.hpp"
#include "draw/Programs.hpp"
#include "draw/Retail.hpp"

namespace wxl_modern_wmo::native::unified
{
    namespace
    {
        namespace stats = ::wxl_modern_wmo::draw::stats;
        namespace trace = ::wxl_modern_wmo::draw::trace;
    }

    GroupDraw::GroupDraw(CMapObj* root, CMapObjGroup* group, const bind::RootSide* side, bool sample, bool fresh,
                         const uint8_t* decals, int32_t fogMode, CGxTex* defaultTex)
        : _root(root), _group(group), _side(side), _sample(sample), _fresh(fresh), _decals(decals), _fogMode(fogMode),
          _defaultTex(defaultTex)
    {
        _greenBatch.root = root, _greenBatch.group = group;
        ::wxl_modern_wmo::draw::NewGroup();
    }

    void GroupDraw::End()
    {
        if (_streamsOn)
            stock::CMapObjGroup_SetVertexVB(_group, nullptr);
        _streamsOn = false;
    }

    void GroupDraw::Select(SMOBatch& batch, uint32_t shader)
    {
        _bound = {};
        if (!stock::CShaderEffect_s_enableShaders)
            return;
        const uint32_t materialIndex = bind::BatchMaterial(batch, _root);
        _bound = ::wxl_modern_wmo::draw::BindRetail(_root, _group, _root->m_materialList[materialIndex], materialIndex, shader, &_streamsOn);
        // The client's own vertex format back for a batch that does not read our stream.
        if (_streamsOn && !_bound.streams) {
            stock::CMapObjGroup_SetVertexVB(_group, nullptr);
            _streamsOn = false;
        }
    }

    void GroupDraw::Issue(CGxBatch& gxBatch, uint32_t i)
    {
        if (_bound.skip) {
            _bound = {};
            return;
        }
        _greenBatch.transition = i < static_cast<uint32_t>(_group->m_transparencyBatchesCount);
        _greenBatch.sample = _sample;
        const uint64_t greenStart = _sample ? stats::Now() : 0;
        ::wxl_modern_wmo::draw::green::BeforeDraw(_greenBatch);
        uint64_t t = 0;
        if (_sample) {
            stats::AddGreen(stats::Now() - greenStart);
            stats::BeforeDraw(i < static_cast<uint32_t>(_group->m_transparencyBatchesCount) ? stats::Place::kTransition
                              : drawingLater ? stats::Place::kBlendedLast : stats::Place::kOpaque);
            t = stats::Now();
        }
        const uint32_t pending = _fresh ? trace::PendingTextures() : 0;
        const uint64_t freshDraw = _fresh ? trace::Now() : 0;
        [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &gxBatch, 1); }(stock::g_theGxDevicePtr);
        if (_fresh) {
            const uint64_t ticks = trace::Now() - freshDraw;
            trace::Add(trace::Part::kFreshDraw, ticks);
            if (pending)
                trace::Add(trace::Part::kFreshPending, ticks);
        }
        if (_sample)
            stats::AfterDraw(stats::Now() - t);
        ++draws;
        ::wxl_modern_wmo::draw::Unbind(_group, _bound, true);
        _bound = {};
    }

    void GroupDraw::DrawBatch(uint32_t i, SMOBatch& batch)
    {
        const uint32_t materialIndex = bind::BatchMaterial(batch, _root);
        SMOMaterial& material = _root->m_materialList[materialIndex];
        _greenBatch.material = materialIndex, _greenBatch.clientShader = material.m_shader, _greenBatch.texture1 = material.m_texture1;
        _greenBatch.fileShader = _side && _side->savedMaterials && materialIndex < _side->materialCount ? _side->materials[materialIndex].shader
                                                                                                  : material.m_shader;
        _greenBatch.client = &material;
        CTexture* texture = SMOMaterial_Textures(&(material))[0];
        CGxTex* gxTex0 = stock::TextureGetGxTex(texture, 0, nullptr);

        if (!gxTex0) {
            if (!_defaultTex) {
                if (_sample)
                    stats::LeftOut(stats::Left::kNoTexture);
                return;
            }

            gxTex0 = _defaultTex;
        }

        CGxTex* gxTex1 = nullptr;

        if (SMOMaterial_Textures(&(material))[1]) {
            gxTex1 = stock::TextureGetGxTex(SMOMaterial_Textures(&(material))[1], 0, nullptr);

            if (!gxTex1) {
                if (!_defaultTex) {
                    if (_sample)
                        stats::LeftOut(stats::Left::kNoTexture);
                    return;
                }

                gxTex1 = _defaultTex;
            }
        }

        uint32_t shader = material.m_shader;

        if (!shader && !material.m_blendMode && !stock::TextureIsOpaque(texture)) {
            shader = 4;
        }

        GxRsSet(GxRs_Culling, static_cast<int32_t>((material.m_flags & 0x4) == 0));

        uint32_t sidn = (material.m_flags & 0x10) ? *reinterpret_cast<uint32_t*>(&material.m_frameSidnColor) : 0;
        uint32_t sum = stock::s_emissiveAmbient + sidn;
        uint32_t carry = (sum ^ stock::s_emissiveAmbient ^ sidn) & 0x1010100;
        uint32_t saturated = (carry - (carry >> 8)) | (sum - carry);
        CImVector emissive = *reinterpret_cast<CImVector*>(&saturated);
        emissive.g >>= 1;
        emissive.b >>= 1;
        emissive.r >>= 1;
        stock::CMapObj_SetEmissiveColor(emissive);

        stock::GxTexSetWrap(gxTex0, static_cast<EGxTexWrapMode>((material.m_flags & 0x40) == 0), static_cast<EGxTexWrapMode>((material.m_flags & 0x80) == 0));
        CShaderEffect* effect = stock::CMapObj_s_unifiedShaders[shader];
        stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex0);
        stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture1, gxTex1);
        stock::CShaderEffect_SetCurrent(effect, nullptr);

        if (_decals || slopeSet) {
            const bool decal = _decals && _decals[i];
            reinterpret_cast<::wxl::offsets::GxRsSet_763C70Fn>(::wxl::offsets::GxRsSet_763C70)(GxRs_PolygonOffset, decal ? ::wxl_modern_wmo::draw::g_config.decalBias : 0.0f);
            if (decal != slopeSet && ::wxl_modern_wmo::draw::g_config.decalSlope > 0.0f) {
                ::wxl_modern_wmo::draw::gx::SlopeScaleDepthBias(decal ? -::wxl_modern_wmo::draw::g_config.decalSlope : 0.0f);
                slopeSet = decal;
            }
        }

        if (i >= _group->m_transparencyBatchesCount) {
            if (_group->m_flags & 0x48) {
                stock::CMapObjGroup_SetLighting(_group, (material.m_flags & 0x1) == 0);
                if (stock::s_shadowInterior) {
                    stock::s_shadowInterior = 0;
                    stock::CShadowCache_SetShadowMapGenericInterior(0);
                    stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue();
                }

                stock::SetShaderFogFromDayNight(2);
            } else {
                if (material.m_flags & 0x20) {
                    stock::CMapObjGroup_SetLighting(_group, 2);
                } else {
                    stock::CMapObjGroup_SetLighting(_group, 3);
                }

                if (stock::s_shadowInterior != 1) {
                    stock::s_shadowInterior = 1;
                    stock::CShadowCache_SetShadowMapGenericInterior(1);
                    stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
                }

                SetShaderFogFromDayNight(_fogMode);
            }

            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(material.m_blendMode));
            stock::CShaderEffect_SetAlphaRefDefault();
            stock::CMapObj_SelectWorldShaders();
            Select(batch, shader);
            CGxBatch draw;
            draw.m_primType = GxPrim_Triangles;
            draw.m_start = batch.m_indexStart;
            draw.m_count = batch.m_indexCount;
            draw.m_minIndex = batch.m_vertexStart;
            draw.m_maxIndex = batch.m_vertexEnd;
            Issue(draw, i);
            return;
        }

        stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? _fogMode : 0);
        if (stock::s_shadowInterior) {
            stock::s_shadowInterior = 0;
            stock::CShadowCache_SetShadowMapGenericInterior(0);
            stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue();
        }

        if (stock::CShaderEffect_s_enableShaders) {
            stock::CMapObjGroup_SetLighting(_group, (material.m_flags & 0x1) ? 0 : ((material.m_flags & 0x20) != 0) + 1);
            stock::SetShaderFogFromDayNight(~material.m_flags & 0x2);
            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(9));
            stock::CShaderEffect_SetAlphaRefDefault();
            stock::CMapObj_SelectWorldShaders();
            Select(batch, shader);
            CGxBatch draw;
            draw.m_primType = GxPrim_Triangles;
            draw.m_start = batch.m_indexStart;
            draw.m_count = batch.m_indexCount;
            draw.m_minIndex = batch.m_vertexStart;
            draw.m_maxIndex = batch.m_vertexEnd;
            Issue(draw, i);

            stock::CMapObjGroup_SetLighting(_group, 3);
            stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? _fogMode : 0);
            if (stock::s_shadowInterior != 1) {
                stock::s_shadowInterior = 1;
                stock::CShadowCache_SetShadowMapGenericInterior(1);
                stock::CShaderEffect_s_shadowValue = stock::CShadowCache_GetShadowValue() != 0;
            }

            GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(7));
            stock::CShaderEffect_SetAlphaRefDefault();
            stock::CMapObj_SelectWorldShaders();
            Select(batch, shader);
            CGxBatch draw2;
            draw2.m_primType = GxPrim_Triangles;
            draw2.m_start = batch.m_indexStart;
            draw2.m_count = batch.m_indexCount;
            draw2.m_minIndex = batch.m_vertexStart;
            draw2.m_maxIndex = batch.m_vertexEnd;
            Issue(draw2, i);
            return;
        }

        GxRsSet(GxRs_ColorMaterial, static_cast<int32_t>(0));
        stock::CMapObjGroup_SetTransparencyVB(_group, nullptr);
        stock::CMapObjGroup_SetLighting(_group, (material.m_flags & 0x1) ? 0 : ((material.m_flags & 0x20) != 0) + 1);
        stock::SetShaderFogFromDayNight((material.m_flags & 0x2) ? 0 : 6);
        GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(9));
        stock::CShaderEffect_SetAlphaRefDefault();
        CGxBatch draw;
        draw.m_primType = GxPrim_Triangles;
        draw.m_start = batch.m_indexStart;
        draw.m_count = batch.m_indexCount;
        draw.m_minIndex = batch.m_vertexStart;
        draw.m_maxIndex = batch.m_vertexEnd;
        Issue(draw, i);

        stock::CMapObjGroup_SetLighting(_group, 3);
        stock::SetShaderFogFromDayNight((material.m_flags & 0x2) ? 0 : (_fogMode | 4));
        GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(7));
        stock::CShaderEffect_SetAlphaRefDefault();
        CGxBatch draw2;
        draw2.m_primType = GxPrim_Triangles;
        draw2.m_start = batch.m_indexStart;
        draw2.m_count = batch.m_indexCount;
        draw2.m_minIndex = batch.m_vertexStart;
        draw2.m_maxIndex = batch.m_vertexEnd;
        Issue(draw2, i);

        stock::CMapObjGroup_SetVertexVB(_group, nullptr);
        stock::CMapObjGroup_SetLighting(_group, 0);
        stock::SetShaderFogFromDayNight((material.m_flags & 0x2) == 0 ? _fogMode : 0);
        GxRsSet(GxRs_BlendingMode, static_cast<int32_t>(10));
        stock::CShaderEffect_SetAlphaRefDefault();
        CGxBatch draw3;
        draw3.m_primType = GxPrim_Triangles;
        draw3.m_start = batch.m_indexStart;
        draw3.m_count = batch.m_indexCount;
        draw3.m_minIndex = batch.m_vertexStart;
        draw3.m_maxIndex = batch.m_vertexEnd;
        Issue(draw3, i);

        stock::GxRsSet(GxRs_ColorMaterial, static_cast<int32_t>(2));
    }
}
