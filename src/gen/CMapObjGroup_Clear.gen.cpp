// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::Clear. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CAaBsp.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto AsyncFile_Cancel = reinterpret_cast<int32_t(__cdecl*)(CAsyncObject *, void*)>(::wxl::offsets::AsyncFile::Cancel);
            inline const auto CAaBsp_Clear = reinterpret_cast<void(__fastcall*)(CAaBsp*, void*)>(::wxl::offsets::CAaBsp::Clear);
            inline const auto CMapObjGroup_FreeVB = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::FreeVB);
            inline const auto TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray_LinkToHead = reinterpret_cast<void(__fastcall*)(TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray*, void*, CMapObjGroup_VertArray *)>(::wxl::offsets::TSList_ProfileInternal_STRINGBLOCK_TSGetLink_ProfileInternal_STRINGBLOCK::LinkToHead);
            inline const auto CMapObjGroup_InitPtrs = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::InitPtrs);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
            inline const auto CMapObj_FreeOccluder = reinterpret_cast<void(__cdecl*)(CMapObjOccluder *)>(::wxl::offsets::CMapObj::FreeOccluder);
            inline const auto CMapObjGroup_AsyncFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CMapObjGroup::AsyncFailedCallback);
            inline auto& CMapObjGroup_s_freeVertArrays = *reinterpret_cast<TSExplicitList_CMapObjGroup_VertArray_0*>(::wxl::offsets::CMapObjGroup::s_freeVertArrays);
        }
    }

    // TSLink<CMapObjOccluder>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjOccluder * __cdecl TSLink_CMapObjOccluder_Next(TSLink_CMapObjOccluder* self)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSList<CMapObjOccluder, TSGetExplicitLink<CMapObjOccluder>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapObjOccluder * __cdecl TSList_CMapObjOccluder_TSGetExplicitLink_Head(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder* self)
    {
        using T [[maybe_unused]] = CMapObjOccluder;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjOccluder;
        return TSLink_CMapObjOccluder_Next(&(self->m_terminator));
    }

    // CMapObjGroup::Clear, Wow.exe 0x007CBE80 (thiscall).
    void __fastcall CMapObjGroup_Clear(CMapObjGroup* self, void* /* edx */)
    {
        int32_t freeFile = 1;

        if (self->m_asyncObjPtr) {
            freeFile = stock::AsyncFile_Cancel(self->m_asyncObjPtr, stock::CMapObjGroup_AsyncFailedCallback);
            self->m_asyncObjPtr = nullptr;
        }

        stock::CAaBsp_Clear(&(self->m_cAaBspNodePtr1), nullptr);
        stock::CMapObjGroup_FreeVB(self, nullptr);

        if (self->m_liquidVertArray) {
            stock::TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray_LinkToHead(&(stock::CMapObjGroup_s_freeVertArrays), nullptr, self->m_liquidVertArray);
            self->m_liquidVertArray = nullptr;
        }

        stock::CMapObjGroup_InitPtrs(self, nullptr);

        if (self->m_filePtr) {
            if (freeFile) {
                stock::SMemFree(self->m_filePtr, ".\\MapObjGroup.cpp", 0, 0);
            }

            self->m_filePtr = nullptr;
        }

        CMapObjOccluder* occluder = TSList_CMapObjOccluder_TSGetExplicitLink_Head(&(self->m_occluderList));

        while (occluder) {
            CMapObjOccluder* next = TSLink_CMapObjOccluder_Next(&(occluder->m_link));
            stock::CMapObj_FreeOccluder(occluder);
            occluder = next;
        }

        self->m_unkLoadedFlag &= ~1u;
    }
}
