// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::AttenTransVerts. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C3Ray.hpp"
#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/NTempest.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto NTempest_Intersect_00982FB0 = reinterpret_cast<bool(__cdecl*)(const C3Ray &, const C4Plane &, float *, C3Vector *, float)>(::wxl::offsets::NTempest::Intersect_982FB0);
            inline const auto C3Ray_FromStartEnd = reinterpret_cast<C3Ray*(__cdecl*)(C3Ray*, const C3Vector &, const C3Vector &, bool)>(::wxl::offsets::C3Ray::FromStartEnd);
            inline const auto NTempest_Intersect_009830D0 = reinterpret_cast<bool(__cdecl*)(const C3Vector &, const C3Vector *, uint32_t, C3Vector_EAxis)>(::wxl::offsets::NTempest::Intersect_9830D0);
            inline const auto C3Vector_MajorAxis = reinterpret_cast<C3Vector_EAxis(__fastcall*)(C3Vector*, void*)>(::wxl::offsets::C3Vector::MajorAxis);
            inline const auto NTempest_DistanceFromPolygonEdge = reinterpret_cast<float(__cdecl*)(const C3Vector &, const C3Vector *, uint32_t)>(::wxl::offsets::NTempest::DistanceFromPolygonEdge);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
    {
        self->x = x;
        self->y = y;
        self->z = z;
    }

    // CMapObj::AttenTransVerts, Wow.exe 0x007D78C0 (thiscall).
    CMapObjGroup * __fastcall CMapObj_AttenTransVerts(CMapObj* self, void* /* edx */, CMapObjGroup * group)
    {
        group->m_unkLoadedFlag |= 0x2;

        if (!group->m_transparencyBatchesCount) {
            return group;
        }

        uint32_t vertexEnd = group->m_batchList[group->m_transparencyBatchesCount - 1].m_vertexEnd;

        for (uint32_t i = 0; i <= vertexEnd; i++) {
            C3Vector& vert = group->m_vertexList[i];
            CImVector& color = group->m_colorVertexList[i];
            float atten = 0.0f;

            if (group->m_portalCount) {
                uint32_t p;

                for (p = 0; p < static_cast<uint32_t>(group->m_portalCount); p++) {
                    SMOPortalRef& ref = self->m_portalRefList[p + group->m_portalStart];
                    SMOPortal& portal = self->m_portalList[ref.m_portalIndex];
                    C3Vector onPlane = vert;
                    float side = portal.m_plane.n.z * vert.z + portal.m_plane.n.y * vert.y + portal.m_plane.n.x * vert.x + portal.m_plane.d;

                    if (side > 0.001f) {
                        C3Vector end = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, vert.x - portal.m_plane.n.x, vert.y - portal.m_plane.n.y, vert.z - portal.m_plane.n.z); return wxl_t; }();
                        stock::NTempest_Intersect_00982FB0([&] { C3Ray wxl_r; stock::C3Ray_FromStartEnd(&wxl_r, vert, end, false); return wxl_r; }(), portal.m_plane, nullptr, &onPlane, 0.01f);
                    } else if (side < -0.001f) {
                        C3Vector end = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, portal.m_plane.n.x + vert.x, portal.m_plane.n.y + vert.y, portal.m_plane.n.z + vert.z); return wxl_t; }();
                        stock::NTempest_Intersect_00982FB0([&] { C3Ray wxl_r; stock::C3Ray_FromStartEnd(&wxl_r, vert, end, false); return wxl_r; }(), portal.m_plane, nullptr, &onPlane, 0.01f);
                    }

                    C3Vector* portalVerts = &self->m_portalVertexList[portal.m_startVertex];
                    float dist;

                    if (stock::NTempest_Intersect_009830D0(onPlane, portalVerts, portal.m_count, stock::C3Vector_MajorAxis((C3Vector*)(&(portal.m_plane.n)), nullptr))) {
                        dist = portal.m_plane.n.z * vert.z + portal.m_plane.n.y * vert.y + portal.m_plane.n.x * vert.x + portal.m_plane.d;

                        if (ref.m_side != 1) {
                            dist = dist * -1.0f;
                        }
                    } else {
                        dist = stock::NTempest_DistanceFromPolygonEdge(vert, portalVerts, portal.m_count);
                    }

                    if (self->m_groupInfo[ref.m_groupIndex].m_flags & 0x48) {
                        if (dist < 0.0f) {
                            dist = 0.0f;
                        }

                        float weight = 1.0f - dist * 0.15f;

                        if (weight > 0.001f) {
                            atten = weight + atten;
                        }
                    } else if (dist > -1.0f && dist < 1.0f) {
                        atten = 0.0f;
                        break;
                    }
                }

                if (p == static_cast<uint32_t>(group->m_portalCount)) {
                    if (atten <= 0.001f) {
                        atten = 0.0f;
                    } else if (atten > 1.0f) {
                        atten = 1.0f;
                    }
                }
            }

            color.r = static_cast<uint8_t>(atten * (127.0f - color.r) + color.r);
            color.g = static_cast<uint8_t>(color.g + (127.0f - color.g) * atten);
            color.b = static_cast<uint8_t>(color.b + (127.0f - color.b) * atten);
            color.a = static_cast<uint8_t>(atten * 255.0f);
        }

        return group;
    }
}
