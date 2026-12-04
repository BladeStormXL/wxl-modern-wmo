// SPDX-License-Identifier: GPL-3.0-or-later
// CMap::CreateMapObjDefGroups. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorldMath.hpp"
#include "wxl/offsets/TSCGrowableArray.hpp"
#include "wxl/offsets/TSGrowableArray.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto TSGrowableArray_CMapObjDefGroup_SetCount = reinterpret_cast<void(__fastcall*)(TSGrowableArray_CMapObjDefGroup_ptr*, void*, uint32_t)>(::wxl::offsets::TSGrowableArray_CMapObjDefGroup::SetCount);
            inline const auto TSCGrowableArray_CMapObjDefGroup_4_BecomeDynamic = reinterpret_cast<void(__fastcall*)(TSCGrowableArray_CMapObjDefGroup_ptr_4*, void*)>(::wxl::offsets::TSCGrowableArray_CMapObjDefGroup_4::BecomeDynamic);
            inline const auto CMap_AllocMapObjDefGroup = reinterpret_cast<CMapObjDefGroup *(__cdecl*)()>(::wxl::offsets::CMap::AllocMapObjDefGroup);
            inline const auto CMap_AllocBaseObjLink = reinterpret_cast<CMapBaseObjLink *(__cdecl*)(CMapBaseObj *)>(::wxl::offsets::CMap::AllocBaseObjLink);
            inline const auto CMapObj_GetGroupBounds_007AE670 = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CAaSphere *, int32_t)>(::wxl::offsets::CMapObj::GetGroupBounds);
            inline const auto op_mul_set = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_assign);
            inline const auto CMapObj_GetGroupBounds_007AE720 = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CAaBox *, int32_t)>(::wxl::offsets::CMapObj::GetGroupBounds_7AE720);
            inline const auto CWorldMath_TransformAABox = reinterpret_cast<void(__cdecl*)(C44Matrix &, CAaBox &, CAaBox &)>(::wxl::offsets::CWorldMath::TransformAABox_7F9430);
            inline const auto CMapObj_GetGroupFlags = reinterpret_cast<uint32_t(__fastcall*)(CMapObj*, void*, int32_t)>(::wxl::offsets::CMapObj::GetGroupFlags);
        }
    }

    // TSCGrowableArray<CMapObjDefGroup *, 4>::SetCount, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSCGrowableArray_CMapObjDefGroup_4_SetCount(TSCGrowableArray_CMapObjDefGroup_ptr_4* self, uint32_t count)
    {
        using T [[maybe_unused]] = CMapObjDefGroup *;
        [[maybe_unused]] constexpr auto N = 4;
        if (self->m_count == 0xFFFFFFFF) {
            stock::TSGrowableArray_CMapObjDefGroup_SetCount(&(self->m_dynamic), nullptr, count);
        } else if (count <= N) {
            self->m_count = count;
        } else {
            stock::TSCGrowableArray_CMapObjDefGroup_4_BecomeDynamic(self, nullptr);
            stock::TSGrowableArray_CMapObjDefGroup_SetCount(&(self->m_dynamic), nullptr, count);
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

    // TSCGrowableArray<CMapObjDefGroup *, 4>::operator[], inlined in Wow.exe: a function of its own here.
    static CMapObjDefGroup *& __cdecl TSCGrowableArray_CMapObjDefGroup_4_operator(TSCGrowableArray_CMapObjDefGroup_ptr_4* self, uint32_t index)
    {
        using T [[maybe_unused]] = CMapObjDefGroup *;
        [[maybe_unused]] constexpr auto N = 4;
        if (self->m_count == 0xFFFFFFFF) {
            return self->m_dynamic.m_data[index];
        }

        return self->m_inline[index];
    }

    // CMap::CreateMapObjDefGroups, Wow.exe 0x007BDE50 (cdecl).
    void __cdecl CMap_CreateMapObjDefGroups(CMapObj * mapObj, CMapObjDef * mapObjDef)
    {
        TSCGrowableArray_CMapObjDefGroup_4_SetCount(&(mapObjDef->m_defGroups), mapObj->m_groupInfoCount);

        for (int32_t i = 0; i < mapObj->m_groupInfoCount; i++) {
            CMapObjDefGroup* group = stock::CMap_AllocMapObjDefGroup();
            CMapBaseObjLink* link = stock::CMap_AllocBaseObjLink(group);
            link->m_ref = mapObjDef;
            TSList_CMapBaseObjLink_TSGetExplicitLink_LinkToTail(&(mapObjDef->m_mapObjDefGroupLinkList), link);
            TSCGrowableArray_CMapObjDefGroup_4_operator(&(mapObjDef->m_defGroups), i) = group;

            CAaBox box;
            stock::CMapObj_GetGroupBounds_007AE670(mapObj, nullptr, &group->m_sphere, i);
            [&] { C3Vector wxl_r; stock::op_mul_set(&wxl_r, group->m_sphere.c, mapObjDef->m_mat); return wxl_r; }();
            stock::CMapObj_GetGroupBounds_007AE720(mapObj, nullptr, &box, i);
            stock::CWorldMath_TransformAABox(mapObjDef->m_mat, box, group->m_bbox);

            group->m_groupNum = i;
            group->m_ambientColor = mapObjDef->m_argbColor;
            group->m_flags = static_cast<MapObjFlag>(0);
            group->m_flags = static_cast<MapObjFlag>(group->m_flags | ((stock::CMapObj_GetGroupFlags(mapObj, nullptr, i) & 0x48) ? MAPOBJ_FLAG_EXTERIOR : MAPOBJ_FLAG_INTERIOR));
        }
    }
}
