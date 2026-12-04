// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderMapObjGroupsColor: a batch's material by its wide id where a newer file keeps it there.

// baseline: gen/CMapObj_RenderMapObjGroupsColor.gen.cpp 0xfff39b4d731abca0

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "bind/Batches.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CGxDevice_Caps = reinterpret_cast<CGxCaps &(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::BSN::BSNEncodedObject_Battlenet_Presence_FieldVal_Protocol::GetEncoder);
            inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
            inline const auto op_mul_004C1F00 = reinterpret_cast<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C1F00);
            inline const auto CGxDevice_BufStream = reinterpret_cast<CGxBuf *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufStream);
            inline const auto GxPrimVertexPtr_00681B00 = reinterpret_cast<void(__cdecl*)(CGxBuf *, EGxVertexBufferFormat)>(::wxl::offsets::GxPrimVertexPtr);
            inline const auto CGxDevice_PrimIndexPtr = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, CGxBuf *)>(::wxl::offsets::CGxDevice::PrimIndexPtr);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
            inline uint32_t* const CGxDevice_s_alphaRef = reinterpret_cast<uint32_t*>(::wxl::offsets::CGxDevice::s_alphaRef);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    static CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, int32_t value)
    {
        if (!stock::g_theGxDevicePtr->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), which);

        if (state.m_value.m_data.p != reinterpret_cast<void*>(static_cast<intptr_t>(value))) {
            stock::CGxDevice_IRsDirty(stock::g_theGxDevicePtr, nullptr, which);
            state.m_value.m_data.p = reinterpret_cast<void*>(static_cast<intptr_t>(value));
        }
    }

    // CGxDevice::RsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl CGxDevice_RsSet(CGxDevice* self, EGxRenderState which, void * value)
    {
        if (!self->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(self->m_appRenderStates), which);

        if (state.m_value.m_data.p == value) {
            return;
        }

        stock::CGxDevice_IRsDirty(self, nullptr, which);
        state.m_value.m_data.p = value;

        if (value && which >= GxRs_Texture0 && which <= GxRs_Texture15) {
            CGxTex* texId = static_cast<CGxTex*>(value);

            if (texId->m_flags.m_renderTarget && texId->m_needsUpdate) {
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxTex *)>((*reinterpret_cast<void* const* const*>(wxl_o))[0])(wxl_o, nullptr, texId); }(self);
            }
        }
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, void * value)
    {
        CGxDevice_RsSet(stock::g_theGxDevicePtr, which, value);
    }

    // C44Matrix::operator=, inlined in Wow.exe: a function of its own here.
    static C44Matrix & __cdecl C44Matrix_op_set(C44Matrix* self, const C44Matrix & m)
    {
        self->a0 = m.a0;
        self->a1 = m.a1;
        self->a2 = m.a2;
        self->a3 = m.a3;
        self->b0 = m.b0;
        self->b1 = m.b1;
        self->b2 = m.b2;
        self->b3 = m.b3;
        self->c0 = m.c0;
        self->c1 = m.c1;
        self->c2 = m.c2;
        self->c3 = m.c3;
        self->d0 = m.d0;
        self->d1 = m.d1;
        self->d2 = m.d2;
        self->d3 = m.d3;
        return *self;
    }

    // CMapObj::RenderMapObjGroupsColor (wxl::offsets::CMapObj::RenderMapObjGroupsColor, cdecl).
    void __cdecl CMapObj_RenderMapObjGroupsColor(CMapObjGroup ** groups, uint32_t count, C44Matrix ** matrices, const C44Matrix * world, int32_t * a5)
    {
        uint32_t color = static_cast<uint32_t>(*a5);

        if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
            color = (color & 0xFF00FF00) | ((color >> 16) & 0xFF) | ((color & 0xFF) << 16);
        }

        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        GxRsSet(GxRs_BlendingMode, 0);
        GxRsSet(GxRs_AlphaRef, static_cast<int32_t>(stock::CGxDevice_s_alphaRef[stock::g_theGxDevicePtr->m_appRenderStates.m_data[GxRs_BlendingMode].m_value.m_data.i[0]]));
        GxRsSet(GxRs_VertexShader, static_cast<void*>(nullptr));
        GxRsSet(GxRs_PixelShader, static_cast<void*>(nullptr));

        for (uint32_t i = 0; i < count; i++) {
            CMapObjGroup* group = groups[i];
            CMapObj* mapObj = group->m_parent;
            C44Matrix transform = [&] { C44Matrix wxl_r; stock::op_mul_004C1F00(&wxl_r, *matrices[i], *world); return wxl_r; }();
            CGxMatrixStack& stack = stock::g_theGxDevicePtr->m_xforms[GxXform_World];
            stack.m_dirty = 1;
            stack.m_flags[stack.m_level] &= ~F_Identity;
            C44Matrix_op_set(&(stack.m_mtx[stack.m_level]), transform);

            if (!group->m_batchListCount) {
                continue;
            }

            CGxBuf* vertexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Vertex, sizeof(CGxVertexPNC), group->m_vertexListCount);
            CGxVertexPNC* vertex = reinterpret_cast<CGxVertexPNC*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, vertexBuf); }(stock::g_theGxDevicePtr));

            for (int32_t j = 0; j < group->m_vertexListCount; j++) {
                vertex->m_position = group->m_vertexList[j];
                vertex->m_normal = group->m_normalList[j];
                *reinterpret_cast<uint32_t*>(&vertex->m_color) = color;
                vertex++;
            }

            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, vertexBuf, 0); }(stock::g_theGxDevicePtr);
            vertexBuf->m_hasData = 1;
            stock::GxPrimVertexPtr_00681B00(vertexBuf, GxVBF_PNC);
            CGxBuf* indexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, sizeof(uint16_t), group->m_indicesCount);
            memcpy([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, indexBuf); }(stock::g_theGxDevicePtr), group->m_indices, sizeof(uint16_t) * group->m_indicesCount);
            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, indexBuf, 0); }(stock::g_theGxDevicePtr);
            indexBuf->m_hasData = 1;
            stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, indexBuf);

            if (group->m_unkLoadedFlag & 0x4) {
                GxRsSet(GxRs_Texture0, static_cast<void*>(nullptr));
                CGxBatch batch;
                batch.m_primType = GxPrim_Triangles;
                batch.m_start = group->m_indexMin;
                batch.m_count = group->m_indexMax - group->m_indexMin + 1;
                batch.m_minIndex = group->m_vertexMin;
                batch.m_maxIndex = group->m_vertexMax;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
                continue;
            }

            for (int32_t j = 0; j < group->m_batchListCount; j++) {
                SMOBatch& smoBatch = group->m_batchList[j];
                CGxTex* gxTex = stock::TextureGetGxTex(SMOMaterial_Textures(&(mapObj->m_materialList[bind::BatchMaterial(smoBatch, mapObj)]))[0], 0, nullptr);

                if (!gxTex) {
                    continue;
                }

                stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex);
                CGxBatch batch;
                batch.m_primType = GxPrim_Triangles;
                batch.m_start = smoBatch.m_indexStart;
                batch.m_count = smoBatch.m_indexCount;
                batch.m_minIndex = smoBatch.m_vertexStart;
                batch.m_maxIndex = smoBatch.m_vertexEnd;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
            }
        }

        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
    }
}
