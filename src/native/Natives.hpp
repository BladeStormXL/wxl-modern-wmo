// SPDX-License-Identifier: GPL-3.0-or-later
// The native functions in place of the client's map object functions, with Wow.exe's own conventions and parameters:
// whole copies, or wraps that pass on to the client's own (their originals below).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    // The root: its chunks by tag, its materials (a wrap).
    void __fastcall CMapObj_Load(client::CMapObj* self, void* edx);
    void __fastcall CMapObj_CreateMaterials(client::CMapObj* self, void* edx);
    void __fastcall CMapObj_CreateMaterial(client::CMapObj* self, void* edx, uint8_t texture);
    void __fastcall CMapObj_CreateMaterialAt(client::CMapObj* self, void* edx, uint32_t texture);

    // The groups: read by GFID name (a wrap), made by tag, their batches (CullBatch: a wrap), their lighting (SelectLights:
    // a wrap).
    void __fastcall CMapObj_ReadGroup(client::CMapObj* self, void* edx, uint32_t index, bool preLoad);
    /// The name CMap::SafeOpen opens for the client's ReadGroup: a newer group's GFID name in place of the client's own
    /// name while CMapObj_ReadGroup has the client read it by that name, else `name` itself.
    const char* ReadGroupFileName(const char* name);
    void __fastcall CMapObjGroup_Create(client::CMapObjGroup* self, void* edx);
    void __fastcall CMapObjGroup_CreateDataPointers(client::CMapObjGroup* self, void* edx, client::SIffChunk* dataChunk);
    void __fastcall CMapObjGroup_CreateOptionalDataPointers(client::CMapObjGroup* self, void* edx, client::SIffChunk* dataChunk);
    bool __cdecl CMapObj_CullBatch(client::SMOBatch* batch);
    void __cdecl CMap_PrepareMapObjDefs(bool addToScene);
    void __cdecl CMapObj_CreateRefs(client::CMapObj* mapObj, client::CMapObjGroup* mapObjGroup, client::CMapObjDef* mapObjDef,
                                    client::CMapObjDefGroup* mapObjDefGroup);
    void __fastcall CMapDoodadDef_SelectLights(client::CMapDoodadDef* self, void* edx, client::CM2Lighting* lighting);
    void __cdecl CWorldScene_RenderHorizon();

    // The draws that read a batch's material.
    void __fastcall CMapObj_UnifiedRender(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_InteriorRender(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_ExteriorRender(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupColorTex(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __cdecl CMapObj_RenderMapObjGroupsColor(client::CMapObjGroup** groups, uint32_t count, client::C44Matrix** matrices,
                                                 const client::C44Matrix* world, int32_t* a5);
    void __cdecl CMapObj_RenderMapObjGroupsShadowMap(void* groups, uint32_t count, void* groupData,
                                                     const client::C44Matrix& translation, client::CFrustum& frustum);

    bool __fastcall CMapObjGroup_QueryLighting(client::CMapObjGroup* self, void* edx, const client::C3Vector& point, uint16_t face,
                                               client::CImVector* color, uint8_t* flag);

    // The face readers of every BSP query of a group, at the record size of the faces walked (MOPY or MPY2).
    void __fastcall BspQuery_Segment_operator(client::BspQuery_Segment* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_Segment_GetFaceIndicesUsingCache(client::BspQuery_Segment* self, void* edx, const client::CAaBsp& aaBsp,
                                                              const client::CAaBspNode* node);
    void __fastcall BspQuery_SegmentLink_operator(client::BspQuery_SegmentLink* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_SegmentLink_GetFaceIndicesUsingCache(client::BspQuery_SegmentLink* self, void* edx,
                                                                  const client::CAaBsp& aaBsp, const client::CAaBspNode* node);
    void __fastcall BspQuery_Volume_operator_007C9B10(client::BspQuery_Volume_CAaBox* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_Volume_GetFaceIndicesUsingCache(client::BspQuery_Volume_CAaBox* self, void* edx,
                                                             const client::CAaBsp& aaBsp, const client::CAaBspNode* node);
    void __fastcall BspQuery_Volume_operator_007C7660(client::BspQuery_Volume_CWFrustum* self, void* edx, uint16_t face);
    void __fastcall BspQuery_dtor(client::BspQuery* self, void* edx);
    void __fastcall CMapObjGroup_GetTrisFromQuery(client::CMapObjGroup* self, void* edx, client::World::TriData* triData, client::BspQuery* query,
                                                  client::CMapObjDef* mapObjDef, uint32_t statusFlags);
    void __fastcall CAaBspDigestCache_GenerateDigest(client::CAaBspDigestCache* self, void* edx, client::CAaBspNodeDigest* digest,
                                                     const client::CAaBsp& bsp, const client::CAaBspNode* node, client::SMOPoly* faces,
                                                     const client::C3Vector* vertices, const uint16_t* faceVertexIndices);
    int32_t __fastcall CMapObjDef_GetGroundType(client::CMapObjDef* self, void* edx, uint32_t groupNum, uint16_t faceIndex);

    // The debug draws of a group's faces by their flags.
    void __stdcall CMapObj_RenderGroupCollidableFaces(client::CMapObjGroup* mapObjGroup);
    void __fastcall CMapObj_RenderGroupCollisionFaces(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupDetailFaces(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupRenderFaces(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupTransFaces(client::CMapObj* self, void* edx, client::CMapObjGroup* group, uint32_t index);

    /// The client's functions the wraps pass on to (each defined beside its wrap): Wow.exe's own addresses until the
    /// installer points them at the hooks' trampolines.
    namespace original
    {
        extern decltype(&native::CMapObj_CreateMaterials) CMapObj_CreateMaterials;
        extern decltype(&native::CMapObj_ReadGroup) CMapObj_ReadGroup;
        extern decltype(&native::CMapObj_CullBatch) CMapObj_CullBatch;
        extern decltype(&native::CMapDoodadDef_SelectLights) CMapDoodadDef_SelectLights;
    }
}
