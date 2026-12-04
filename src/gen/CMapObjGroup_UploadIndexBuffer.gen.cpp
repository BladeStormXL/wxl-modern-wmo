// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::UploadIndexBuffer. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
    }

    // CMapObjGroup::UploadIndexBuffer, Wow.exe 0x007C8B90 (thiscall).
    void __fastcall CMapObjGroup_UploadIndexBuffer(CMapObjGroup* self, void* /* edx */, CGxBuf * buf)
    {
        char* data = [&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr);
        memcpy(data, self->m_indices, sizeof(uint16_t) * self->m_indicesCount);
        [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
        buf->m_hasData = 1;
    }
}
