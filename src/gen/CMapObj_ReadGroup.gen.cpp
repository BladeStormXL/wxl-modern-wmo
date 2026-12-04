// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::ReadGroup. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto SStrPrintf = reinterpret_cast<size_t(__cdecl*)(char *, size_t, const char *, ...)>(::wxl::offsets::SStrPrintf);
            inline const auto CMap_SafeOpen = reinterpret_cast<int32_t(__cdecl*)(const char *, SFileImpl **)>(::wxl::offsets::CMap::SafeOpen);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CMap_SafeRead = reinterpret_cast<int32_t(__cdecl*)(const char *, SFileImpl *, void *, uint32_t)>(::wxl::offsets::CMap::SafeRead);
            inline const auto CMapObjGroup_Create = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::Create);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, CMapObjGroup *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
            inline const auto CMapObjGroup_AsyncPostloadCallback = reinterpret_cast<void*>(::wxl::offsets::CMapObjGroup::AsyncPostloadCallback);
            inline auto& CMapObj_s_loadedGroups = *reinterpret_cast<TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*>(::wxl::offsets::CMapObj::s_loadedGroups);
        }
    }

    // CMapObj::ReadGroup, Wow.exe 0x007D85E0 (thiscall).
    void __fastcall CMapObj_ReadGroup(CMapObj* self, void* /* edx */, uint32_t index, bool preLoad)
    {
        CMapObjGroup* group = self->m_mapObjGroupArray[index];

        char fileName[256];
        strcpy(fileName, self->m_wmoName);
        stock::SStrPrintf(strrchr(fileName, '.'), sizeof(fileName), "_%03d", index);
        strcat(fileName, ".wmo");

        SFileImpl* file = nullptr;
        stock::CMap_SafeOpen(fileName, &file);

        group->m_fileSize = stock::SFileGetFileSize(file, nullptr);
        group->m_filePtr = stock::SMemAlloc(group->m_fileSize, ".\\MapObjRead.cpp", 0, 0);
        group->m_parent = self;

        if (preLoad) {
            stock::CMap_SafeRead(fileName, file, group->m_filePtr, group->m_fileSize);
            stock::CMapObjGroup_Create(group, nullptr);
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
