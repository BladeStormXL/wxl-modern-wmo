// SPDX-License-Identifier: GPL-3.0-or-later
// KnownLiquidType over the client's LiquidType and LiquidMaterial tables.

#include "bind/Liquids.hpp"

#include "wxl/offsets/LiquidMaterialRec.hpp"
#include "wxl/offsets/LiquidTypeRec.hpp"
#include "wxl/offsets/WowClientDB.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        namespace off = wxl::offsets;

        // The members every client table (WowClientDB<T>) keeps ahead of its records.
        namespace table = off::WowClientDB_T::fields;

        LiquidCheck g_check = nullptr;

        template <class T>
        T Member(uintptr_t address, size_t offset)
        {
            return *reinterpret_cast<const T*>(address + offset);
        }

        /// The record of `id` in the client table at `address`, null when the id is outside the table or has no row.
        template <class Rec>
        const Rec* Record(uintptr_t address, int32_t id)
        {
            const auto* const* byId = Member<const Rec* const*>(address, table::m_recordsById);
            if (!byId || id < Member<int32_t>(address, table::m_minID) || id > Member<int32_t>(address, table::m_maxID))
                return nullptr;
            return byId[id - Member<int32_t>(address, table::m_minID)];
        }
    }

    void SetLiquidCheck(LiquidCheck check) { g_check = check; }

    bool KnownLiquidType(uint32_t type)
    {
        if (g_check)
            return g_check(type);
        const auto* rec = Record<off::layout::LiquidTypeRec>(off::g_liquidTypeDB, static_cast<int32_t>(type));
        return rec && Record<off::layout::LiquidMaterialRec>(off::g_liquidMaterialDB, rec->m_materialID);
    }
}
