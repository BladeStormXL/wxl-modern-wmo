// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::FillTransparencyVB. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_Caps = reinterpret_cast<CGxCaps &(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::BSN::BSNEncodedObject_Battlenet_Presence_FieldVal_Protocol::GetEncoder);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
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

    // CMapObjGroup::FillTransparencyVB, Wow.exe 0x007C8A70 (thiscall).
    void __fastcall CMapObjGroup_FillTransparencyVB(CMapObjGroup* self, void* /* edx */, CGxBuf * buf)
    {
        uint32_t count = self->m_batchList[self->m_transparencyBatchesCount - 1].m_vertexEnd + 1;
        CGxVertexPNCT* vertex = reinterpret_cast<CGxVertexPNCT*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr));

        for (uint32_t i = 0; i < count; i++, vertex++) {
            vertex->m_position = self->m_vertexList[i];
            vertex->m_normal = self->m_normalList[i];

            CImVector gray = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
            gray.b = 0x7F;
            gray.g = 0x7F;
            gray.r = 0x7F;
            gray.a = self->m_colorVertexList[i].a;
            CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

            if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                color.b = 0x7F;
                color.g = 0x7F;
                color.r = 0x7F;
                color.a = gray.a;
            } else {
                color = gray;
            }

            vertex->m_color = color;
            vertex->m_texture = self->m_textureVertexList[i];
        }

        [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
        buf->m_hasData = 1;
    }
}
