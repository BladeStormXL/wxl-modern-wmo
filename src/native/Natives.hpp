// SPDX-License-Identifier: GPL-3.0-or-later
// The native copies of the client's map object functions, with Wow.exe's own conventions and parameters.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    // The root: its chunks by tag, its materials.
    void __fastcall CMapObj_Load(gen::CMapObj* self, void* edx);
    void __fastcall CMapObj_CreateMaterials(gen::CMapObj* self, void* edx);
    void __fastcall CMapObj_CreateMaterial(gen::CMapObj* self, void* edx, uint8_t texture);
    void __fastcall CMapObj_CreateMaterialAt(gen::CMapObj* self, void* edx, uint32_t texture);

    // The groups: read by GFID name, made by tag, their batches, their lighting.
    void __fastcall CMapObj_ReadGroup(gen::CMapObj* self, void* edx, uint32_t index, bool preLoad);
    void __fastcall CMapObjGroup_Create(gen::CMapObjGroup* self, void* edx);
    void __fastcall CMapObjGroup_CreateDataPointers(gen::CMapObjGroup* self, void* edx, gen::SIffChunk* dataChunk);
    void __fastcall CMapObjGroup_CreateOptionalDataPointers(gen::CMapObjGroup* self, void* edx, gen::SIffChunk* dataChunk);
    bool __cdecl CMapObj_CullBatch(gen::SMOBatch* batch);
    void __cdecl CMap_PrepareMapObjDefs(bool addToScene);
    void __cdecl CMapObj_CreateRefs(gen::CMapObj* mapObj, gen::CMapObjGroup* mapObjGroup, gen::CMapObjDef* mapObjDef,
                                    gen::CMapObjDefGroup* mapObjDefGroup);
    void __fastcall CMapDoodadDef_SelectLights(gen::CMapDoodadDef* self, void* edx, gen::CM2Lighting* lighting);
    void __cdecl CWorldScene_RenderHorizon();

    // The draws that read a batch's material.
    void __fastcall CMapObj_UnifiedRender(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_InteriorRender(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_ExteriorRender(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupColorTex(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __cdecl CMapObj_RenderMapObjGroupsColor(gen::CMapObjGroup** groups, uint32_t count, gen::C44Matrix** matrices,
                                                 const gen::C44Matrix* world, int32_t* a5);
    void __cdecl CMapObj_RenderMapObjGroupsShadowMap(void* groups, uint32_t count, void* groupData,
                                                     const gen::C44Matrix& translation, gen::CFrustum& frustum);

    gen::CMapObjGroup* __fastcall CMapObj_AttenTransVerts(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group);
    bool __fastcall CMapObjGroup_QueryLighting(gen::CMapObjGroup* self, void* edx, const gen::C3Vector& point, uint16_t face,
                                               gen::CImVector* color, uint8_t* flag);

    // The face readers of every BSP query of a group, at the record size of the faces walked (MOPY or MPY2).
    void __fastcall BspQuery_Segment_operator(gen::BspQuery_Segment* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_Segment_GetFaceIndicesUsingCache(gen::BspQuery_Segment* self, void* edx, const gen::CAaBsp& aaBsp,
                                                              const gen::CAaBspNode* node);
    void __fastcall BspQuery_SegmentLink_operator(gen::BspQuery_SegmentLink* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_SegmentLink_GetFaceIndicesUsingCache(gen::BspQuery_SegmentLink* self, void* edx,
                                                                  const gen::CAaBsp& aaBsp, const gen::CAaBspNode* node);
    void __fastcall BspQuery_Volume_operator_007C9B10(gen::BspQuery_Volume_CAaBox* self, void* edx, uint16_t face);
    bool __fastcall BspQuery_Volume_GetFaceIndicesUsingCache(gen::BspQuery_Volume_CAaBox* self, void* edx,
                                                             const gen::CAaBsp& aaBsp, const gen::CAaBspNode* node);
    void __fastcall BspQuery_Volume_operator_007C7660(gen::BspQuery_Volume_CWFrustum* self, void* edx, uint16_t face);
    void __fastcall BspQuery_dtor(gen::BspQuery* self, void* edx);
    void __fastcall CMapObjGroup_GetTrisFromQuery(gen::CMapObjGroup* self, void* edx, gen::World::TriData* triData, gen::BspQuery* query,
                                                  gen::CMapObjDef* mapObjDef, uint32_t statusFlags);
    void __fastcall CAaBspDigestCache_GenerateDigest(gen::CAaBspDigestCache* self, void* edx, gen::CAaBspNodeDigest* digest,
                                                     const gen::CAaBsp& bsp, const gen::CAaBspNode* node, gen::SMOPoly* faces,
                                                     const gen::C3Vector* vertices, const uint16_t* faceVertexIndices);
    int32_t __fastcall CMapObjDef_GetGroundType(gen::CMapObjDef* self, void* edx, uint32_t groupNum, uint16_t faceIndex);

    // The debug draws of a group's faces by their flags.
    void __stdcall CMapObj_RenderGroupCollidableFaces(gen::CMapObjGroup* mapObjGroup);
    void __fastcall CMapObj_RenderGroupCollisionFaces(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupDetailFaces(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupRenderFaces(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
    void __fastcall CMapObj_RenderGroupTransFaces(gen::CMapObj* self, void* edx, gen::CMapObjGroup* group, uint32_t index);
}
