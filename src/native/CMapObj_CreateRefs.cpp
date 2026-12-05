// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateRefs replaced whole: a group's doodads placed for one placement of its root. Each MODR reference in
// the default set, the placement's set or one of its extra sets is made by the client, linked to the placement's
// group and marked interior or exterior; the group is then marked done. A newer root names its doodads by MODI (a
// missing id, file or an M3 model skipped and counted) and has its interior doodads relit; an interior group may be
// made over several frames within a budget (lod::doodads).

#include "client/Types.hpp"
#include "bind/Counts.hpp"
#include "bind/DoodadLight.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "lod/Doodads.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"

#include <cctype>
#include <cstdint>
#include <cstring>

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/TSList.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        using LinkList = TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink;

        /// MODD's name index: the low 24 bits of its flags.
        constexpr uint32_t kNameIndexMask = 0xFFFFFF;

        /// The bit that marks a list's terminator in a link's next pointer.
        constexpr uintptr_t kTerminatorBit = 1;

        uint32_t g_toldNoReader = 0, g_toldAbsent = 0;

        int32_t GetDoodadSet(CMapObj* root, uint32_t ref)
        {
            return reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::GetDoodadSet)(root, nullptr, ref);
        }

        CMapDoodadDef* CreateDoodadDef(uint32_t ref, SMODoodadDef* record, const char* name, uint32_t key, C44Matrix* placement,
                                       uint16_t extraSet)
        {
            using Fn = CMapDoodadDef*(__cdecl*)(uint32_t, SMODoodadDef*, const char*, uint32_t, C44Matrix*, uint32_t);
            return reinterpret_cast<Fn>(off::CMap::CreateDoodadDef_7BEF40)(ref, record, name, key, placement, extraSet);
        }

        CMapBaseObjLink* AllocBaseObjLink(CMapDoodadDef* doodad)
        {
            return reinterpret_cast<CMapBaseObjLink*(__cdecl*)(CMapDoodadDef*)>(off::CMap::AllocBaseObjLink)(doodad);
        }

        void LinkToHead(LinkList* list, CMapBaseObjLink* link)
        {
            using Fn = void(__fastcall*)(LinkList*, void*, CMapBaseObjLink*);
            reinterpret_cast<Fn>(off::TSList_CMapChunkBufBlock_TSGetExplicitLink_CMapChunkBufBlock::LinkToHead)(list, nullptr, link);
        }

        /// A node's list link, `offset` bytes from its start.
        TSLink_CMapBaseObjLink* LinkOf(CMapBaseObjLink* node, ptrdiff_t offset)
        {
            return reinterpret_cast<TSLink_CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(node) + offset);
        }

        /// The link after `link`: the terminator itself when its next pointer carries the terminator bit, else the
        /// next node's link.
        TSLink_CMapBaseObjLink* NextLinkOf(const TSLink_CMapBaseObjLink* link, ptrdiff_t offset)
        {
            const auto next = reinterpret_cast<uintptr_t>(link->m_next);
            if (next & kTerminatorBit)
                return reinterpret_cast<TSLink_CMapBaseObjLink*>(next & ~kTerminatorBit);
            return LinkOf(link->m_next, offset);
        }

        /// `node` made the list's last: first taken out of the list it is in (its neighbours joined, its link
        /// cleared), then put between the last node and the terminator.
        void AppendToList(LinkList& list, CMapBaseObjLink* node)
        {
            TSLink_CMapBaseObjLink* link = LinkOf(node, list.m_linkoffset);
            if (link->m_prevLink) {
                NextLinkOf(link, list.m_linkoffset)->m_prevLink = link->m_prevLink;
                link->m_prevLink->m_next = link->m_next;
                link->m_prevLink = nullptr;
                link->m_next = nullptr;
            }
            TSLink_CMapBaseObjLink* last = list.m_terminator.m_prevLink;
            link->m_prevLink = last;
            link->m_next = last->m_next;
            last->m_next = node;
            list.m_terminator.m_prevLink = link;
        }

        uint32_t FlagsOf(const CMapBaseObj* object)
        {
            uint32_t flags;
            std::memcpy(&flags, &object->m_flags, sizeof flags);
            return flags;
        }

        void SetFlags(CMapBaseObj* object, uint32_t flags) { std::memcpy(&object->m_flags, &flags, sizeof flags); }

        /// Whether the placement takes reference `ref`, and with which extra set (0: none). The default set and the
        /// placement's own take it without; one of its three extra sets takes it with that set; any other does not.
        bool SetFor(CMapObj* root, const CMapObjDef* def, uint16_t ref, uint16_t& extraSet)
        {
            const int32_t set = GetDoodadSet(root, ref);
            extraSet = 0;
            if (set == 0 || set == def->m_doodadSet)
                return true;
            for (size_t k = 0; k < sizeof def->m_doodadSetOverrides / sizeof def->m_doodadSetOverrides[0]; ++k) {
                const uint16_t extra = def->m_doodadSetOverrides[k];
                if (static_cast<int32_t>(extra) == set) {
                    extraSet = extra;
                    return true;
                }
            }
            return false;
        }

        bool IsM3(const char* name)
        {
            const size_t n = std::strlen(name);
            return n > 3 && name[n - 3] == '.' && std::tolower(static_cast<unsigned char>(name[n - 2])) == 'm' && name[n - 1] == '3';
        }

        /// A newer root's doodad name by MODI in `out`; null when the doodad is skipped (no id, an M3 model, a file the
        /// archives lack), each counted, the first ones logged.
        const char* NameById(const bind::RootSide& side, uint32_t index, char (&out)[bind::kNameSize])
        {
            bind::Counts& counts = bind::GetCounts();
            const uint32_t id = index < side.doodadIdCount ? side.doodadIdList[index] : 0;
            if (!id) {
                ++counts.doodadsUnnamed;
                return nullptr;
            }
            if (!bind::NameOf(id, "m2", out))
                ++counts.unnamed;
            if (IsM3(out)) {
                ++counts.doodadsNoReader;
                if (bind::LogFew(g_toldNoReader))
                    wxl::Log::Info("doodad {} is an M3 model, which the client has no reader for: skipped", out);
                return nullptr;
            }
            bool firstMiss = false;
            if (!bind::FileThere(out, firstMiss)) {
                ++counts.doodadsAbsent;
                if (firstMiss && bind::LogFew(g_toldAbsent))
                    wxl::Log::Warn("doodad {} ({}) is not in the archives: skipped", out, id);
                return nullptr;
            }
            ++counts.doodadsPlaced;
            return out;
        }

        /// The doodad marked exterior (light scale 1) when its group is exterior or another placement made it so,
        /// interior otherwise.
        void MarkSide(CMapDoodadDef* doodad, const CMapObjDefGroup* defGroup)
        {
            const uint32_t flags = FlagsOf(doodad);
            if (!(FlagsOf(defGroup) & MAPOBJ_FLAG_INTERIOR) || (flags & MAPOBJ_FLAG_EXTERIOR)) {
                doodad->m_diffuseLightScale = 1.0f;
                SetFlags(doodad, (flags & ~static_cast<uint32_t>(MAPOBJ_FLAG_INTERIOR)) | MAPOBJ_FLAG_EXTERIOR);
            } else {
                SetFlags(doodad, flags | MAPOBJ_FLAG_INTERIOR);
            }
        }
    }

    // CMapObj::CreateRefs (wxl::offsets::CMapObj::CreateRefs, cdecl).
    void __cdecl CMapObj_CreateRefs(CMapObj* mapObj, CMapObjGroup* mapObjGroup, CMapObjDef* mapObjDef, CMapObjDefGroup* mapObjDefGroup)
    {
        const bind::RootSide* side = bind::SideOf(mapObj);
        const bool byId = side && side->doodadIds;
        const uint32_t start = lod::doodads::Resume(mapObj, mapObjDefGroup);
        const uint32_t allowance = lod::doodads::Allowance(mapObj, mapObjDefGroup);
        const uint32_t refs = mapObjGroup->m_doodadRefListCount > 0 ? static_cast<uint32_t>(mapObjGroup->m_doodadRefListCount) : 0;
        const auto records = reinterpret_cast<uintptr_t>(mapObj->m_doodadDefList);
        uint32_t made = 0;
        for (uint32_t at = start; at < refs; ++at) {
            const uint16_t ref = mapObjGroup->m_doodadRefList[at];
            uint16_t extraSet;
            if (!SetFor(mapObj, mapObjDef, ref, extraSet))
                continue;
            if (made >= allowance) {
                // The budget is spent: the next call resumes at this reference.
                lod::doodads::Made(mapObjDefGroup, at, made, false);
                return;
            }
            // Formed as an integer: without a side, a reference past MODD is the client's read.
            auto* record = reinterpret_cast<SMODoodadDef*>(records + static_cast<uintptr_t>(ref) * sizeof(SMODoodadDef));
            const char* name = nullptr;
            char byIdName[bind::kNameSize];
            if (byId) {
                if (static_cast<int32_t>(ref) >= mapObj->m_doodadDefCount)
                    continue;
                name = NameById(*side, record->m_flags & kNameIndexMask, byIdName);
                if (!name)
                    continue;
            } else {
                name = reinterpret_cast<const char*>(reinterpret_cast<uintptr_t>(mapObj->m_doodadNameList) +
                                                     (record->m_flags & kNameIndexMask));
            }

            CMapDoodadDef* doodad = CreateDoodadDef(ref, record, name, mapObjDef->m_hashval + 1, &mapObjDef->m_mat, extraSet);
            CMapBaseObjLink* link = AllocBaseObjLink(doodad);
            link->m_ref = mapObjDefGroup;
            if (extraSet)
                LinkToHead(&mapObjDefGroup->m_doodadDefLinkList, link);
            else
                AppendToList(mapObjDefGroup->m_doodadDefLinkList, link);
            MarkSide(doodad, mapObjDefGroup);
            if (side)
                bind::doodadlight::Apply(*side, mapObj, mapObjDef, mapObjDefGroup, ref, *record, doodad);
            ++made;
        }
        lod::doodads::Made(mapObjDefGroup, 0, made, true);
        SetFlags(mapObjDefGroup, FlagsOf(mapObjDefGroup) | MAPOBJ_FLAG_REFS_CREATED);
    }
}
