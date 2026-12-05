// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CullBatch, wrapped: a newer batch (its material id where the box was) is not culled by a box it lacks; its
// group's cull still applies. Every other batch is the client's.


#include "client/Types.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/CMapObj.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    decltype(&native::CMapObj_CullBatch) original::CMapObj_CullBatch =
        reinterpret_cast<decltype(&native::CMapObj_CullBatch)>(::wxl::offsets::CMapObj::CullBatch);

    // CMapObj::CullBatch (wxl::offsets::CMapObj::CullBatch, cdecl).
    bool __cdecl CMapObj_CullBatch(SMOBatch* batch)
    {
        // Flag 0x2: the batch's bytes hold its wide material id, not a box.
        if (batch->m_flags & 0x2)
            return false;
        return original::CMapObj_CullBatch(batch);
    }
}
