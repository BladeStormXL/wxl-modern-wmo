// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::RenderGroupColorTex: a batch's material by its wide id where a newer file keeps it there.

// baseline: gen/CMapObj_RenderGroupColorTex.gen.cpp 0x86688b825abbc782

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "bind/Batches.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/free/G.hpp"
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
            inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
            inline const auto GxPrimVertexPtr_00682400 = reinterpret_cast<void(__cdecl*)(uint32_t, const C3Vector *, uint32_t, const C3Vector *, uint32_t, const CImVector *, uint32_t, const C2Vector *, uint32_t, const C2Vector *, uint32_t)>(::wxl::offsets::GxPrimVertexPtr_682400);
            inline const auto GxPrimIndexPtr = reinterpret_cast<void(__cdecl*)(uint32_t, const uint16_t *)>(::wxl::offsets::GxPrimIndexPtr);
            inline const auto CMapObj_CullBatch = reinterpret_cast<bool(__cdecl*)(SMOBatch *)>(::wxl::offsets::CMapObj::CullBatch);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto GxTexSetWrap = reinterpret_cast<void(__cdecl*)(CGxTex *, EGxTexWrapMode, EGxTexWrapMode)>(::wxl::offsets::GxTexSetWrap);
            inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
            inline auto& CMap_s_enableTriangleStrips = *reinterpret_cast<bool*>(::wxl::offsets::CMap::s_enableTriangleStrips);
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

    // CMapObj::RenderGroupColorTex (wxl::offsets::CMapObj::RenderGroupColorTex, thiscall).
    void __fastcall CMapObj_RenderGroupColorTex(CMapObj* self, void* /* edx */, CMapObjGroup * group, uint32_t index)
    {
        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        GxRsSet(GxRs_Lighting, 0);
        stock::GxPrimVertexPtr_00682400(group->m_vertexListCount, group->m_vertexList, 12, nullptr, 0, nullptr, 0, group->m_textureVertexList, 8, nullptr, 0);

        if (group->m_stripIndices && stock::CMap_s_enableTriangleStrips) {
            stock::GxPrimIndexPtr(group->m_stripIndexCount, group->m_stripIndices);
        } else {
            stock::GxPrimIndexPtr(group->m_indicesCount, group->m_indices);
        }

        SMOBatch* batch = group->m_batchList;

        for (uint32_t i = 0; i < static_cast<uint32_t>(group->m_batchListCount); i++, batch++) {
            if (!index) {
                batch->m_flags &= 0xF;
            }

            if ((batch->m_flags & 0xF0) || stock::CMapObj_CullBatch(batch)) {
                continue;
            }

            batch->m_flags |= 0xF0;
            SMOMaterial& material = self->m_materialList[bind::BatchMaterial(*batch, self)];
            CGxTex* gxTex = stock::TextureGetGxTex(SMOMaterial_Textures(&(material))[0], 1, nullptr);
            stock::GxTexSetWrap(gxTex, static_cast<EGxTexWrapMode>((material.m_flags & 0x40) == 0), static_cast<EGxTexWrapMode>((material.m_flags & 0x80) == 0));
            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex);
            CGxBatch draw;
            draw.m_primType = GxPrim_Triangles;
            draw.m_start = batch->m_indexStart;
            draw.m_count = batch->m_indexCount;
            draw.m_minIndex = batch->m_vertexStart;
            draw.m_maxIndex = batch->m_vertexEnd;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &draw, 1); }(stock::g_theGxDevicePtr);
        }

        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
    }
}
