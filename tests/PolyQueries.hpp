// SPDX-License-Identifier: GPL-3.0-or-later
// Wow.exe's own BSP queries over a group (CMapObj::Intersect, CMapObjGroup::GetTris over a box), with Wow.exe's face
// readers or the natives in their place, its digest cache on or off; the faces a box query finds recorded.

#pragma once

#include "StockImage.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"
#include "native/Natives.hpp"

#include "wxl/Common.hpp"
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/BspQuery_Segment.hpp"
#include "wxl/offsets/BspQuery_SegmentLink.hpp"
#include "wxl/offsets/BspQuery_Volume.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/free/G.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace polyq
{
    namespace off = wxl::offsets;
    using namespace wxl_modern_wmo::client;

    /// The face readers every BSP query of a group runs, and their native copies.
    struct Reader
    {
        uintptr_t at;
        const void* native;
    };
    inline const Reader kReaders[] = {
        {off::BspQuery_Segment::operator_call, reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_Segment_operator)},
        {off::BspQuery_Segment::GetFaceIndicesUsingCache,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_Segment_GetFaceIndicesUsingCache)},
        {off::BspQuery_SegmentLink::operator_call,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_SegmentLink_operator)},
        {off::BspQuery_SegmentLink::GetFaceIndicesUsingCache,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_SegmentLink_GetFaceIndicesUsingCache)},
        {off::BspQuery_Volume_CAaBox::operator_call,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_Volume_operator_007C9B10)},
        {off::BspQuery_Volume_CAaBox::GetFaceIndicesUsingCache,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_Volume_GetFaceIndicesUsingCache)},
        {off::BspQuery_Volume_CWFrustum::operator_call,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_Volume_operator_007C7660)},
        {off::BspQuery::dtor, reinterpret_cast<const void*>(&wxl_modern_wmo::native::BspQuery_dtor)},
        {off::CAaBspDigestCache::GenerateDigest,
         reinterpret_cast<const void*>(&wxl_modern_wmo::native::CAaBspDigestCache_GenerateDigest)},
    };

    /// The natives in place of Wow.exe's face readers (their faces in our arrays), or Wow.exe's own back.
    inline bool g_natives = false;
    inline void UseNatives(bool on)
    {
        g_natives = on;
        for (const Reader& r : kReaders)
            on ? wxl::stock::Stub(r.at, r.native) : wxl::stock::Unstub(r.at);
    }

    /// Wow.exe's digest cache of BSP leaves (null in a process the client did not start): one of its own, emptied,
    /// or none.
    inline void UseDigestCache(bool on)
    {
        static auto* cache = static_cast<CAaBspDigestCache*>(std::calloc(1, sizeof(CAaBspDigestCache)));
        if (cache)
            std::memset(cache, 0, sizeof(CAaBspDigestCache));
        *reinterpret_cast<CAaBspDigestCache**>(off::g_BspDigestCache) = on ? cache : nullptr;
    }

    /// The faces the last box query found: CMapObjGroup::GetTrisFromQuery recording BspQuery's hit faces (from our
    /// arrays under the natives, else Wow.exe's).
    inline std::vector<uint16_t> g_recorded;
    inline void __fastcall Record(CMapObjGroup*, void*, void*, void*, void*, uint32_t)
    {
        const auto count = *reinterpret_cast<const uint32_t*>(off::BspQuery::hitFaceSub);
        const auto* faces = g_natives ? wxl_modern_wmo::bind::g_hitFaces : reinterpret_cast<const uint16_t*>(off::BspQuery::hitFaces);
        g_recorded.assign(faces, faces + std::min<uint32_t>(count, g_natives ? wxl_modern_wmo::bind::kQueryFaces : 0x2000));
    }
    inline void RecordBoxQueries() { wxl::stock::Stub(off::CMapObjGroup::GetTrisFromQuery, reinterpret_cast<const void*>(&Record)); }

    /// Wow.exe's box query (CMapObjGroup::GetTris 0x007CB7B0) in `box`, no face ignored; false on a fault.
    inline bool RawBoxTris(CMapObjGroup* group, const CAaBox* box)
    {
        using Fn = uint32_t(__fastcall*)(CMapObjGroup*, void*, const CAaBox*, uint32_t, uint32_t, void*, void*);
        WXL_SEH_TRY(wxl::seh::Catch::Any)
        {
            reinterpret_cast<Fn>(off::CMapObjGroup::GetTris_7CB7B0)(group, nullptr, box, 0, 0, nullptr, nullptr);
        }
        WXL_SEH_EXCEPT
        {
            return false;
        }
        return true;
    }

    /// The faces Wow.exe's box query finds in `box` inside a query scope of the group; sorted.
    inline bool BoxTris(CMapObjGroup* group, const CAaBox& box, std::vector<uint16_t>& faces)
    {
        wxl_modern_wmo::bind::PolyScope scope(group);
        g_recorded.clear();
        if (!RawBoxTris(group, &box))
            return false;
        faces = g_recorded;
        std::sort(faces.begin(), faces.end());
        return true;
    }

    struct Hit
    {
        bool hit = false;
        float t = 1.0f;
        int32_t face = -1;
        bool operator==(const Hit& o) const { return hit == o.hit && t == o.t && face == o.face; }
    };

    /// Wow.exe's ray query (CMapObj::Intersect) from start to end over one group, no face ignored; false on a fault.
    inline bool RawRay(CMapObj* root, uint32_t group, C3Vector* start, C3Vector* end, Hit* out)
    {
        using Fn = bool(__fastcall*)(CMapObj*, void*, C3Vector&, C3Vector&, float*, uint32_t, uint32_t, uint32_t, int32_t*);
        WXL_SEH_TRY(wxl::seh::Catch::Any)
        {
            out->hit = reinterpret_cast<Fn>(off::CMapObj::Intersect)(root, nullptr, *start, *end, &out->t, 0, 0, group, &out->face);
        }
        WXL_SEH_EXCEPT
        {
            return false;
        }
        return true;
    }

    /// The same inside a query scope of the group.
    inline bool Ray(CMapObj* root, uint32_t group, C3Vector start, C3Vector end, Hit& out)
    {
        wxl_modern_wmo::bind::PolyScope scope(root->m_mapObjGroupArray[group]);
        out = {};
        return RawRay(root, group, &start, &end, &out);
    }

    /// Rays through a group's box on its three axes at three offsets each way: their hits, or false on a fault.
    inline bool AxisRays(CMapObj* root, uint32_t group, std::vector<Hit>& out)
    {
        const CAaBox& b = root->m_mapObjGroupArray[group]->m_bbox;
        const C3Vector mid{(b.b.x + b.t.x) / 2, (b.b.y + b.t.y) / 2, (b.b.z + b.t.z) / 2};
        const C3Vector half{(b.t.x - b.b.x) / 2 + 1, (b.t.y - b.b.y) / 2 + 1, (b.t.z - b.b.z) / 2 + 1};
        out.clear();
        for (int axis = 0; axis < 3; ++axis)
            for (float o : {-0.3f, 0.0f, 0.25f})
                for (float dir : {1.0f, -1.0f})
                {
                    C3Vector s = mid, e = mid;
                    float* sv = &s.x;
                    float* ev = &e.x;
                    const float* h = &half.x;
                    sv[axis] = (&mid.x)[axis] + dir * h[axis];
                    ev[axis] = (&mid.x)[axis] - dir * h[axis];
                    const int other = (axis + 1) % 3;
                    sv[other] += o * h[other], ev[other] += o * h[other];
                    Hit hit;
                    if (!Ray(root, group, s, e, hit))
                        return false;
                    out.push_back(hit);
                }
        return true;
    }
}
