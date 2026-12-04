// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CullBatch. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CWorldScene.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CWorldScene_FrustumCull = reinterpret_cast<int32_t(__cdecl*)(CAaBox *)>(::wxl::offsets::CWorldScene::FrustumCull);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
    {
        self->x = x;
        self->y = y;
        self->z = z;
    }

    // CMapObj::CullBatch, Wow.exe 0x007A7630 (cdecl).
    bool __cdecl CMapObj_CullBatch(SMOBatch * batch)
    {
        C3Vector t = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, batch->m_tx, batch->m_ty, batch->m_tz); return wxl_t; }();
        CAaBox box;
        box.b.x = batch->m_bx;
        box.t = t;
        box.b.y = batch->m_by;
        box.b.z = batch->m_bz;
        return stock::CWorldScene_FrustumCull(&box);
    }
}
