// SPDX-License-Identifier: GPL-3.0-or-later
// CMap::PrepareMapObjDefs replaced whole: the frame's walk of every map object placement. A placement inside the object
// area has its root waited for and is prepared; each of its def groups inside the area has its group read (or waited
// for inside the group area), initialised and given its doodads; the root's and each group's distance to the player
// keep their minimum. With `addToScene`, a prepared placement's loaded groups go to the scene with their occluders and a
// group not loaded yet gets a barrier; an unprepared placement always gets one. Our changes: a group drawn only at a
// level is not read while its level 1 stands in its slot (lod::bases), and a far interior group's doodads wait
// (lod::doodads).

#include "client/Types.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"
#include "native/Natives.hpp"

#include <cstddef>
#include <cstdint>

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
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace bases = ::wxl_modern_wmo::lod::bases;
        namespace doodads = ::wxl_modern_wmo::lod::doodads;

        /// The bit that marks a list's terminator in a link's next pointer.
        constexpr uintptr_t kTerminatorBit = 1;
        /// A group's file is in memory (CMapObjGroup::m_unkLoadedFlag).
        constexpr uint32_t kGroupLoaded = 0x1;
        /// The barrier's margin around what is not ready yet, in yards.
        constexpr float kBarrierMargin = 50.0f;

        bool EndOfList(const void* node)
        {
            return node == nullptr || (reinterpret_cast<uintptr_t>(node) & kTerminatorBit) != 0;
        }

        bool HasFlag(const CMapBaseObj& object, uint32_t flag)
        {
            return (static_cast<uint32_t>(object.m_flags) & flag) != 0;
        }

        bool Loaded(const CMapObjGroup& group)
        {
            return (group.m_unkLoadedFlag & kGroupLoaded) != 0;
        }

        /// Whether `box` touches `area` on every axis (a shared face counts; any NaN makes it false).
        bool InArea(const CAaBox& box, const CAaBox& area)
        {
            return area.b.x <= box.t.x && box.b.x <= area.t.x &&
                   area.b.y <= box.t.y && box.b.y <= area.t.y &&
                   area.b.z <= box.t.z && box.b.z <= area.t.z;
        }

        /// `distance` kept in `slot` when strictly smaller (a NaN on either side keeps the slot as it is).
        void KeepNearer(float& slot, float distance)
        {
            if (distance < slot)
                slot = distance;
        }

        // The client's globals the walk reads.
        int32_t StreamingMode() { return *reinterpret_cast<const int32_t*>(off::CMap::s_isStreamingMode); }
        int32_t Preload() { return *reinterpret_cast<const int32_t*>(off::CMap::bPreload); }
        auto& DefList() { return reinterpret_cast<TSHashTable_CMapObjDef_HASHKEY_NONE*>(off::CMap::mapObjDefHash)->m_fulllist; }
        const CAaBox& ObjectArea() { return *reinterpret_cast<const CAaBox*>(off::CWorld::s_objectAreaOfInterest); }
        const CAaBox& GroupArea() { return *reinterpret_cast<const CAaBox*>(off::CWorld::s_groupAreaOfInterest); }
        const C3Vector* PlayerPosition() { return reinterpret_cast<const C3Vector*>(off::World::s_currentWorldPos); }
        CBarrier* Barrier() { return reinterpret_cast<CBarrier*>(off::CWorldScene::s_barrier); }
        const CAaBox* SceneBox() { return reinterpret_cast<const CAaBox*>(off::CWorldScene::boundingBox); }

        // The client's functions, at their addresses (thiscall through __fastcall with an unused edx).
        void WaitLoad(CMapObj* root)
        {
            reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(off::CMapObj::WaitLoad)(root, nullptr);
        }

        void PrepareMapObjDef(CMapObjDef* def, CMapObj* root)
        {
            reinterpret_cast<void(__cdecl*)(CMapObjDef*, CMapObj*)>(off::CMap::PrepareMapObjDef)(def, root);
        }

        float DistanceSquared(const CAaBox* box, const C3Vector* point)
        {
            using Fn = float(__cdecl*)(const CAaBox*, const C3Vector*);
            return reinterpret_cast<Fn>(off::NTempest::DistanceSquared_7B48C0)(box, point);
        }

        void AddBarrier(const CAaBox* box)
        {
            using Fn = void(__fastcall*)(CBarrier*, void*, const CAaBox*, float);
            reinterpret_cast<Fn>(off::CBarrier::AddBarrier)(Barrier(), nullptr, box, kBarrierMargin);
        }

        void AddGroupBarrier(CMapObjDefGroup* defGroup)
        {
            using Fn = void(__fastcall*)(CBarrier*, void*, CMapObjDefGroup*, float);
            reinterpret_cast<Fn>(off::CBarrier::AddBarrierMapObjDefGroup)(Barrier(), nullptr, defGroup, kBarrierMargin);
        }

        CMapObjGroup* GetGroup(CMapObj* root, uint32_t index)
        {
            using Fn = CMapObjGroup*(__fastcall*)(CMapObj*, void*, uint32_t, int32_t);
            return reinterpret_cast<Fn>(off::CMapObj::GetGroup)(root, nullptr, index, 1);
        }

        void ReadGroup(CMapObj* root, uint32_t index)
        {
            reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::ReadGroup)(root, nullptr, index);
        }

        void WaitLoadGroup(CMapObj* root, uint32_t index)
        {
            reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::WaitLoadGroup)(root, nullptr, index);
        }

        using DefGroupFn = void(__cdecl*)(CMapObj*, CMapObjGroup*, CMapObjDef*, CMapObjDefGroup*);

        void FreeBaseObjLinksInBounds(const CAaBox* box)
        {
            reinterpret_cast<void(__cdecl*)(const CAaBox*)>(off::CMap::FreeBaseObjLinksInBounds)(box);
        }

        bool InScene(const CAaBox* box)
        {
            using Fn = uint8_t(__fastcall*)(const CAaBox*, void*, const CAaBox*);
            return reinterpret_cast<Fn>(off::CAaBox::Intersects)(SceneBox(), nullptr, box) != 0;
        }

        void AddToScene(CMapObjDef* def, CMapObjDefGroup* defGroup)
        {
            reinterpret_cast<void(__cdecl*)(CMapObjDef*, CMapObjDefGroup*)>(off::CWorldScene::AddMapObjDefGroup)(def, defGroup);
        }

        /// Each occluder of `group`, its two ends placed by the placement's matrix, handed to the world view.
        void AddOccluders(const CMapObjGroup& group, const C44Matrix& placement)
        {
            using TransformFn = void*(__cdecl*)(C3Vector*, const C3Vector*, const C44Matrix*);
            using OccluderFn = void(__cdecl*)(const C3Vector*, const C3Vector*);
            const auto transform = reinterpret_cast<TransformFn>(off::operator_mul_4C21B0);
            const auto addOccluder = reinterpret_cast<OccluderFn>(off::CWorldView::AddOccluder);
            for (const CMapObjOccluder* occluder = group.m_occluderList.m_terminator.m_next; !EndOfList(occluder);
                 occluder = occluder->m_link.m_next) {
                C3Vector start{}, end{};
                transform(&start, &occluder->m_start, &placement);
                transform(&end, &occluder->m_end, &placement);
                addOccluder(&start, &end);
            }
        }

        /// What every def group of one placement shares.
        struct Placement
        {
            CMapObjDef* def;
            CMapObj* root;
            bool mayWait;
            bool addToScene;

            /// Scene work for a group only for a prepared placement asked to add to the scene.
            bool SceneWanted() const { return addToScene && HasFlag(*def, MAPOBJ_FLAG_PREPARED); }
        };

        /// A def group drawn through a level (stand-in in place, or its level loading): nothing read, nothing written.
        void PrepareThroughLevel(const Placement& p, CMapObjDefGroup* defGroup, bases::Way way)
        {
            if (!p.SceneWanted())
                return;
            if (way == bases::Way::kWaiting)
                AddGroupBarrier(defGroup);
            else if (!HasFlag(*p.def, MAPOBJ_FLAG_DISABLED) && InScene(&defGroup->m_bbox))
                AddToScene(p.def, defGroup);
        }

        /// A def group on the client's own way: its group read, set up and placed in the scene.
        void PrepareBase(const Placement& p, CMapObjDefGroup* defGroup, bool inArea)
        {
            const uint32_t index = defGroup->m_groupNum;
            CMapObjGroup* group = GetGroup(p.root, index);
            if (inArea) {
                if (!Loaded(*group)) {
                    if (group->m_asyncObjPtr == nullptr)
                        ReadGroup(p.root, index);
                    if (p.mayWait && InArea(defGroup->m_bbox, GroupArea()))
                        WaitLoadGroup(p.root, index);
                }
                group->unused_0190 = 0.0f;
                if (Loaded(*group)) {
                    if (!HasFlag(*defGroup, MAPOBJ_FLAG_GROUP_INIT))
                        reinterpret_cast<DefGroupFn>(off::CMapObj::InitDefGroup)(p.root, group, p.def, defGroup);
                    if (!HasFlag(*defGroup, MAPOBJ_FLAG_REFS_CREATED) && !doodads::Deferred(p.root, defGroup)) {
                        reinterpret_cast<DefGroupFn>(off::CMapObj::CreateRefs)(p.root, group, p.def, defGroup);
                        FreeBaseObjLinksInBounds(&defGroup->m_bbox);
                    }
                }
            }
            KeepNearer(group->m_distToCamera, DistanceSquared(&defGroup->m_bbox, PlayerPosition()));
            if (!p.SceneWanted())
                return;
            if (!Loaded(*group)) {
                AddGroupBarrier(defGroup);
                return;
            }
            if (HasFlag(*p.def, MAPOBJ_FLAG_DISABLED))
                return;
            if (InScene(&defGroup->m_bbox))
                AddToScene(p.def, defGroup);
            AddOccluders(*group, p.def->m_mat);
        }

        void PrepareDefGroup(const Placement& p, CMapObjDefGroup* defGroup)
        {
            const bool inArea = InArea(defGroup->m_bbox, ObjectArea());
            const bases::Way way = inArea ? bases::Prepare(p.root, defGroup->m_groupNum, defGroup->m_bbox) : bases::Way::kBase;
            if (way == bases::Way::kBase)
                PrepareBase(p, defGroup, inArea);
            else
                PrepareThroughLevel(p, defGroup, way);
        }

        void PreparePlacement(CMapObjDef* def, bool mayWait, bool addToScene)
        {
            CMapObj* root = def->m_owner;
            if (InArea(def->m_bbox, ObjectArea())) {
                if (mayWait && root->m_isGroupLoaded == 0)
                    WaitLoad(root);
                if (!HasFlag(*def, MAPOBJ_FLAG_PREPARED) && root->m_isGroupLoaded != 0)
                    PrepareMapObjDef(def, root);
            }
            KeepNearer(root->m_distToCamera, DistanceSquared(&def->m_bbox, PlayerPosition()));

            const Placement p{def, root, mayWait, addToScene};
            auto& links = def->m_mapObjDefGroupLinkList;
            for (CMapBaseObjLink* link = links.m_terminator.m_next; !EndOfList(link);) {
                PrepareDefGroup(p, static_cast<CMapObjDefGroup*>(link->m_owner));
                link = reinterpret_cast<const TSLink_CMapBaseObjLink*>(reinterpret_cast<const uint8_t*>(link) + links.m_linkoffset)->m_next;
            }

            if (!HasFlag(*def, MAPOBJ_FLAG_PREPARED))
                AddBarrier(&def->m_bbox);
        }
    }

    void __cdecl CMap_PrepareMapObjDefs(uint32_t addToScene)
    {
        if (bases::Active())
            bases::Plan();
        doodads::BeginFrame();
        const bool mayWait = StreamingMode() == 0 && Preload() == 0;

        auto& defs = DefList();
        for (CMapObjDef* def = defs.m_terminator.m_next; !EndOfList(def);) {
            PreparePlacement(def, mayWait, addToScene != 0);
            def = reinterpret_cast<const TSLink_CMapObjDef*>(reinterpret_cast<const uint8_t*>(def) + defs.m_linkoffset)->m_next;
        }
    }
}
