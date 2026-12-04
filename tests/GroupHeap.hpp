// SPDX-License-Identifier: GPL-3.0-or-later
// The client's group heap for tests (its ObjectAlloc heap is not set up outside the client): group objects made and
// destroyed by Wow.exe's own constructor and destructor, counted.

#pragma once

#include "StockImage.hpp"

#include "client/Types.hpp"

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

#include <cstdlib>

namespace groupheap
{
    using wxl_modern_wmo::client::CMapObjGroup;

    inline int g_live = 0, g_made = 0;

    inline CMapObjGroup* __cdecl Alloc()
    {
        void* memory = std::calloc(1, sizeof(CMapObjGroup));
        reinterpret_cast<void(__fastcall*)(void*, void*)>(::wxl::offsets::CMapObjGroup::ctor)(memory, nullptr);
        ++g_live, ++g_made;
        return static_cast<CMapObjGroup*>(memory);
    }

    inline void __cdecl Free(void* group)
    {
        reinterpret_cast<void(__fastcall*)(void*, void*)>(::wxl::offsets::CMapObjGroup::dtor)(group, nullptr);
        std::free(group);
        --g_live;
    }

    /// CMap::AllocMapObjGroup and FreeMapObjGroup over the test heap.
    inline void Install()
    {
        wxl::stock::Stub(::wxl::offsets::CMap::AllocMapObjGroup, reinterpret_cast<const void*>(&Alloc));
        wxl::stock::Stub(::wxl::offsets::CMap::FreeMapObjGroup, reinterpret_cast<const void*>(&Free));
    }
}
