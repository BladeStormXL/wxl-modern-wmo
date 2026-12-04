// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderGroupCollidableFaces: the faces walked at their group's record size (MOPY or MPY2).

// baseline: gen/CMapObj_RenderGroupCollidableFaces.gen.cpp 0xf394a5aaf008e890

#include "gen/Types.gen.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CGxDevice_BufStream = reinterpret_cast<CGxBuf *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufStream);
            inline const auto GxPrimVertexPtr_00681B00 = reinterpret_cast<void(__cdecl*)(CGxBuf *, EGxVertexBufferFormat)>(::wxl::offsets::GxPrimVertexPtr);
            inline const auto CGxDevice_PrimIndexPtr = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, CGxBuf *)>(::wxl::offsets::CGxDevice::PrimIndexPtr);
        }
    }

    // GxBufUnlock, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxBufUnlock(CGxBuf * buf, uint32_t size)
    {
        [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, size); }(stock::g_theGxDevicePtr);
        buf->m_hasData = 1;
    }

    // CMapObj::RenderGroupCollidableFaces (wxl::offsets::CMapObj::RenderGroupCollidableFaces, stdcall).
    void __stdcall CMapObj_RenderGroupCollidableFaces(CMapObjGroup * mapObjGroup)
    {
        CGxBuf* vertexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Vertex, 24, mapObjGroup->m_vertexListCount);
        float* vertices = reinterpret_cast<float*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, vertexBuf); }(stock::g_theGxDevicePtr));

        for (uint32_t i = 0; i < static_cast<uint32_t>(mapObjGroup->m_vertexListCount); i++) {
            vertices[0] = mapObjGroup->m_vertexList[i].x;
            vertices[1] = mapObjGroup->m_vertexList[i].y;
            vertices[2] = mapObjGroup->m_vertexList[i].z;
            vertices[3] = mapObjGroup->m_normalList[i].x;
            vertices[4] = mapObjGroup->m_normalList[i].y;
            vertices[5] = mapObjGroup->m_normalList[i].z;
            vertices += 6;
        }

        GxBufUnlock(vertexBuf, 0);
        stock::GxPrimVertexPtr_00681B00(vertexBuf, GxVBF_PN);
        CGxBuf* indexBuf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, 2, 3000);
        uint16_t* indices = reinterpret_cast<uint16_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, indexBuf); }(stock::g_theGxDevicePtr));
        SMOPoly* poly = mapObjGroup->m_polyList;
        const uint32_t size = bind::PolySize(mapObjGroup);
        uint32_t count = 0;

        for (uint32_t i = 0; i < static_cast<uint32_t>(mapObjGroup->m_polyListSize); i++, poly = bind::NextFace(poly, size)) {
            uint8_t flags = poly->m_flags;

            if (!(flags & 0x8) && (!(flags & 0x20) || (flags & 0x4))) {
                continue;
            }

            indices[0] = mapObjGroup->m_indices[i * 3];
            indices[1] = mapObjGroup->m_indices[i * 3 + 1];
            indices[2] = mapObjGroup->m_indices[i * 3 + 2];
            count += 3;
            indices += 3;

            if (count == 3000) {
                count = 0;
                GxBufUnlock(indexBuf, 0);
                stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, indexBuf);
                CGxBatch batch;
                batch.m_maxIndex = mapObjGroup->m_vertexListCount;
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
            batch.m_maxIndex = mapObjGroup->m_vertexListCount;
            batch.m_primType = GxPrim_Triangles;
            batch.m_count = count;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
        }
    }
}
