// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::QueryLighting: a group without vertex colours (a newer group may have none) lit by its root's
// ambient colour, as a face outside the group is; a face's flags read at its group's record size (MOPY or MPY2).

// baseline: gen/CMapObjGroup_QueryLighting.gen.cpp 0xdb3f6e7206d2788a

#include "gen/Types.gen.hpp"
#include "bind/Polys.hpp"
#include "native/Natives.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto C3Vector_MajorAxis = reinterpret_cast<C3Vector_EAxis(__fastcall*)(C3Vector*, void*)>(::wxl::offsets::C3Vector::MajorAxis);
            inline uint32_t (*const CMapObjGroup_s_axisPairs)[2] = reinterpret_cast<uint32_t(*)[2]>(::wxl::offsets::CMapObjGroup::QueryLighting::s_axisPairs);
        }
    }

    // CMapObjGroup::QueryLighting (wxl::offsets::CMapObjGroup::QueryLighting_, thiscall).
    bool __fastcall CMapObjGroup_QueryLighting(CMapObjGroup* self, void* /* edx */, const C3Vector & point, uint16_t face, CImVector * color, uint8_t * flag)
    {
        if (face >= static_cast<uint32_t>(self->m_polyListSize) || !self->m_colorVertexList) {
            *color = self->m_parent->m_argbColor;
            *flag = 0;
            return true;
        }

        // STATIC: wxl::offsets::CMapObjGroup::QueryLighting::s_axisPairs
        // s_axisPairs: Wow.exe's own static

        const uint16_t* indices = &self->m_indices[3 * face];
        const C3Vector& p0 = self->m_vertexList[indices[0]];
        const C3Vector& p1 = self->m_vertexList[indices[1]];
        const C3Vector& p2 = self->m_vertexList[indices[2]];
        float ax = p2.x - p0.x;
        float ay = p2.y - p0.y;
        float az = p2.z - p0.z;
        float bx = p1.x - p0.x;
        float by = p1.y - p0.y;
        float bz = p1.z - p0.z;
        C3Vector normal = C3Vector(by * az - bz * ay, bz * ax - az * bx, ay * bx - ax * by);
        uint32_t axis = stock::C3Vector_MajorAxis((C3Vector*)(&(normal)), nullptr);
        uint32_t i = stock::CMapObjGroup_s_axisPairs[axis][0];
        uint32_t j = stock::CMapObjGroup_s_axisPairs[axis][1];

        const float* v0 = &p0.x;
        const float* v1 = &p1.x;
        const float* v2 = &p2.x;
        const float* pt = &point.x;
        float e1i = v1[i] - v0[i];
        float e2i = v2[i] - v0[i];
        float di = pt[i] - v0[i];
        float e1j = v1[j] - v0[j];
        float e2j = v2[j] - v0[j];
        float inv = 1.0f / (e2j * e1i - e1j * e2i);
        float dj = pt[j] - v0[j];
        float u = (e2j * di - e2i * dj) * inv;
        float w = inv * (e1i * dj - di * e1j);

        int32_t weight1 = static_cast<int32_t>(u * 256.0f);
        int32_t weight2 = static_cast<int32_t>(w * 256.0f);
        int32_t weight0 = 256 - weight2 - weight1;

        if (weight1 < 0) {
            int32_t d = weight2 * weight1 / (weight2 + weight0);
            weight0 += weight1 - d;
            weight2 += d;
            weight1 = 0;
        }

        if (weight2 < 0) {
            int32_t d = weight2 * weight1 / (weight0 + weight1);
            weight1 += d;
            weight0 += weight2 - d;
            weight2 = 0;
        }

        if (weight0 < 0) {
            int32_t d = weight0 * weight1 / (weight2 + weight1);
            weight2 += weight0 - d;
            weight1 += d;
            weight0 = 0;
        }

        const CImVector* colors = self->m_colorVertexList;
        color->a = static_cast<uint8_t>((weight1 * colors[indices[1]].a + weight0 * colors[indices[0]].a + weight2 * colors[indices[2]].a) >> 8);
        color->r = static_cast<uint8_t>((weight0 * colors[indices[0]].r + weight1 * colors[indices[1]].r + weight2 * colors[indices[2]].r) >> 8);
        color->g = static_cast<uint8_t>((weight1 * colors[indices[1]].g + weight0 * colors[indices[0]].g + weight2 * colors[indices[2]].g) >> 8);
        color->b = static_cast<uint8_t>((weight1 * colors[indices[1]].b + weight0 * colors[indices[0]].b + weight2 * colors[indices[2]].b) >> 8);

        uint32_t r = 2 * color->r;
        uint32_t g = 2 * color->g;
        uint32_t b = 2 * color->b;
        CMapObj* parent = self->m_parent;

        if (parent->m_header->m_flags & 0x2) {
            r += parent->m_argbColor.r;
            g += parent->m_argbColor.g;
            b += parent->m_argbColor.b;
        }

        color->r = r >= 0xFF ? 0xFF : static_cast<uint8_t>(r);
        color->g = g >= 0xFF ? 0xFF : static_cast<uint8_t>(g);
        color->b = b >= 0xFF ? 0xFF : static_cast<uint8_t>(b);
        *flag = bind::FaceFlags(self->m_polyList, face, bind::PolySize(self)) & 0x1;
        return true;
    }
}
