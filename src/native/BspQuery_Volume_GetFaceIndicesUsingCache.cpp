// SPDX-License-Identifier: GPL-3.0-or-later
// One BSP leaf of a box query (every face touching an axis-aligned box) through the client's digest of that leaf, its
// faces in digest order. A face is left alone when its digest flags or its current flags byte (read at the group's face
// record size) share a bit with the query's ignore flags. The first face met once the test limit is reached sets the
// overflow bit of the word the query points at and ends the leaf. Every other face is recorded in our test list and
// marked visited (0x80), then appended to the hits unless its three digest vertices share one outer side of the box (a
// vertex on a face of the box counts as outside it). False, with nothing done, when there is no digest cache or no
// digest for the leaf; true otherwise.

#include "native/Natives.hpp"

#include "native/BspQuery_Volume.hpp"

#include "bind/Polys.hpp"

#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/free/G.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        /// CAaBspDigestCache::GetDigest (thiscall): the digest of a leaf, null when the leaf has none.
        using GetDigestFn = const client::CAaBspNodeDigest*(__fastcall*)(client::CAaBspDigestCache* self, void* edx,
                                                                       const client::CAaBsp* bsp, const client::CAaBspNode* node,
                                                                       client::SMOPoly* faces, client::C3Vector* vertices,
                                                                       uint16_t* indices);

        /// The outer sides of the query's box: per axis, the low side at or below `b`, the high side at or above `t`,
        /// each judged on its own (an inverted box puts a point on both sides of an axis).
        struct BoxSides
        {
            float lo[3];
            float hi[3];

            explicit BoxSides(const client::CAaBox& box) : lo{box.b.x, box.b.y, box.b.z}, hi{box.t.x, box.t.y, box.t.z} {}

            /// One bit per side the point lies on (low then high, x, y, z). The comparisons are the quiet ones of
            /// <cmath>: false when either value is NaN, so a NaN puts the point on neither side of that axis.
            uint32_t Of(const client::C3Vector& p) const
            {
                const float v[3] = {p.x, p.y, p.z};
                uint32_t sides = 0;
                for (int axis = 0; axis < 3; ++axis)
                {
                    sides |= std::islessequal(v[axis], lo[axis]) ? 1u << (2 * axis) : 0u;
                    sides |= std::isgreaterequal(v[axis], hi[axis]) ? 2u << (2 * axis) : 0u;
                }
                return sides;
            }
        };
    }

    bool __fastcall BspQuery_Volume_GetFaceIndicesUsingCache(client::BspQuery_Volume_CAaBox* self, void*,
                                                             const client::CAaBsp& aaBsp, const client::CAaBspNode* node)
    {
        client::CAaBspDigestCache* cache = *reinterpret_cast<client::CAaBspDigestCache**>(wxl::offsets::g_BspDigestCache);
        if (!cache)
            return false;
        const auto getDigest = reinterpret_cast<GetDigestFn>(wxl::offsets::CAaBspDigestCache::GetDigest);
        const client::CAaBspNodeDigest* digest =
            getDigest(cache, nullptr, &aaBsp, node, self->m_faces, self->m_vertexList, self->m_indices);
        if (!digest)
            return false;

        const uint32_t recordSize = bind::g_polyQuery.size;
        const BoxSides box(*self->m_volume);
        constexpr uint32_t kDigestFaces = sizeof(client::CAaBspNodeDigest::m_faceIndices) / sizeof(uint16_t);
        const uint32_t faces = std::min<uint32_t>(digest->m_nFaces, kDigestFaces);

        for (uint32_t k = 0; k < faces; ++k)
        {
            const uint16_t face = digest->m_faceIndices[k];
            uint8_t& flagsByte = bind::FaceFlags(self->m_faces, face, recordSize);
            if ((self->m_faceIgnoreFlags & digest->m_faceFlags[k]) || (self->m_faceIgnoreFlags & flagsByte))
                continue;
            if (volume::AtLimit(self->m_overflowFlags))
                break;
            volume::MarkTested(flagsByte, face);

            const uint16_t* corners = &digest->m_faceVertexIndices[3 * k];
            const uint32_t shared = box.Of(digest->m_vertices[corners[0]]) & box.Of(digest->m_vertices[corners[1]]) &
                                    box.Of(digest->m_vertices[corners[2]]);
            if (!shared)
                volume::AddHit(face);
        }
        return true;
    }
}
