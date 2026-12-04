// SPDX-License-Identifier: GPL-3.0-or-later
// CMap::FreeMapObjGroup. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObjGroup_dtor = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::dtor);
            inline const auto ObjectFree = reinterpret_cast<void(__cdecl*)(uint32_t, uint32_t)>(::wxl::offsets::ObjectFree);
            inline auto& CMap_mapObjGroupHeap = *reinterpret_cast<uint32_t **>(::wxl::offsets::CMap::mapObjGroupHeap);
        }
    }

    // TSLink<CMapObjGroup>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjGroup * __cdecl TSLink_CMapObjGroup_NextLink(TSLink_CMapObjGroup* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObjGroup;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CMapObjGroup*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CMapObjGroup*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CMapObjGroup>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CMapObjGroup_Unlink(TSLink_CMapObjGroup* self)
    {
        using T [[maybe_unused]] = CMapObjGroup;
        if (self->m_prevLink) {
            TSLink_CMapObjGroup_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // CMap::FreeMapObjGroup, Wow.exe 0x007C0030 (cdecl).
    void __cdecl CMap_FreeMapObjGroup(CMapObjGroup * mapObjGroup)
    {
        TSLink_CMapObjGroup_Unlink(&(mapObjGroup->m_asyncLoadLink));
        stock::CMapObjGroup_dtor(mapObjGroup, nullptr);
        stock::ObjectFree(*stock::CMap_mapObjGroupHeap, mapObjGroup->m_objectIndex);
    }
}
