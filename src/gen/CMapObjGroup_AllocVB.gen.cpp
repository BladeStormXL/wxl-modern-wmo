// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::AllocVB. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/VBBList.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto VBBList_AllocVBB = reinterpret_cast<void(__fastcall*)(VBBList*, void*, VBBList_Block **, uint32_t, uint32_t)>(::wxl::offsets::VBBList::AllocVBB);
            inline const auto GxVertexSize = reinterpret_cast<uint32_t(__cdecl*)(EGxVertexBufferFormat)>(::wxl::offsets::GxVertexSize);
            inline auto& CMapObjGroup_vertexVBList = *reinterpret_cast<VBBList*>(::wxl::offsets::CMapObjGroup::vertexVBList);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
            inline auto& CMapObjGroup_indexVBList = *reinterpret_cast<VBBList*>(::wxl::offsets::CMapObjGroup::indexVBList);
        }
    }

    // CMapObjGroup::AllocVB, Wow.exe 0x007CBCB0 (thiscall).
    void __fastcall CMapObjGroup_AllocVB(CMapObjGroup* self, void* /* edx */)
    {
        if (!self->m_vertsBlock) {
            uint32_t vertexSize = (self->m_unkLoadedFlag & 0x8) ? sizeof(CGxVertexPNC2T2) : sizeof(CGxVertexPNCT);
            stock::VBBList_AllocVBB(&(stock::CMapObjGroup_vertexVBList), nullptr, &self->m_vertsBlock, vertexSize, self->m_vertexListCount);
        }

        if (!stock::CShaderEffect_s_enableShaders && (self->m_parent->m_header->m_flags & 0x2) && self->m_colorVertexList && self->m_transparencyBatchesCount && !self->m_transparencyVertsBlock) {
            uint32_t count = self->m_batchList[self->m_transparencyBatchesCount - 1].m_vertexEnd + 1;
            stock::VBBList_AllocVBB(&(stock::CMapObjGroup_vertexVBList), nullptr, &self->m_transparencyVertsBlock, stock::GxVertexSize(GxVBF_PNCT), count);
        }

        if (!self->m_indicesBlock) {
            stock::VBBList_AllocVBB(&(stock::CMapObjGroup_indexVBList), nullptr, &self->m_indicesBlock, sizeof(uint16_t), self->m_indicesCount);
        }
    }
}
