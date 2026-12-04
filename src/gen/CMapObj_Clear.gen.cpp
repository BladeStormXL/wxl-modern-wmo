// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::Clear. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto AsyncFile_Cancel = reinterpret_cast<int32_t(__cdecl*)(CAsyncObject *, void*)>(::wxl::offsets::AsyncFile::Cancel);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleClose);
            inline const auto CMap_FreeMapObjGroup = reinterpret_cast<void(__cdecl*)(CMapObjGroup *)>(::wxl::offsets::CMap::FreeMapObjGroup);
            inline const auto CMapObj_InitPtrs = reinterpret_cast<void(__fastcall*)(CMapObj*, void*)>(::wxl::offsets::CMapObj::InitPtrs);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
            inline const auto CMapObj_AsyncFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CMapObj::AsyncFailedCallback);
        }
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // CMapObj::Clear, Wow.exe 0x007AE3B0 (thiscall).
    void __fastcall CMapObj_Clear(CMapObj* self, void* /* edx */)
    {
        int32_t freeData = 1;

        if (self->m_asyncObject) {
            freeData = stock::AsyncFile_Cancel(self->m_asyncObject, stock::CMapObj_AsyncFailedCallback);
            self->m_asyncObject = nullptr;
        }

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_materialsCount); i++) {
            for (uint32_t j = 0; j < 2; j++) {
                if (SMOMaterial_Textures(&(self->m_materialList[i]))[j]) {
                    stock::HandleClose(reinterpret_cast<HOBJECT__ *>(SMOMaterial_Textures(&(self->m_materialList[i]))[j]));
                    SMOMaterial_Textures(&(self->m_materialList[i]))[j] = nullptr;
                }
            }
        }

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_mapObjGroupCount); i++) {
            stock::CMap_FreeMapObjGroup(self->m_mapObjGroupArray[i]);
            self->m_mapObjGroupArray[i] = nullptr;
        }

        self->m_mapObjGroupCount = 0;
        stock::CMapObj_InitPtrs(self, nullptr);

        if (self->m_pWmoData) {
            if (freeData) {
                stock::SMemFree(self->m_pWmoData, ".\\MapObj.cpp", 0, 0);
            }

            self->m_pWmoData = nullptr;
        }

        self->m_wmoFileSize = 0;
    }
}
