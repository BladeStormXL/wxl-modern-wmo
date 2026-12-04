// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateRefs. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/TSList.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_GetDoodadSet = reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, uint32_t)>(::wxl::offsets::CMapObj::GetDoodadSet);
            inline const auto CMap_CreateDoodadDef = reinterpret_cast<CMapDoodadDef *(__cdecl*)(uint32_t, SMODoodadDef *, char *, uint32_t, C44Matrix *, uint16_t)>(::wxl::offsets::CMap::CreateDoodadDef_7BEF40);
            inline const auto CMap_AllocBaseObjLink = reinterpret_cast<CMapBaseObjLink *(__cdecl*)(CMapBaseObj *)>(::wxl::offsets::CMap::AllocBaseObjLink);
            inline const auto TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink_LinkToHead = reinterpret_cast<void(__fastcall*)(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink*, void*, CMapBaseObjLink *)>(::wxl::offsets::TSList_CMapChunkBufBlock_TSGetExplicitLink_CMapChunkBufBlock::LinkToHead);
        }
    }

    // TSGetExplicitLink<CMapBaseObjLink>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapBaseObjLink * __cdecl TSGetExplicitLink_CMapBaseObjLink_Link(CMapBaseObjLink * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        return reinterpret_cast<TSLink_CMapBaseObjLink*>(reinterpret_cast<uint8_t*>(nodeptr) + linkoffset);
    }

    // TSList<CMapBaseObjLink, TSGetExplicitLink<CMapBaseObjLink>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapBaseObjLink * __cdecl TSList_CMapBaseObjLink_TSGetExplicitLink_Link(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink* self, CMapBaseObjLink * ptr)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapBaseObjLink;
        return ptr ? TSGetExplicitLink_CMapBaseObjLink_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSLink<CMapBaseObjLink>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapBaseObjLink * __cdecl TSLink_CMapBaseObjLink_NextLink(TSLink_CMapBaseObjLink* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CMapBaseObjLink*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CMapBaseObjLink*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CMapBaseObjLink>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CMapBaseObjLink_Unlink(TSLink_CMapBaseObjLink* self)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        if (self->m_prevLink) {
            TSLink_CMapBaseObjLink_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // TSList<CMapBaseObjLink, TSGetExplicitLink<CMapBaseObjLink>>::LinkNode, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSList_CMapBaseObjLink_TSGetExplicitLink_LinkNode(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink* self, CMapBaseObjLink * ptr, uint32_t linktype, CMapBaseObjLink * existingptr)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapBaseObjLink;
        TSLink_CMapBaseObjLink* link = TSList_CMapBaseObjLink_TSGetExplicitLink_Link(self, ptr);
        TSLink_CMapBaseObjLink_Unlink(link);

        TSLink_CMapBaseObjLink* existinglink = TSList_CMapBaseObjLink_TSGetExplicitLink_Link(self, existingptr);

        if (linktype == 1) {
            link->m_prevLink = existinglink;
            link->m_next = existinglink->m_next;
            TSLink_CMapBaseObjLink_NextLink(existinglink, self->m_linkoffset)->m_prevLink = link;
            existinglink->m_next = ptr;
        } else {
            link->m_prevLink = existinglink->m_prevLink;
            link->m_next = existinglink->m_prevLink->m_next;
            existinglink->m_prevLink->m_next = ptr;
            existinglink->m_prevLink = link;
        }
    }

    // TSList<CMapBaseObjLink, TSGetExplicitLink<CMapBaseObjLink>>::LinkToTail, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSList_CMapBaseObjLink_TSGetExplicitLink_LinkToTail(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink* self, CMapBaseObjLink * ptr)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapBaseObjLink;
        TSList_CMapBaseObjLink_TSGetExplicitLink_LinkNode(self, ptr, 2, nullptr);
    }

    // CMapObj::CreateRefs, Wow.exe 0x007BF740 (cdecl).
    void __cdecl CMapObj_CreateRefs(CMapObj * mapObj, CMapObjGroup * mapObjGroup, CMapObjDef * mapObjDef, CMapObjDefGroup * mapObjDefGroup)
    {
        for (uint32_t i = 0; i < static_cast<uint32_t>(mapObjGroup->m_doodadRefListCount); i++) {
            uint16_t doodadRef = mapObjGroup->m_doodadRefList[i];
            int32_t doodadSet = stock::CMapObj_GetDoodadSet(mapObj, nullptr, doodadRef);
            int32_t overrideSet = 0;

            if (doodadSet && doodadSet != mapObjDef->m_doodadSet) {
                uint32_t j = 0;

                while (doodadSet != mapObjDef->m_doodadSetOverrides[j]) {
                    if (++j >= 3) {
                        break;
                    }
                }

                if (j >= 3) {
                    continue;
                }

                overrideSet = doodadSet;

                if (!overrideSet) {
                    continue;
                }
            }

            SMODoodadDef* doodadDef = &mapObj->m_doodadDefList[doodadRef];
            CMapDoodadDef* mapDoodadDef = stock::CMap_CreateDoodadDef(doodadRef, doodadDef, &mapObj->m_doodadNameList[doodadDef->m_flags & 0xFFFFFF], mapObjDef->m_hashval + 1, &mapObjDef->m_mat, static_cast<uint16_t>(overrideSet));
            CMapBaseObjLink* link = stock::CMap_AllocBaseObjLink(mapDoodadDef);
            link->m_ref = mapObjDefGroup;

            if (overrideSet) {
                stock::TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink_LinkToHead(&(mapObjDefGroup->m_doodadDefLinkList), nullptr, link);
            } else {
                TSList_CMapBaseObjLink_TSGetExplicitLink_LinkToTail(&(mapObjDefGroup->m_doodadDefLinkList), link);
            }

            if (!(mapObjDefGroup->m_flags & 0x2) || (mapDoodadDef->m_flags & 0x4)) {
                mapDoodadDef->m_diffuseLightScale = 1.0f;
                mapDoodadDef->m_flags = static_cast<MapObjFlag>((mapDoodadDef->m_flags & ~0x2) | 0x4);
            } else {
                mapDoodadDef->m_flags = static_cast<MapObjFlag>(mapDoodadDef->m_flags | 0x2);
            }
        }

        mapObjDefGroup->m_flags = static_cast<MapObjFlag>(mapObjDefGroup->m_flags | 0x8);
    }
}
