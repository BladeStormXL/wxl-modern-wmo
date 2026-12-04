// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::FillVertexVB. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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

    // C2Vector::C2Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C2Vector_ctor(C2Vector* self, float x, float y)
    {
        self->x = x;
        self->y = y;
    }

    // CMapObjGroup::FillVertexVB, Wow.exe 0x007C8560 (thiscall).
    void __fastcall CMapObjGroup_FillVertexVB(CMapObjGroup* self, void* /* edx */, CGxBuf * buf, EGxVertexBufferFormat format)
    {
        if (format == GxVBF_PNCT) {
            CGxVertexPNCT* vertex = reinterpret_cast<CGxVertexPNCT*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr));

            if (self->m_colorVertexList) {
                for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_vertexListCount); i++, vertex++) {
                    vertex->m_position = self->m_vertexList[i];
                    vertex->m_normal = self->m_normalList[i];
                    CImVector& source = self->m_colorVertexList[i];
                    CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                    if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                        color.b = source.r;
                        color.g = source.g;
                        color.r = source.b;
                        color.a = source.a;
                    } else {
                        color = source;
                    }

                    vertex->m_color = color;
                    vertex->m_texture = self->m_textureVertexList[i];
                }
            } else {
                CImVector base = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                base.a = 0xFF;

                if (self->m_parent->m_header->m_flags & 0x2) {
                    base.b = 0;
                    base.g = 0;
                    base.r = 0;
                } else {
                    base.b = 0x7F;
                    base.g = 0x7F;
                    base.r = 0x7F;
                }

                for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_vertexListCount); i++, vertex++) {
                    vertex->m_position = self->m_vertexList[i];
                    vertex->m_normal = self->m_normalList[i];
                    CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                    if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                        color.b = base.r;
                        color.g = base.g;
                        color.r = base.b;
                        color.a = 0xFF;
                    } else {
                        color = base;
                    }

                    vertex->m_color = color;
                    vertex->m_texture = self->m_textureVertexList[i];
                }
            }

            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
            buf->m_hasData = 1;
            return;
        }

        if (format != GxVBF_PNC2T2) {
            return;
        }

        CGxVertexPNC2T2* vertex = reinterpret_cast<CGxVertexPNC2T2*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr));

        if (self->m_colorVertexList) {
            for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_vertexListCount); i++, vertex++) {
                vertex->m_position = self->m_vertexList[i];
                vertex->m_normal = self->m_normalList[i];
                CImVector& source = self->m_colorVertexList[i];
                CImVector color0 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                    color0.b = source.r;
                    color0.g = source.g;
                    color0.r = source.b;
                    color0.a = source.a;
                } else {
                    color0 = source;
                }

                vertex->m_color[0] = color0;
                CImVector zero = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                *reinterpret_cast<uint32_t*>(&zero) = 0;
                CImVector& extra = self->m_colorVertexListExtra ? self->m_colorVertexListExtra[i] : zero;
                CImVector color1 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                    color1.b = extra.r;
                    color1.g = extra.g;
                    color1.r = extra.b;
                    color1.a = extra.a;
                } else {
                    color1 = extra;
                }

                vertex->m_color[1] = color1;
                vertex->m_texture[0] = self->m_textureVertexList[i];

                C2Vector noTexture = [&] { C2Vector wxl_t; C2Vector_ctor(&wxl_t, 0.0f, 0.0f); return wxl_t; }();
                C2Vector& texture1 = self->m_textureVertexList2 ? self->m_textureVertexList2[i] : noTexture;
                vertex->m_texture[1].x = texture1.x;
                vertex->m_texture[1].y = texture1.y;
            }
        } else {
            CImVector base = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
            base.a = 0xFF;

            if (self->m_parent->m_header->m_flags & 0x2) {
                base.b = 0;
                base.g = 0;
                base.r = 0;
            } else {
                base.b = 0x7F;
                base.g = 0x7F;
                base.r = 0x7F;
            }

            for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_vertexListCount); i++, vertex++) {
                vertex->m_position = self->m_vertexList[i];
                vertex->m_normal = self->m_normalList[i];
                CImVector color0 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                    color0.b = base.r;
                    color0.g = base.g;
                    color0.r = base.b;
                    color0.a = 0xFF;
                } else {
                    color0 = base;
                }

                vertex->m_color[0] = color0;
                CImVector zero = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                *reinterpret_cast<uint32_t*>(&zero) = 0;
                CImVector& extra = self->m_colorVertexListExtra ? self->m_colorVertexListExtra[i] : zero;
                CImVector color1 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();

                if (stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_colorFormat == GxCF_rgba) {
                    color1.b = extra.r;
                    color1.g = extra.g;
                    color1.r = extra.b;
                    color1.a = extra.a;
                } else {
                    color1 = extra;
                }

                vertex->m_color[1] = color1;
                vertex->m_texture[0] = self->m_textureVertexList[i];

                C2Vector noTexture = [&] { C2Vector wxl_t; C2Vector_ctor(&wxl_t, 0.0f, 0.0f); return wxl_t; }();
                C2Vector& texture1 = self->m_textureVertexList2 ? self->m_textureVertexList2[i] : noTexture;
                vertex->m_texture[1].x = texture1.x;
                vertex->m_texture[1].y = texture1.y;
            }
        }

        [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
        buf->m_hasData = 1;
    }
}
