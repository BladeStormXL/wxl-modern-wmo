// SPDX-License-Identifier: GPL-3.0-or-later
// One BSP leaf of a segment link query (nearest interior and ground faces along a segment) through the client's
// digest of that leaf: each face of the digest not ignored by the query's flags is recorded in our test list and
// marked visited (0x80) at the group's face record size while the test limit allows; a face whose three vertices lie
// past one side of the segment's box (grown by 0.01) goes no further, the others are intersected with the query's
// ray and may become the nearest interior or ground face by their flags. False, with nothing done, when there is no
// digest cache or no digest for the leaf.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"

#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/NTempest.hpp"
#include "wxl/offsets/free/G.hpp"

#include <algorithm>
#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        // A face's flags byte (SMOPoly::m_flags; the low byte of MPY2's u16).
        constexpr uint8_t kFaceVisited = 0x80;     ///< tested by the current query
        constexpr uint8_t kFaceRender = 0x20;      ///< F_RENDER: an interior and a ground face
        constexpr uint8_t kFaceCollision = 0x08;   ///< F_COLLISION: an interior face
        constexpr uint8_t kFaceDetail = 0x04;      ///< F_DETAIL: a ground face

        constexpr float kBoxMargin = 0.01f;
        constexpr float kIntersectTolerance = 0.002f;

        /// CAaBspDigestCache::GetDigest (thiscall): the digest of a leaf, null when the leaf has none.
        using GetDigestFn = const client::CAaBspNodeDigest*(__fastcall*)(client::CAaBspDigestCache* self, void* edx,
                                                                       const client::CAaBsp* bsp, const client::CAaBspNode* node,
                                                                       client::SMOPoly* faces, client::C3Vector* vertices,
                                                                       uint16_t* indices);

        /// NTempest::Intersect (cdecl): whether the ray crosses the triangle of `vertices` named by three `corners`,
        /// with its distance along the ray.
        using IntersectFn = bool(__cdecl*)(const client::C3Ray* ray, const client::C3Vector* vertices, const uint16_t* corners,
                                           float* distance, client::C2Vector* uv, float tolerance);

        /// The segment's axis-aligned box grown by kBoxMargin on every side.
        struct SegmentBox
        {
            float lo[3];
            float hi[3];

            explicit SegmentBox(const client::C3Segment& seg)
            {
                const float b[3] = {seg.b.x, seg.b.y, seg.b.z};
                const float t[3] = {seg.t.x, seg.t.y, seg.t.z};
                for (int axis = 0; axis < 3; ++axis)
                {
                    lo[axis] = std::min(b[axis], t[axis]) - kBoxMargin;
                    hi[axis] = std::max(b[axis], t[axis]) + kBoxMargin;
                }
            }

            /// One bit per side of the box the point lies strictly past (low then high, x, y, z).
            uint32_t Outside(const client::C3Vector& p) const
            {
                const float v[3] = {p.x, p.y, p.z};
                uint32_t sides = 0;
                for (int axis = 0; axis < 3; ++axis)
                {
                    sides |= v[axis] < lo[axis] ? 1u << (2 * axis) : 0u;
                    sides |= v[axis] > hi[axis] ? 2u << (2 * axis) : 0u;
                }
                return sides;
            }
        };
    }

    bool __fastcall BspQuery_SegmentLink_GetFaceIndicesUsingCache(client::BspQuery_SegmentLink* self, void*,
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

        const auto intersect = reinterpret_cast<IntersectFn>(wxl::offsets::NTempest::Intersect_983490);
        auto& testedCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::testFaceSub);
        const uint32_t limit = bind::TestLimit();
        const uint32_t recordSize = bind::g_polyQuery.size;
        const SegmentBox box(self->m_seg);
        constexpr uint32_t kDigestFaces = sizeof(client::CAaBspNodeDigest::m_faceIndices) / sizeof(uint16_t);
        const uint32_t faces = std::min<uint32_t>(digest->m_nFaces, kDigestFaces);

        for (uint32_t k = 0; k < faces; ++k)
        {
            const uint16_t face = digest->m_faceIndices[k];
            uint8_t& flagsByte = bind::FaceFlags(self->m_faces, face, recordSize);
            const uint8_t flags = flagsByte;
            if ((self->m_faceIgnoreFlags & digest->m_faceFlags[k]) || (self->m_faceIgnoreFlags & flags))
                continue;
            if (testedCount >= limit)
                continue;

            bind::g_testFaces[testedCount] = face;
            ++testedCount;
            flagsByte = static_cast<uint8_t>(flags | kFaceVisited);

            const uint16_t* corners = &digest->m_faceVertexIndices[3 * k];
            const uint32_t outside = box.Outside(digest->m_vertices[corners[0]]) &
                                     box.Outside(digest->m_vertices[corners[1]]) &
                                     box.Outside(digest->m_vertices[corners[2]]);
            if (outside)
                continue;

            float distance = 0.0f;
            if (!intersect(&self->m_ray, digest->m_vertices, corners, &distance, nullptr, kIntersectTolerance))
                continue;
            if (distance < 0.0f)
                continue;

            bool interior = false, ground = false;
            if (flags & kFaceRender)
                interior = ground = true;
            else if (flags & kFaceCollision)
                interior = true;
            else if (flags & kFaceDetail)
                ground = true;

            if (interior && distance <= self->m_interiorT)
            {
                self->m_interiorT = distance;
                self->m_interiorFace = face;
            }
            if (ground && distance <= self->m_groundT)
            {
                self->m_groundT = distance;
                self->m_groundFace = face;
            }
        }
        return true;
    }
}
