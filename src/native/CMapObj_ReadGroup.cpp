// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::ReadGroup: a newer root's group by its GFID name (else the client's own pattern); a group left out, or
// not in the archives, is not read again but kept loaded and empty (counted once, the first few logged).

// baseline: gen/CMapObj_ReadGroup.gen.cpp 0x6c643d57715e4593

#include "gen/Types.gen.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/Counts.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"

#include <cstring>

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SStrPrintf = reinterpret_cast<size_t(__cdecl*)(char *, size_t, const char *, ...)>(::wxl::offsets::SStrPrintf);
            inline const auto CMap_SafeOpen = reinterpret_cast<int32_t(__cdecl*)(const char *, SFileImpl **)>(::wxl::offsets::CMap::SafeOpen);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CMap_SafeRead = reinterpret_cast<int32_t(__cdecl*)(const char *, SFileImpl *, void *, uint32_t)>(::wxl::offsets::CMap::SafeRead);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, CMapObjGroup *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
            inline const auto CMapObjGroup_AsyncPostloadCallback = reinterpret_cast<void*>(::wxl::offsets::CMapObjGroup::AsyncPostloadCallback);
            inline auto& CMapObj_s_loadedGroups = *reinterpret_cast<TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*>(::wxl::offsets::CMapObj::s_loadedGroups);
        }

        uint32_t g_toldAbsent = 0;
    }

    // CMapObj::ReadGroup (wxl::offsets::CMapObj::ReadGroup_7D85E0, thiscall).
    void __fastcall CMapObj_ReadGroup(CMapObj* self, void* /* edx */, uint32_t index, bool preLoad)
    {
        CMapObjGroup* group = self->m_mapObjGroupArray[index];

        char fileName[256];
        strcpy(fileName, self->m_wmoName);
        stock::SStrPrintf(strrchr(fileName, '.'), sizeof(fileName), "_%03d", index);
        strcat(fileName, ".wmo");

        if (bind::RootSide* side = bind::SideOf(self)) {
            if (side->Refused(index)) {
                bind::MakeEmptyGroup(group, self, index);
                return;
            }
            // The group's GFID name; the client's own pattern when nothing names it or no file has that name.
            char byId[bind::kNameSize];
            bool firstMiss = false;
            if (index < side->groupIdCount && side->groupIds[index] && bind::NameOf(side->groupIds[index], "wmo", byId) &&
                std::strlen(byId) < sizeof(fileName) && bind::FileThere(byId, firstMiss)) {
                std::memcpy(fileName, byId, std::strlen(byId) + 1);
            } else if (!bind::FileThere(fileName, firstMiss)) {
                side->Refuse(index);
                ++bind::GetCounts().absentGroups;
                if (firstMiss && bind::LogFew(g_toldAbsent))
                    wxl::Log::Warn("map objects: group {} of {} is not in the archives: left out", index, self->m_wmoName);
                bind::MakeEmptyGroup(group, self, index);
                return;
            }
        }

        SFileImpl* file = nullptr;
        stock::CMap_SafeOpen(fileName, &file);

        group->m_fileSize = stock::SFileGetFileSize(file, nullptr);
        group->m_filePtr = stock::SMemAlloc(group->m_fileSize, ".\\MapObjRead.cpp", 0, 0);
        group->m_parent = self;

        if (preLoad) {
            stock::CMap_SafeRead(fileName, file, group->m_filePtr, group->m_fileSize);
            CMapObjGroup_Create(group, nullptr);
            stock::SFileCloseFile(file);
            return;
        }

        CAsyncObject* object = stock::AsyncFileReadAllocObject();
        object->m_file = file;
        object->m_buffer = group->m_filePtr;
        object->m_size = group->m_fileSize;
        object->m_userArg = group;
        object->m_userPostloadCallback = reinterpret_cast<void*>(stock::CMapObjGroup_AsyncPostloadCallback);
        group->m_asyncObjPtr = object;
        stock::AsyncFileReadObject(object, 0);

        stock::TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail(&(stock::CMapObj_s_loadedGroups), nullptr, group);
    }
}
