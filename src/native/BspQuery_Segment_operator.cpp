// SPDX-License-Identifier: GPL-3.0-or-later
// One face of a BSP leaf in a segment query (the nearest face a segment crosses), when the leaf has no digest. The
// face is left alone when its bits (MOPY's flags and material bytes, MPY2's flags byte) share one with the query's
// ignore flags, or when its material class (opaque: no material or a material without blending; blended otherwise) is
// one the query ignores. Once the test limit is reached, such a face only sets the overflow bit of the word the query
// points at. Otherwise it is recorded in our test list, marked visited (0x80) at the group's face record size and
// intersected with the query's ray; a crossing no nearer than zero and no farther than the best one so far makes it
// the query's single hit, the caller's segment fraction set from its distance.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"

#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/NTempest.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        constexpr uint8_t kFaceVisited = 0x80;         ///< flags byte: tested by the current query
        constexpr uint16_t kIgnoreBlended = 0x100;     ///< m_faceIgnoreFlags: faces of a blended material left alone
        constexpr uint16_t kIgnoreOpaque = 0x200;      ///< m_faceIgnoreFlags: faces without material or blending left alone
        constexpr int32_t kQueryOverflow = 0x1;        ///< set in *m_overflowFlags when the test limit stops a face

        constexpr float kIntersectTolerance = 0.002f;

        /// NTempest::Intersect (cdecl): whether the ray crosses the triangle of `vertices` named by three `corners`,
        /// with its distance along the ray.
        using IntersectFn = bool(__cdecl*)(const client::C3Ray* ray, const client::C3Vector* vertices, const uint16_t* corners,
                                           float* distance, client::C2Vector* uv, float tolerance);

        /// Whether the query ignores the face's material class. The root's material list is not read for a face
        /// without material.
        bool IgnoredClass(const client::BspQuery_Segment& query, uint16_t face, uint32_t recordSize)
        {
            const uint32_t material = bind::FaceMaterial(query.m_faces, face, recordSize, bind::g_polyQuery.materials);
            const bool opaque = bind::NoMaterial(material, recordSize) || query.m_materials[material].m_blendMode == 0;
            return (query.m_faceIgnoreFlags & (opaque ? kIgnoreOpaque : kIgnoreBlended)) != 0;
        }
    }

    void __fastcall BspQuery_Segment_operator(client::BspQuery_Segment* self, void*, uint16_t face)
    {
        const uint32_t recordSize = bind::g_polyQuery.size;
        if (self->m_faceIgnoreFlags & bind::FaceFlags(self->m_faces, face, recordSize))
            return;
        if (IgnoredClass(*self, face, recordSize))
            return;

        auto& testedCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::testFaceSub);
        if (testedCount >= bind::TestLimit())
        {
            if (self->m_overflowFlags)
                *self->m_overflowFlags |= kQueryOverflow;
            return;
        }

        bind::g_testFaces[testedCount] = face;
        ++testedCount;
        bind::FaceFlags(self->m_faces, face, recordSize) |= kFaceVisited;

        const auto intersect = reinterpret_cast<IntersectFn>(wxl::offsets::NTempest::Intersect_983490);
        const uint16_t* corners = self->m_indices + 3u * face;
        float distance = 0.0f;
        if (!intersect(&self->m_ray, self->m_vertexList, corners, &distance, nullptr, kIntersectTolerance))
            return;
        if (!(distance >= 0.0f && distance <= self->m_maxT))   // NaN never taken
            return;

        self->m_maxT = distance;
        bind::RecordHit(0, face);
        *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::hitFaceSub) = 1;
        const float fraction = distance * self->m_oosegMag;
        *self->m_hitT = fraction > self->m_origHitT ? self->m_origHitT : fraction;
    }
}
