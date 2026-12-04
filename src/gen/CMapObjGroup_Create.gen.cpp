// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::Create. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

#ifndef STORM_MAX_STR
#define STORM_MAX_STR 0x7FFFFFFF
#endif

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, CMapObjGroup *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
            inline const auto CMapObjGroup_GetLiquidType = reinterpret_cast<int32_t(__fastcall*)(CMapObjGroup*, void*, uint32_t)>(::wxl::offsets::CMapObjGroup::GetLiquidType_7D7310);
            inline const auto CMapObjGroup_CreateDataPointers = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*, SIffChunk *)>(::wxl::offsets::CMapObjGroup::CreateDataPointers);
            inline const auto CMapObj_CreateMaterial = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint8_t)>(::wxl::offsets::CMapObj::CreateMaterial);
            inline const auto SStrCmp = reinterpret_cast<int32_t(__stdcall*)(const char *, const char *, size_t)>(::wxl::offsets::SStrCmp);
            inline const auto CMapObjGroup_HandleAntiportal = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::HandleAntiportal);
        }
    }

    // CMapObjGroup::GetLiquidType, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl CMapObjGroup_GetLiquidType(CMapObjGroup* self, uint32_t groupLiquid)
    {
        if (groupLiquid < 21 && groupLiquid) {
            switch ((groupLiquid - 1) & 3) {
                case 0:
                    return (self->m_flags & 0x80000) ? 14 : 13;

                case 1:
                    return 14;

                case 2:
                    return 19;

                case 3:
                    return 20;
            }
        }

        return groupLiquid;
    }

    // CMapObjGroup::Create, Wow.exe 0x007D82E0 (thiscall).
    void __fastcall CMapObjGroup_Create(CMapObjGroup* self, void* /* edx */)
    {
        SMOGroupHeader* header = reinterpret_cast<SMOGroupHeader*>(static_cast<uint8_t*>(self->m_filePtr) + 20);
        stock::TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail(&(self->m_parent->m_mapObjGroupList), nullptr, self);

        CMapObj* parent = self->m_parent;
        self->m_groupName = &parent->m_groupNameList[header->m_groupName];
        self->m_flags = header->m_flags;

        if (!parent->m_skybox) {
            self->m_flags &= ~0x40000;
        }

        self->m_bbox = header->m_boundingBox;
        self->m_portalStart = header->m_portalStart;
        self->m_portalCount = header->m_portalCount;
        self->m_transparencyBatchesCount = header->m_transBatchCount;
        self->m_intBatchCount = header->m_intBatchCount;
        self->m_extBatchCount = header->m_extBatchCount;
        memcpy(self->m_fogs, header->m_fogIds, sizeof(self->m_fogs));
        self->m_wmoGroupId = header->m_uniqueID;

        if (parent->m_header->m_flags & 0x4) {
            self->m_liquidType = stock::CMapObjGroup_GetLiquidType(self, nullptr, header->m_groupLiquid);
        } else {
            self->m_liquidType = CMapObjGroup_GetLiquidType(self, header->m_groupLiquid == 15 ? 0 : header->m_groupLiquid + 1);
        }

        stock::CMapObjGroup_CreateDataPointers(self, nullptr, reinterpret_cast<SIffChunk*>(header + 1));

        CMapObj* mapObj = self->m_parent;

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_batchListCount); i++) {
            stock::CMapObj_CreateMaterial(mapObj, nullptr, self->m_batchList[i].m_texture);
        }

        self->m_unkLoadedFlag = (self->m_unkLoadedFlag & ~0x2) | 0x1;

        if (mapObj->m_header->m_flags & 0x1) {
            self->m_unkLoadedFlag |= 0x2;
        }

        if (!stock::SStrCmp(self->m_groupName, "antiportal", STORM_MAX_STR)) {
            stock::CMapObjGroup_HandleAntiportal(self, nullptr);
        }

        self->m_unkLoadedFlag |= 0x4;

        uint32_t batchCount = self->m_batchListCount;

        if (!batchCount) {
            return;
        }

        self->m_indexMin = 0xFFFFFFFF;
        self->m_indexMax = 0;
        self->m_vertexMin = 0xFFFF;
        self->m_vertexMax = 0;

        for (uint32_t i = 0; i < batchCount; i++) {
            SMOBatch& batch = self->m_batchList[i];

            if (mapObj->m_materialList[batch.m_texture].m_blendMode) {
                self->m_unkLoadedFlag &= ~0x4;
                break;
            }

            uint32_t indexEnd = batch.m_indexCount + batch.m_indexStart - 1;

            if (self->m_vertexMax < batch.m_vertexEnd) {
                self->m_vertexMax = batch.m_vertexEnd;
            }

            if (self->m_vertexMin > batch.m_vertexStart) {
                self->m_vertexMin = batch.m_vertexStart;
            }

            if (self->m_indexMin > batch.m_indexStart) {
                self->m_indexMin = batch.m_indexStart;
            }

            if (self->m_indexMax < indexEnd) {
                self->m_indexMax = indexEnd;
            }
        }

        for (uint32_t i = 0; i < batchCount; i++) {
            if (mapObj->m_materialList[self->m_batchList[i].m_texture].m_shader == 6) {
                self->m_unkLoadedFlag |= 0x8;
                return;
            }
        }
    }
}
