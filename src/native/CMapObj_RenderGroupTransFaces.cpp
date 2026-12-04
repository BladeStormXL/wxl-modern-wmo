// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderGroupTransFaces: the faces walked at their group's record size (MOPY or MPY2).

// baseline: gen/CMapObj_RenderGroupTransFaces.gen.cpp 0x20324736bd2f6dd7

#include "gen/Types.gen.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
            inline const auto CMapObj_SetRenderModeLight = reinterpret_cast<void(__cdecl*)()>(::wxl::offsets::CMapObj::SetRenderModeLight);
            inline const auto CGxDevice_BufStream = reinterpret_cast<CGxBuf *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufStream);
            inline const auto GxPrimVertexPtr_00681B00 = reinterpret_cast<void(__cdecl*)(CGxBuf *, EGxVertexBufferFormat)>(::wxl::offsets::GxPrimVertexPtr);
            inline const auto CGxDevice_PrimIndexPtr = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, CGxBuf *)>(::wxl::offsets::CGxDevice::PrimIndexPtr);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
        }
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    static void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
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

    // GxBufUnlock, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxBufUnlock(CGxBuf * buf, uint32_t size)
    {
        [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, size); }(stock::g_theGxDevicePtr);
        buf->m_hasData = 1;
    }

    // CMapObj::RenderGroupTransFaces (wxl::offsets::CMapObj::RenderGroupTransFaces, thiscall).
    void __fastcall CMapObj_RenderGroupTransFaces(CMapObj* self, void* /* edx */, CMapObjGroup * group, uint32_t index)
    {
        if (index || !group->m_transparencyBatchesCount) {
            return;
        }

        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        GxRsSet(GxRs_BlendingMode, 0);
        GxRsSet(GxRs_MatDiffuse, static_cast<int32_t>(0xFF7F7F7F));
        GxRsSet(GxRs_Fog, 0);
        stock::CMapObj_SetRenderModeLight();
        GxRsSet(GxRs_VertexShader, 0);
        GxRsSet(GxRs_PixelShader, 0);
        CGxBuf* vertexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Vertex, 28, group->m_vertexListCount);
        float* vertices = reinterpret_cast<float*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, vertexBuf); }(stock::g_theGxDevicePtr));
        CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
        color.a = 0xFF;

        for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_vertexListCount); i++) {
            vertices[0] = group->m_vertexList[i].x;
            vertices[1] = group->m_vertexList[i].y;
            vertices[2] = group->m_vertexList[i].z;
            vertices[3] = group->m_normalList[i].x;
            vertices[4] = group->m_normalList[i].y;
            vertices[5] = group->m_normalList[i].z;
            color.b = group->m_colorVertexList[i].a;
            color.g = color.b;
            color.r = color.b;
            *reinterpret_cast<CImVector*>(&vertices[6]) = color;
            vertices += 7;
        }

        GxBufUnlock(vertexBuf, 0);
        stock::GxPrimVertexPtr_00681B00(vertexBuf, GxVBF_PNC);
        CGxBuf* indexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, 2, 3000);
        uint16_t* indices = reinterpret_cast<uint16_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, indexBuf); }(stock::g_theGxDevicePtr));
        SMOPoly* poly = group->m_polyList;
        const uint32_t size = bind::PolySize(group);
        uint32_t count = 0;

        for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_polyListSize); i++, poly = bind::NextFace(poly, size)) {
            if (!(poly->m_flags & 0x1) || !(poly->m_flags & 0x24)) {
                continue;
            }

            indices[0] = group->m_indices[i * 3];
            indices[1] = group->m_indices[i * 3 + 1];
            indices[2] = group->m_indices[i * 3 + 2];
            count += 3;
            indices += 3;

            if (count == 3000) {
                count = 0;
                GxBufUnlock(indexBuf, 0);
                stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, indexBuf);
                CGxBatch batch;
                batch.m_maxIndex = group->m_vertexListCount;
                batch.m_primType = GxPrim_Triangles;
                batch.m_start = 0;
                batch.m_count = 3000;
                batch.m_minIndex = 0;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
                indexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, 2, 3000);
                indices = reinterpret_cast<uint16_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, indexBuf); }(stock::g_theGxDevicePtr));
            }
        }

        GxBufUnlock(indexBuf, 0);

        if (count) {
            stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, indexBuf);
            CGxBatch batch;
            batch.m_start = 0;
            batch.m_minIndex = 0;
            batch.m_maxIndex = group->m_vertexListCount;
            batch.m_primType = GxPrim_Triangles;
            batch.m_count = count;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
        }

        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
    }
}
