// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::Load. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <cmath>
#include <new>
#include <typeinfo>

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
        }
    }

    // CMapObj::Load, Wow.exe 0x007D7470 (thiscall).
    void __fastcall CMapObj_Load(CMapObj* self, void* /* edx */)
    {
        SIffChunk* chunk = reinterpret_cast<SIffChunk*>(static_cast<uint8_t*>(self->m_pWmoData) + 12);
        self->m_header = reinterpret_cast<SMOHeader*>(&chunk->m_data);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_textureNameList = reinterpret_cast<char*>(&chunk->m_data);
        self->m_texturesSize = chunk->m_size;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_materialList = reinterpret_cast<SMOMaterial*>(&chunk->m_data);
        self->m_materialsCount = chunk->m_size / sizeof(SMOMaterial);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_groupNameList = reinterpret_cast<char*>(&chunk->m_data);
        self->m_groupNameSize = chunk->m_size;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_groupInfo = reinterpret_cast<SMOGroupInfo*>(&chunk->m_data);
        self->m_groupInfoCount = chunk->m_size / sizeof(SMOGroupInfo);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_skybox = reinterpret_cast<char*>(&chunk->m_data);

        if (!self->m_skybox[0]) {
            self->m_skybox = nullptr;
        }

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);

        if (!self->m_skybox) {
            for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_groupInfoCount); i++) {
                self->m_groupInfo[i].m_flags &= ~0x40000;
            }
        }

        self->m_portalVertexList = reinterpret_cast<C3Vector*>(&chunk->m_data);
        self->m_planeVertCount = chunk->m_size / sizeof(C3Vector);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_portalList = reinterpret_cast<SMOPortal*>(&chunk->m_data);
        self->m_portalsCount = chunk->m_size / sizeof(SMOPortal);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);

        for (int32_t i = 0; i < self->m_portalsCount; i++) {
            if (std::isnan(static_cast<double>(self->m_portalList[i].m_plane.d))) {
                self->m_portalList[i].m_plane.n.x = 0.0f;
                self->m_portalList[i].m_plane.n.y = 0.0f;
                self->m_portalList[i].m_plane.n.z = 1.0f;
                self->m_portalList[i].m_plane.d = 800000.0f;
            }
        }

        self->m_portalRefList = reinterpret_cast<SMOPortalRef*>(&chunk->m_data);
        self->m_portalRefCount = chunk->m_size / sizeof(SMOPortalRef);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_visBlockVertList = reinterpret_cast<C3Vector*>(&chunk->m_data);
        self->m_visBlockVertCount = chunk->m_size / sizeof(C3Vector);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_visBlockList = reinterpret_cast<SMOVisibleBlock*>(&chunk->m_data);
        self->m_visBlockCount = chunk->m_size / sizeof(SMOVisibleBlock);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_lightList = reinterpret_cast<SMOLight*>(&chunk->m_data);
        self->m_ligtsCount = chunk->m_size / sizeof(SMOLight);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_doodadSetList = reinterpret_cast<SMODoodadSet*>(&chunk->m_data);
        self->m_doodadSetCount = chunk->m_size / sizeof(SMODoodadSet);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_doodadNameList = reinterpret_cast<char*>(&chunk->m_data);
        self->m_doodadNameSize = chunk->m_size;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_doodadDefList = reinterpret_cast<SMODoodadDef*>(&chunk->m_data);
        self->m_doodadDefCount = chunk->m_size / sizeof(SMODoodadDef);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_fogList = reinterpret_cast<SMOFog*>(&chunk->m_data);
        self->m_fogsCount = chunk->m_size / sizeof(SMOFog);

        uint8_t* end = static_cast<uint8_t*>(self->m_pWmoData) + self->m_wmoFileSize;
        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);

        if (reinterpret_cast<uint8_t*>(chunk) < end && chunk->m_token == 0x4D435650) {
            self->m_convexVolumePlanes = reinterpret_cast<C4Plane*>(&chunk->m_data);
            self->m_convexVolumePlaneCount = chunk->m_size / sizeof(C4Plane);
        }
    }
}
