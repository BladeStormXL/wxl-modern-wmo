// SPDX-License-Identifier: GPL-3.0-or-later
// CAaBspDigestCache::GenerateDigest: a leaf's face flags read at the record size of the faces walked.

// baseline: gen/CAaBspDigestCache_GenerateDigest.gen.cpp 0xd28aa99e4aa8cf48

#include "gen/Types.gen.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
        }
    }

    // CAaBspDigestCache::GenerateDigest (wxl::offsets::CAaBspDigestCache::GenerateDigest, thiscall).
    void __fastcall CAaBspDigestCache_GenerateDigest(CAaBspDigestCache* self, void* /* edx */, CAaBspNodeDigest * digest, const CAaBsp & bsp, const CAaBspNode * node, SMOPoly * faces, const C3Vector * vertices, const uint16_t * faceVertexIndices)
    {
        uint16_t slots[1024];
        uint16_t hash[1024];

        memset(digest, 0, sizeof(*digest));
        digest->m_node = node;
        digest->m_status = 0;
        digest->m_nVertices = 0;
        digest->m_nFaces = 0;
        memset(hash, 0xFF, sizeof(hash));

        if (node->m_nFaces > sizeof(digest->m_faceIndices) / sizeof(digest->m_faceIndices[0])) {
            digest->m_status = 1;
            return;
        }

        const uint16_t* faceIndices = &bsp.m_nodeFaceIndices[node->m_faceStart];

        for (int32_t i = 0; i < node->m_nFaces; i++) {
            uint16_t face = faceIndices[i];
            digest->m_faceIndices[i] = face;
            const uint16_t* indices = &faceVertexIndices[face * 3];

            for (int32_t j = 0; j < 3; j++) {
                uint16_t vertex = indices[j];
                int32_t index = vertex & 0x3FF;
                int32_t found = -1;

                do {
                    if (hash[index] == vertex) {
                        found = index;
                    } else if (hash[index] == 0xFFFF) {
                        if (digest->m_nVertices >= sizeof(digest->m_vertices) / sizeof(digest->m_vertices[0])) {
                            digest->m_status = 2;
                            return;
                        }

                        digest->m_vertices[digest->m_nVertices] = vertices[vertex];
                        digest->m_vertexIndices[digest->m_nVertices] = vertex;
                        slots[index] = digest->m_nVertices;
                        hash[index] = vertex;
                        digest->m_nVertices++;
                        found = index;
                    } else {
                        index = (index + 1) & 0x3FF;
                    }
                } while (found < 0);

                digest->m_faceVertexIndices[digest->m_nFaces * 3 + j] = slots[found];
            }

            digest->m_faceFlags[digest->m_nFaces] = bind::FaceFlags(faces, face, bind::g_polyQuery.size) & ~0x80;
            digest->m_nFaces++;
        }
    }
}
