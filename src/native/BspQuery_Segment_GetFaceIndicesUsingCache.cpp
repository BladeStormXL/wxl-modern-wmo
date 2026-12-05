// SPDX-License-Identifier: GPL-3.0-or-later
// One BSP leaf of a segment query (the nearest face a segment crosses) through the client's digest of that leaf,
// its faces in digest order. A face is left alone when its digest flags or its current flags byte (read at the
// group's face record size) share a bit with the query's ignore flags, or when its material class (opaque: no
// material or a material without blending; blended otherwise) is one the query ignores. The first face met once the
// test limit is reached sets the overflow bit of the word the query points at and ends the leaf. Every other face is
// recorded in our test list and marked visited (0x80); one whose three vertices lie past one side of the segment's
// box (grown by 0.01) goes no further, the others are intersected with the query's ray, and a crossing no nearer than
// zero and no farther than the best one so far makes the face the query's single hit, the caller's segment fraction
// set from its distance. False, with nothing done, when there is no digest cache or no digest for the leaf.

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
        constexpr uint8_t kFaceVisited = 0x80;         ///< flags byte: tested by the current query
        constexpr uint16_t kIgnoreBlended = 0x100;     ///< m_faceIgnoreFlags: faces of a blended material left alone
        constexpr uint16_t kIgnoreOpaque = 0x200;      ///< m_faceIgnoreFlags: faces without material or blending left alone
        constexpr int32_t kQueryOverflow = 0x1;        ///< set in *m_overflowFlags when the test limit ends the leaf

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

        /// Whether the query ignores the face's material class. The root's material list is not read for a face
        /// without material.
        bool IgnoredClass(const client::BspQuery_Segment& query, uint16_t face, uint32_t recordSize)
        {
            const uint32_t material = bind::FaceMaterial(query.m_faces, face, recordSize, bind::g_polyQuery.materials);
            const bool opaque = bind::NoMaterial(material, recordSize) || query.m_materials[material].m_blendMode == 0;
            return (query.m_faceIgnoreFlags & (opaque ? kIgnoreOpaque : kIgnoreBlended)) != 0;
        }
    }

    bool __fastcall BspQuery_Segment_GetFaceIndicesUsingCache(client::BspQuery_Segment* self, void*, const client::CAaBsp& aaBsp,
                                                              const client::CAaBspNode* node)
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
        auto& hitCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::hitFaceSub);
        const uint32_t limit = bind::TestLimit();
        const uint32_t recordSize = bind::g_polyQuery.size;
        const SegmentBox box(self->m_seg);
        constexpr uint32_t kDigestFaces = sizeof(client::CAaBspNodeDigest::m_faceIndices) / sizeof(uint16_t);
        const uint32_t faces = std::min<uint32_t>(digest->m_nFaces, kDigestFaces);

        for (uint32_t k = 0; k < faces; ++k)
        {
            const uint16_t face = digest->m_faceIndices[k];
            uint8_t& flagsByte = bind::FaceFlags(self->m_faces, face, recordSize);
            if ((self->m_faceIgnoreFlags & digest->m_faceFlags[k]) || (self->m_faceIgnoreFlags & flagsByte))
                continue;
            if (IgnoredClass(*self, face, recordSize))
                continue;
            if (testedCount >= limit)
            {
                if (self->m_overflowFlags)
                    *self->m_overflowFlags |= kQueryOverflow;
                break;
            }

            bind::g_testFaces[testedCount] = face;
            ++testedCount;
            flagsByte = static_cast<uint8_t>(flagsByte | kFaceVisited);

            const uint16_t* corners = &digest->m_faceVertexIndices[3 * k];
            const uint32_t outside = box.Outside(digest->m_vertices[corners[0]]) &
                                     box.Outside(digest->m_vertices[corners[1]]) &
                                     box.Outside(digest->m_vertices[corners[2]]);
            if (outside)
                continue;

            float distance = 0.0f;
            if (!intersect(&self->m_ray, digest->m_vertices, corners, &distance, nullptr, kIntersectTolerance))
                continue;
            if (!(distance >= 0.0f && distance <= self->m_maxT))   // NaN never taken
                continue;

            self->m_maxT = distance;
            bind::RecordHit(0, face);
            hitCount = 1;
            const float fraction = distance * self->m_oosegMag;
            *self->m_hitT = fraction > self->m_origHitT ? self->m_origHitT : fraction;
        }
        return true;
    }
}
