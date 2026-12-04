// SPDX-License-Identifier: GPL-3.0-or-later
// CMap::PrepareMapObjDefs: a group whose every placement is drawn at a level (LodBases) is not read; its slot holds
// its level-1 group, which the walk adds to the scene as the client adds a loaded group.

// baseline: gen/CMap_PrepareMapObjDefs.gen.cpp 0x776a666d00e22275

#include "gen/Types.gen.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CAaBox.hpp"
#include "wxl/offsets/CBarrier.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/CWorldView.hpp"
#include "wxl/offsets/NTempest.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_wmo::native
{
    using namespace gen;

    namespace
    {
        namespace stock
        {
            inline const auto CMapObj_WaitLoad = reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(::wxl::offsets::CMapObj::WaitLoad);
            inline const auto CMap_PrepareMapObjDef = reinterpret_cast<void(__cdecl*)(CMapObjDef *, CMapObj *)>(::wxl::offsets::CMap::PrepareMapObjDef);
            inline const auto NTempest_DistanceSquared = reinterpret_cast<float(__cdecl*)(const CAaBox &, const C3Vector &)>(::wxl::offsets::NTempest::DistanceSquared_7B48C0);
            inline const auto CMapObj_GetGroup = reinterpret_cast<CMapObjGroup *(__fastcall*)(CMapObj*, void*, int32_t, int32_t)>(::wxl::offsets::CMapObj::GetGroup);
            inline const auto CMapObj_ReadGroup = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(::wxl::offsets::CMapObj::ReadGroup);
            inline const auto CMapObj_WaitLoadGroup = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(::wxl::offsets::CMapObj::WaitLoadGroup);
            inline const auto CMapObj_InitDefGroup = reinterpret_cast<void(__cdecl*)(CMapObj *, CMapObjGroup *, CMapObjDef *, CMapObjDefGroup *)>(::wxl::offsets::CMapObj::InitDefGroup);
            inline const auto CMapObj_CreateRefs = reinterpret_cast<void(__cdecl*)(CMapObj *, CMapObjGroup *, CMapObjDef *, CMapObjDefGroup *)>(::wxl::offsets::CMapObj::CreateRefs);
            inline const auto CMap_FreeBaseObjLinksInBounds = reinterpret_cast<void(__cdecl*)(CAaBox *)>(::wxl::offsets::CMap::FreeBaseObjLinksInBounds);
            inline const auto CBarrier_AddBarrierMapObjDefGroup = reinterpret_cast<void(__fastcall*)(CBarrier*, void*, CMapObjDefGroup *, float)>(::wxl::offsets::CBarrier::AddBarrierMapObjDefGroup);
            inline const auto CAaBox_Intersects = reinterpret_cast<bool(__fastcall*)(CAaBox*, void*, const CAaBox &)>(::wxl::offsets::CAaBox::Intersects);
            inline const auto CWorldScene_AddMapObjDefGroup = reinterpret_cast<void(__cdecl*)(CMapObjDef *, CMapObjDefGroup *)>(::wxl::offsets::CWorldScene::AddMapObjDefGroup);
            inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
            inline const auto CWorldView_AddOccluder = reinterpret_cast<void(__cdecl*)(const C3Vector &, const C3Vector &)>(::wxl::offsets::CWorldView::AddOccluder);
            inline const auto CBarrier_AddBarrier = reinterpret_cast<void(__fastcall*)(CBarrier*, void*, const CAaBox &, float)>(::wxl::offsets::CBarrier::AddBarrier);
            inline auto& CMap_s_isStreamingMode = *reinterpret_cast<int32_t*>(::wxl::offsets::CMap::s_isStreamingMode);
            inline auto& CMap_bPreload = *reinterpret_cast<int32_t*>(::wxl::offsets::CMap::bPreload);
            inline auto& CMap_mapObjDefHash = *reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(::wxl::offsets::CMap::mapObjDefHash);
            inline auto& CWorld_s_objectAreaOfInterest = *reinterpret_cast<CAaBox*>(::wxl::offsets::CWorld::s_objectAreaOfInterest);
            inline auto& World_s_currentWorldPos = *reinterpret_cast<C3Vector*>(::wxl::offsets::World::s_currentWorldPos);
            inline auto& CWorld_s_groupAreaOfInterest = *reinterpret_cast<CAaBox*>(::wxl::offsets::CWorld::s_groupAreaOfInterest);
            inline auto& CWorldScene_s_barrier = *reinterpret_cast<CBarrier*>(::wxl::offsets::CWorldScene::s_barrier);
            inline auto& CWorldScene_boundingBox = *reinterpret_cast<CAaBox*>(::wxl::offsets::CWorldScene::boundingBox);
        }
    }

    // TSLink<CMapBaseObjLink>::Next, inlined in Wow.exe: a function of its own here.
    static CMapBaseObjLink * __cdecl TSLink_CMapBaseObjLink_Next(TSLink_CMapBaseObjLink* self)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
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

    // TSList<CMapBaseObjLink, TSGetExplicitLink<CMapBaseObjLink>>::Next, inlined in Wow.exe: a function of its own here.
    static CMapBaseObjLink * __cdecl TSList_CMapBaseObjLink_TSGetExplicitLink_Next(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink* self, CMapBaseObjLink * ptr)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapBaseObjLink;
        return TSLink_CMapBaseObjLink_Next(TSList_CMapBaseObjLink_TSGetExplicitLink_Link(self, ptr));
    }

    // TSLink<CMapObjOccluder>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjOccluder * __cdecl TSLink_CMapObjOccluder_Next(TSLink_CMapObjOccluder* self)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSGetExplicitLink<CMapObjOccluder>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjOccluder * __cdecl TSGetExplicitLink_CMapObjOccluder_Link(CMapObjOccluder * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        return reinterpret_cast<TSLink_CMapObjOccluder*>(reinterpret_cast<uint8_t*>(nodeptr) + linkoffset);
    }

    // TSList<CMapObjOccluder, TSGetExplicitLink<CMapObjOccluder>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjOccluder * __cdecl TSList_CMapObjOccluder_TSGetExplicitLink_Link(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder* self, CMapObjOccluder * ptr)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjOccluder;
        return ptr ? TSGetExplicitLink_CMapObjOccluder_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CMapObjOccluder, TSGetExplicitLink<CMapObjOccluder>>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjOccluder * __cdecl TSList_CMapObjOccluder_TSGetExplicitLink_Next(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder* self, CMapObjOccluder * ptr)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjOccluder;
        return TSLink_CMapObjOccluder_Next(TSList_CMapObjOccluder_TSGetExplicitLink_Link(self, ptr));
    }

    // TSLink<CMapObjDef>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSLink_CMapObjDef_Next(TSLink_CMapObjDef* self)
    {
        using T [[maybe_unused]] = CMapObjDef;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Head(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return TSLink_CMapObjDef_Next(&(self->m_terminator));
    }

    // TSList<CMapBaseObjLink, TSGetExplicitLink<CMapBaseObjLink>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapBaseObjLink * __cdecl TSList_CMapBaseObjLink_TSGetExplicitLink_Head(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink* self)
    {
        using T [[maybe_unused]] = CMapBaseObjLink;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapBaseObjLink;
        return TSLink_CMapBaseObjLink_Next(&(self->m_terminator));
    }

    // TSList<CMapObjOccluder, TSGetExplicitLink<CMapObjOccluder>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapObjOccluder * __cdecl TSList_CMapObjOccluder_TSGetExplicitLink_Head(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder* self)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjOccluder;
        return TSLink_CMapObjOccluder_Next(&(self->m_terminator));
    }

    // TSGetExplicitLink<CMapObjDef>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjDef * __cdecl TSGetExplicitLink_CMapObjDef_Link(CMapObjDef * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObjDef;
        return reinterpret_cast<TSLink_CMapObjDef*>(reinterpret_cast<uint8_t*>(nodeptr) + linkoffset);
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Link(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self, CMapObjDef * ptr)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return ptr ? TSGetExplicitLink_CMapObjDef_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Next(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self, CMapObjDef * ptr)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return TSLink_CMapObjDef_Next(TSList_CMapObjDef_TSGetExplicitLink_Link(self, ptr));
    }

    // TSHashTable<CMapObjDef, HASHKEY_NONE>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSHashTable_CMapObjDef_HASHKEY_NONE_Next(TSHashTable_CMapObjDef_HASHKEY_NONE* self, CMapObjDef * ptr)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TKey [[maybe_unused]] = HASHKEY_NONE;
        return TSList_CMapObjDef_TSGetExplicitLink_Next(&(self->m_fulllist), ptr);
    }

    // CMap::PrepareMapObjDefs (wxl::offsets::CMap::PrepareMapObjDefs, cdecl).
    void __cdecl CMap_PrepareMapObjDefs(bool addToScene)
    {
        namespace bases = ::wxl_modern_wmo::lod::bases;
        if (bases::Active()) {
            bases::Plan();
        }
        ::wxl_modern_wmo::lod::doodads::BeginFrame();

        int32_t waitLoad = 1;

        if (stock::CMap_s_isStreamingMode || stock::CMap_bPreload) {
            waitLoad = 0;
        }

        CMapObjDef* mapObjDef = TSList_CMapObjDef_TSGetExplicitLink_Head(&(stock::CMap_mapObjDefHash.m_fulllist));

        while (mapObjDef) {
            CMapObj* mapObj = mapObjDef->m_owner;
            CAaBox& defBox = mapObjDef->m_bbox;

            if (stock::CWorld_s_objectAreaOfInterest.b.x <= defBox.t.x && stock::CWorld_s_objectAreaOfInterest.b.y <= defBox.t.y && stock::CWorld_s_objectAreaOfInterest.b.z <= defBox.t.z && stock::CWorld_s_objectAreaOfInterest.t.x >= defBox.b.x && stock::CWorld_s_objectAreaOfInterest.t.y >= defBox.b.y && stock::CWorld_s_objectAreaOfInterest.t.z >= defBox.b.z) {
                if (waitLoad && !mapObj->m_isGroupLoaded) {
                    stock::CMapObj_WaitLoad(mapObj, nullptr);
                }

                if (!(mapObjDef->m_flags & MAPOBJ_FLAG_PREPARED) && mapObj->m_isGroupLoaded) {
                    stock::CMap_PrepareMapObjDef(mapObjDef, mapObj);
                }
            }

            float dist = stock::NTempest_DistanceSquared(defBox, stock::World_s_currentWorldPos);

            if (dist < mapObj->m_distToCamera) {
                mapObj->m_distToCamera = dist;
            }

            for (CMapBaseObjLink* link = TSList_CMapBaseObjLink_TSGetExplicitLink_Head(&(mapObjDef->m_mapObjDefGroupLinkList)); link; link = TSList_CMapBaseObjLink_TSGetExplicitLink_Next(&(mapObjDef->m_mapObjDefGroupLinkList), link)) {
                CMapObjDefGroup* defGroup = static_cast<CMapObjDefGroup*>(link->m_owner);
                CAaBox& box = defGroup->m_bbox;
                const bool inArea = stock::CWorld_s_objectAreaOfInterest.b.x <= box.t.x && stock::CWorld_s_objectAreaOfInterest.b.y <= box.t.y && stock::CWorld_s_objectAreaOfInterest.b.z <= box.t.z && stock::CWorld_s_objectAreaOfInterest.t.x >= box.b.x && stock::CWorld_s_objectAreaOfInterest.t.y >= box.b.y && stock::CWorld_s_objectAreaOfInterest.t.z >= box.b.z;
                // A group drawn only at a level: its stand-in (or nothing while its level loads), never its base read.
                const bases::Way way = inArea ? bases::Prepare(mapObj, defGroup->m_groupNum, box) : bases::Way::kBase;
                if (way != bases::Way::kBase) {
                    CMapObjGroup* standIn = way == bases::Way::kStanding ? mapObj->m_mapObjGroupArray[defGroup->m_groupNum] : nullptr;
                    if (!addToScene || !(mapObjDef->m_flags & MAPOBJ_FLAG_PREPARED)) {
                        continue;
                    }
                    if (!standIn) {
                        stock::CBarrier_AddBarrierMapObjDefGroup(&(stock::CWorldScene_s_barrier), nullptr, defGroup, 50.0f);
                        continue;
                    }
                    if (!(mapObjDef->m_flags & MAPOBJ_FLAG_DISABLED) && stock::CAaBox_Intersects((CAaBox*)(&(stock::CWorldScene_boundingBox)), nullptr, box)) {
                        stock::CWorldScene_AddMapObjDefGroup(mapObjDef, defGroup);
                    }
                    continue;
                }
                CMapObjGroup* group = stock::CMapObj_GetGroup(mapObj, nullptr, defGroup->m_groupNum, 1);

                if (stock::CWorld_s_objectAreaOfInterest.b.x <= box.t.x && stock::CWorld_s_objectAreaOfInterest.b.y <= box.t.y && stock::CWorld_s_objectAreaOfInterest.b.z <= box.t.z && stock::CWorld_s_objectAreaOfInterest.t.x >= box.b.x && stock::CWorld_s_objectAreaOfInterest.t.y >= box.b.y && stock::CWorld_s_objectAreaOfInterest.t.z >= box.b.z) {
                    if (!(group->m_unkLoadedFlag & 1)) {
                        if (!group->m_asyncObjPtr) {
                            stock::CMapObj_ReadGroup(mapObj, nullptr, defGroup->m_groupNum);
                        }

                        if (waitLoad && stock::CWorld_s_groupAreaOfInterest.b.x <= box.t.x && stock::CWorld_s_groupAreaOfInterest.b.y <= box.t.y && stock::CWorld_s_groupAreaOfInterest.b.z <= box.t.z && stock::CWorld_s_groupAreaOfInterest.t.x >= box.b.x && stock::CWorld_s_groupAreaOfInterest.t.y >= box.b.y && stock::CWorld_s_groupAreaOfInterest.t.z >= box.b.z) {
                            stock::CMapObj_WaitLoadGroup(mapObj, nullptr, defGroup->m_groupNum);
                        }
                    }

                    group->unused_0190 = 0.0f;

                    if (group->m_unkLoadedFlag & 1) {
                        if (!(defGroup->m_flags & MAPOBJ_FLAG_GROUP_INIT)) {
                            stock::CMapObj_InitDefGroup(mapObj, group, mapObjDef, defGroup);
                        }

                        if (!(defGroup->m_flags & MAPOBJ_FLAG_REFS_CREATED) && !::wxl_modern_wmo::lod::doodads::Deferred(mapObj, defGroup)) {
                            stock::CMapObj_CreateRefs(mapObj, group, mapObjDef, defGroup);
                            stock::CMap_FreeBaseObjLinksInBounds(&box);
                        }
                    }
                }

                float groupDist = stock::NTempest_DistanceSquared(box, stock::World_s_currentWorldPos);

                if (groupDist < group->m_distToCamera) {
                    group->m_distToCamera = groupDist;
                }

                if (!addToScene || !(mapObjDef->m_flags & MAPOBJ_FLAG_PREPARED)) {
                    continue;
                }

                if (!(group->m_unkLoadedFlag & 1)) {
                    stock::CBarrier_AddBarrierMapObjDefGroup(&(stock::CWorldScene_s_barrier), nullptr, defGroup, 50.0f);
                    continue;
                }

                if (mapObjDef->m_flags & MAPOBJ_FLAG_DISABLED) {
                    continue;
                }

                if (stock::CAaBox_Intersects((CAaBox*)(&(stock::CWorldScene_boundingBox)), nullptr, box)) {
                    stock::CWorldScene_AddMapObjDefGroup(mapObjDef, defGroup);
                }

                for (CMapObjOccluder* occluder = TSList_CMapObjOccluder_TSGetExplicitLink_Head(&(group->m_occluderList)); occluder; occluder = TSList_CMapObjOccluder_TSGetExplicitLink_Next(&(group->m_occluderList), occluder)) {
                    C3Vector a = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, occluder->m_start, mapObjDef->m_mat); return wxl_r; }();
                    C3Vector b = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, occluder->m_end, mapObjDef->m_mat); return wxl_r; }();
                    stock::CWorldView_AddOccluder(a, b);
                }
            }

            if (!(mapObjDef->m_flags & MAPOBJ_FLAG_PREPARED)) {
                stock::CBarrier_AddBarrier(&(stock::CWorldScene_s_barrier), nullptr, defBox, 50.0f);
            }

            mapObjDef = TSHashTable_CMapObjDef_HASHKEY_NONE_Next(&(stock::CMap_mapObjDefHash), mapObjDef);
        }
    }
}
