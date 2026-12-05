// SPDX-License-Identifier: GPL-3.0-or-later
// One face of a BSP leaf in a segment link query (nearest interior and ground faces along a segment), when the leaf
// has no digest: a face whose flags byte (read at the group's face record size) shares a bit with the query's ignore
// flags, or met once the test limit is reached, is left alone; otherwise it is recorded in our test list, marked
// visited (0x80) and intersected with the query's ray, and by its flags may become the nearest interior face, the
// nearest ground face, or both.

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
        // A face's flags byte (SMOPoly::m_flags; the low byte of MPY2's u16).
        constexpr uint8_t kFaceVisited = 0x80;     ///< tested by the current query
        constexpr uint8_t kFaceRender = 0x20;      ///< F_RENDER: an interior and a ground face
        constexpr uint8_t kFaceCollision = 0x08;   ///< F_COLLISION: an interior face
        constexpr uint8_t kFaceDetail = 0x04;      ///< F_DETAIL: a ground face

        constexpr float kIntersectTolerance = 0.002f;

        /// NTempest::Intersect (cdecl): whether the ray crosses the triangle of `vertices` named by three `corners`,
        /// with its distance along the ray.
        using IntersectFn = bool(__cdecl*)(const client::C3Ray* ray, const client::C3Vector* vertices, const uint16_t* corners,
                                           float* distance, client::C2Vector* uv, float tolerance);
    }

    void __fastcall BspQuery_SegmentLink_operator(client::BspQuery_SegmentLink* self, void*, uint16_t face)
    {
        uint8_t& flagsByte = bind::FaceFlags(self->m_faces, face, bind::g_polyQuery.size);
        const uint8_t flags = flagsByte;
        if (self->m_faceIgnoreFlags & flags)
            return;

        auto& testedCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::testFaceSub);
        if (testedCount >= bind::TestLimit())
            return;

        bind::g_testFaces[testedCount] = face;
        ++testedCount;
        flagsByte = static_cast<uint8_t>(flags | kFaceVisited);

        const auto intersect = reinterpret_cast<IntersectFn>(wxl::offsets::NTempest::Intersect_983490);
        const uint16_t* corners = self->m_indices + 3u * face;
        float distance = 0.0f;
        if (!intersect(&self->m_ray, self->m_vertexList, corners, &distance, nullptr, kIntersectTolerance))
            return;
        if (!(distance >= 0.0f))   // negative, or not a number
            return;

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
}
