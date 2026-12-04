// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CullBatch: a newer batch (its material id where the box was) is not culled by a box it lacks; its group's
// cull still applies.

// baseline: gen/CMapObj_CullBatch.gen.cpp 0xca4780c187256f88

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CWorldScene.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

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

    // CMapObj::CullBatch (wxl::offsets::CMapObj::CullBatch, cdecl).
    bool __cdecl CMapObj_CullBatch(SMOBatch * batch)
    {
        if (batch->m_flags & 0x2) {
            return false;
        }
        C3Vector t = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, batch->m_tx, batch->m_ty, batch->m_tz); return wxl_t; }();
        CAaBox box;
        box.b.x = batch->m_bx;
        box.t = t;
        box.b.y = batch->m_by;
        box.b.z = batch->m_bz;
        return stock::CWorldScene_FrustumCull(&box);
    }
}
