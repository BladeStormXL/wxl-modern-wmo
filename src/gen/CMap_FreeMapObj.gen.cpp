// SPDX-License-Identifier: GPL-3.0-or-later
// CMap::FreeMapObj. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_dtor = reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(::wxl::offsets::CMapObj::dtor);
            inline const auto ObjectFree = reinterpret_cast<void(__cdecl*)(uint32_t, uint32_t)>(::wxl::offsets::ObjectFree);
            inline auto& CMap_mapObjHeap = *reinterpret_cast<uint32_t **>(::wxl::offsets::CMap::mapObjHeap);
        }
    }

    // TSLink<CMapObj>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObj * __cdecl TSLink_CMapObj_NextLink(TSLink_CMapObj* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObj;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CMapObj*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CMapObj*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CMapObj>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CMapObj_Unlink(TSLink_CMapObj* self)
    {
        using T [[maybe_unused]] = CMapObj;
        if (self->m_prevLink) {
            TSLink_CMapObj_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // CMap::FreeMapObj, Wow.exe 0x007BFF70 (cdecl).
    void __cdecl CMap_FreeMapObj(CMapObj * mapObj)
    {
        TSLink_CMapObj_Unlink(&(mapObj->m_asyncLoadLink));
        stock::CMapObj_dtor(mapObj, nullptr);
        stock::ObjectFree(*stock::CMap_mapObjHeap, mapObj->m_objectIndex);
    }
}
