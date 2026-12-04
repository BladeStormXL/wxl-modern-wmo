// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::Read. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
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
            inline const auto SStrCopy = reinterpret_cast<size_t(__stdcall*)(char *, const char *, size_t)>(::wxl::offsets::SStrCopy);
            inline const auto CMap_SafeOpen = reinterpret_cast<int32_t(__cdecl*)(const char *, SFileImpl **)>(::wxl::offsets::CMap::SafeOpen);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto TSList_CMapObj_TSGetExplicitLink_CMapObj_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObj_TSGetExplicitLink_CMapObj*, void*, CMapObj *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
            inline const auto CMapObj_PostloadCallback = reinterpret_cast<void*>(::wxl::offsets::CMapObj::PostloadCallback);
            inline auto& CMapObj_s_asyncLoadQueue = *reinterpret_cast<TSList_CMapObj_TSGetExplicitLink_CMapObj*>(::wxl::offsets::CMapObj::s_asyncLoadQueue);
        }
    }

    // CMapObj::Read, Wow.exe 0x007D80C0 (thiscall).
    bool __fastcall CMapObj_Read(CMapObj* self, void* /* edx */, char * fileName)
    {
        stock::SStrCopy(self->m_wmoName, fileName, STORM_MAX_STR);

        SFileImpl* file = nullptr;

        if (stock::CMap_SafeOpen(fileName, &file)) {
            stock::SStrCopy(self->m_wmoName, fileName, STORM_MAX_STR);
        } else {
            stock::CMap_SafeOpen("world\\wmo\\Dungeon\\test\\missingwmo.wmo", &file);
            stock::SStrCopy(self->m_wmoName, "world\\wmo\\Dungeon\\test\\missingwmo.wmo", STORM_MAX_STR);
        }

        self->m_wmoFileSize = stock::SFileGetFileSize(file, nullptr);
        self->m_pWmoData = stock::SMemAlloc(self->m_wmoFileSize, ".\\MapObjRead.cpp", 0, 0);

        self->m_asyncObject = stock::AsyncFileReadAllocObject();
        self->m_asyncObject->m_file = file;
        self->m_asyncObject->m_userArg = self;
        self->m_asyncObject->m_buffer = self->m_pWmoData;
        self->m_asyncObject->m_size = self->m_wmoFileSize;
        self->m_asyncObject->m_userPostloadCallback = reinterpret_cast<void*>(stock::CMapObj_PostloadCallback);
        self->m_asyncObject->m_priority = 124;
        stock::AsyncFileReadObject(self->m_asyncObject, 0);

        stock::TSList_CMapObj_TSGetExplicitLink_CMapObj_LinkToTail(&(stock::CMapObj_s_asyncLoadQueue), nullptr, self);

        return true;
    }
}
