// SPDX-License-Identifier: GPL-3.0-or-later
// The client's BSP queries at a group's face size: a scope around each query entry point, the face readers replaced
// whole, the query's result reader and the debug draws of faces corrected in place (low_level).

#include "native/InstallParts.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"
#include "native/ClientPatches.hpp"
#include "native/Natives.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/BspQuery_Segment.hpp"
#include "wxl/offsets/BspQuery_SegmentLink.hpp"
#include "wxl/offsets/BspQuery_Volume.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::install
{
    namespace
    {
        // A group's faces at their record size (MOPY or MPY2): each BSP query of the client runs inside a scope that
        // gives the faces' size to the face readers (observed, then passed on); the readers replaced whole.
        uint32_t __fastcall GroupIntersect(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                           uint32_t a4, uint32_t a5);
        uint32_t __fastcall GroupTrisSegment(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                             uint32_t a4, uint32_t a5, uint32_t a6);
        uint32_t __fastcall GroupTrisFrustum(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                             uint32_t a4, uint32_t a5);
        uint32_t __fastcall GroupTrisBox(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                         uint32_t a4, uint32_t a5);
        uint32_t __fastcall GroupFacesForLinking(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                                 uint32_t a4, uint32_t a5);

        wxl::Hook<decltype(&GroupIntersect)> g_groupIntersect;
        wxl::Hook<decltype(&GroupTrisSegment)> g_groupTrisSegment;
        wxl::Hook<decltype(&GroupTrisFrustum)> g_groupTrisFrustum;
        wxl::Hook<decltype(&GroupTrisBox)> g_groupTrisBox;
        wxl::Hook<decltype(&GroupFacesForLinking)> g_groupFacesForLinking;

        uint32_t __fastcall GroupIntersect(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                           uint32_t a4, uint32_t a5)
        {
            bind::PolyScope scope(group);
            return g_groupIntersect(group, edx, a1, a2, a3, a4, a5);
        }

        uint32_t __fastcall GroupTrisSegment(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                             uint32_t a4, uint32_t a5, uint32_t a6)
        {
            bind::PolyScope scope(group);
            return g_groupTrisSegment(group, edx, a1, a2, a3, a4, a5, a6);
        }

        uint32_t __fastcall GroupTrisFrustum(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                             uint32_t a4, uint32_t a5)
        {
            bind::PolyScope scope(group);
            return g_groupTrisFrustum(group, edx, a1, a2, a3, a4, a5);
        }

        uint32_t __fastcall GroupTrisBox(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                         uint32_t a4, uint32_t a5)
        {
            bind::PolyScope scope(group);
            return g_groupTrisBox(group, edx, a1, a2, a3, a4, a5);
        }

        uint32_t __fastcall GroupFacesForLinking(client::CMapObjGroup* group, void* edx, uint32_t a1, uint32_t a2, uint32_t a3,
                                                 uint32_t a4, uint32_t a5)
        {
            bind::PolyScope scope(group);
            return g_groupFacesForLinking(group, edx, a1, a2, a3, a4, a5);
        }

        wxl::Hook<decltype(&native::BspQuery_Segment_operator)> g_segmentFace;
        wxl::Hook<decltype(&native::BspQuery_Segment_GetFaceIndicesUsingCache)> g_segmentCache;
        wxl::Hook<decltype(&native::BspQuery_SegmentLink_operator)> g_linkFace;
        wxl::Hook<decltype(&native::BspQuery_SegmentLink_GetFaceIndicesUsingCache)> g_linkCache;
        wxl::Hook<decltype(&native::BspQuery_Volume_operator_007C9B10)> g_boxFace;
        wxl::Hook<decltype(&native::BspQuery_Volume_GetFaceIndicesUsingCache)> g_boxCache;
        wxl::Hook<decltype(&native::BspQuery_Volume_operator_007C7660)> g_frustumFace;
        wxl::Hook<decltype(&native::BspQuery_dtor)> g_queryEnd;
        wxl::Hook<decltype(&native::CAaBspDigestCache_GenerateDigest)> g_digest;
        wxl::Hook<decltype(&native::CMapObjDef_GetGroundType)> g_groundType;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupCollidableFaces)> g_drawCollidable;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupCollisionFaces)> g_drawCollision;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupDetailFaces)> g_drawDetail;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupRenderFaces)> g_drawRender;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupTransFaces)> g_drawTrans;
    }

    /// Every face reader of the client, every query scope and the query's result reader (its faces in our arrays);
    /// false when one is missing (MPY2 groups are then left out: a reader at MOPY's size would misread them). LargeLeaves
    /// is on exactly when this whole part is installed (Install.cpp) and stays so: the hit limit written is the one it
    /// gives on.
    bool InstallWidePolys()
    {
        namespace off = wxl::offsets;
        return g_groupIntersect.Attach("CMapObjGroup::Intersect", off::CMapObjGroup::Intersect, &GroupIntersect) &&
               g_groupTrisSegment.Attach("CMapObjGroup::GetTris (segment)", off::CMapObjGroup::GetTris, &GroupTrisSegment) &&
               g_groupTrisFrustum.Attach("CMapObjGroup::GetTris (frustum)", off::CMapObjGroup::GetTris_7CB180,
                                         &GroupTrisFrustum) &&
               g_groupTrisBox.Attach("CMapObjGroup::GetTris (box)", off::CMapObjGroup::GetTris_7CB7B0, &GroupTrisBox) &&
               g_groupFacesForLinking.Attach("CMapObjGroup::GetFacesForLinking", off::CMapObjGroup::GetFacesForLinking,
                                             &GroupFacesForLinking) &&
               Replace(g_segmentFace, "BspQuery_Segment::operator()", off::BspQuery_Segment::operator_call,
                       &native::BspQuery_Segment_operator) &&
               Replace(g_segmentCache, "BspQuery_Segment::GetFaceIndicesUsingCache",
                       off::BspQuery_Segment::GetFaceIndicesUsingCache, &native::BspQuery_Segment_GetFaceIndicesUsingCache) &&
               Replace(g_linkFace, "BspQuery_SegmentLink::operator()", off::BspQuery_SegmentLink::operator_call,
                       &native::BspQuery_SegmentLink_operator) &&
               Replace(g_linkCache, "BspQuery_SegmentLink::GetFaceIndicesUsingCache",
                       off::BspQuery_SegmentLink::GetFaceIndicesUsingCache,
                       &native::BspQuery_SegmentLink_GetFaceIndicesUsingCache) &&
               Replace(g_boxFace, "BspQuery_Volume<CAaBox>::operator()", off::BspQuery_Volume_CAaBox::operator_call,
                       &native::BspQuery_Volume_operator_007C9B10) &&
               Replace(g_boxCache, "BspQuery_Volume<CAaBox>::GetFaceIndicesUsingCache",
                       off::BspQuery_Volume_CAaBox::GetFaceIndicesUsingCache,
                       &native::BspQuery_Volume_GetFaceIndicesUsingCache) &&
               Replace(g_frustumFace, "BspQuery_Volume<CWFrustum>::operator()",
                       off::BspQuery_Volume_CWFrustum::operator_call, &native::BspQuery_Volume_operator_007C7660) &&
               Replace(g_queryEnd, "BspQuery::~BspQuery", off::BspQuery::dtor, &native::BspQuery_dtor) &&
               Replace(g_digest, "CAaBspDigestCache::GenerateDigest", off::CAaBspDigestCache::GenerateDigest,
                       &native::CAaBspDigestCache_GenerateDigest) &&
               Replace(g_groundType, "CMapObjDef::GetGroundType", off::CMapObjDef::GetGroundType,
                       &native::CMapObjDef_GetGroundType) &&
               Wrap(g_drawCollidable, "CMapObj::RenderGroupCollidableFaces", off::CMapObj::RenderGroupCollidableFaces,
                    &native::CMapObj_RenderGroupCollidableFaces, native::original::CMapObj_RenderGroupCollidableFaces) &&
               Wrap(g_drawCollision, "CMapObj::RenderGroupCollisionFaces", off::CMapObj::RenderGroupCollisionFaces,
                    &native::CMapObj_RenderGroupCollisionFaces, native::original::CMapObj_RenderGroupCollisionFaces) &&
               Wrap(g_drawDetail, "CMapObj::RenderGroupDetailFaces", off::CMapObj::RenderGroupDetailFaces,
                    &native::CMapObj_RenderGroupDetailFaces, native::original::CMapObj_RenderGroupDetailFaces) &&
               Wrap(g_drawRender, "CMapObj::RenderGroupRenderFaces", off::CMapObj::RenderGroupRenderFaces,
                    &native::CMapObj_RenderGroupRenderFaces, native::original::CMapObj_RenderGroupRenderFaces) &&
               Wrap(g_drawTrans, "CMapObj::RenderGroupTransFaces", off::CMapObj::RenderGroupTransFaces,
                    &native::CMapObj_RenderGroupTransFaces, native::original::CMapObj_RenderGroupTransFaces) &&
               Patch("the debug draws' face step", patch::FaceStepSites()) &&
               Patch("CMapObjGroup::GetTrisFromQuery", patch::QueryResultSites(bind::HitLimit()));
    }
}
