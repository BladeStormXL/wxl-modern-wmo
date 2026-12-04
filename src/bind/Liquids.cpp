// SPDX-License-Identifier: GPL-3.0-or-later
// KnownLiquidType over the client's LiquidType and LiquidMaterial tables.

#include "bind/Liquids.hpp"

#include "gen/Types.gen.hpp"

#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::bind
{
    using namespace gen;

    namespace
    {
        namespace off = wxl::offsets;

        LiquidCheck g_check = nullptr;

        template <class Rec, class Db>
        const Rec* Record(const Db& db, int32_t id)
        {
            if (!db.m_recordsById || id < db.m_minID || id > db.m_maxID)
                return nullptr;
            return db.m_recordsById[id - db.m_minID];
        }
    }

    void SetLiquidCheck(LiquidCheck check) { g_check = check; }

    bool KnownLiquidType(uint32_t type)
    {
        if (g_check)
            return g_check(type);
        const auto& types = *reinterpret_cast<const WowClientDB_LiquidTypeRec*>(off::g_liquidTypeDB);
        const auto& materials = *reinterpret_cast<const WowClientDB_LiquidMaterialRec*>(off::g_liquidMaterialDB);
        const LiquidTypeRec* rec = Record<LiquidTypeRec>(types, static_cast<int32_t>(type));
        return rec && Record<LiquidMaterialRec>(materials, rec->m_materialID);
    }
}
