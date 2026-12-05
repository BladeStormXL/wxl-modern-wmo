// SPDX-License-Identifier: GPL-3.0-or-later
// The digest of one BSP leaf of a group: the whole digest zeroed, then the leaf's faces in leaf order with their flags
// byte (read at the group's face record size, without the visited mark 0x80) and a compact copy of the vertices they
// use, numbered by first use, each face naming its three local vertices. A leaf of more than 300 faces gets status 1
// and nothing else; a leaf needing more than 450 local vertices gets status 2, the digest kept as far as it was built.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::native
{
    namespace
    {
        constexpr uint8_t kFaceVisited = 0x80;   ///< flags byte: the mark of a running query, never kept in a digest

        // CAaBspNodeDigest::m_status.
        constexpr uint8_t kDigestValid = 0;
        constexpr uint8_t kDigestTooManyFaces = 1;
        constexpr uint8_t kDigestTooManyVertices = 2;

        constexpr uint32_t kDigestFaces = sizeof(client::CAaBspNodeDigest::m_faceIndices) / sizeof(uint16_t);
        constexpr uint32_t kDigestVertices = sizeof(client::CAaBspNodeDigest::m_vertexIndices) / sizeof(uint16_t);
        static_assert(kDigestFaces == 300 && kDigestVertices == 450);
        static_assert(sizeof(client::CAaBspNodeDigest) == 0x2460);

        /// The local vertex of each group vertex already in a digest: open addressing over twice the digest's room,
        /// a slot holding a local vertex plus one (0 for an empty slot), its group vertex read back from the digest.
        class LocalVertices
        {
        public:
            explicit LocalVertices(const client::CAaBspNodeDigest& digest) : m_digest(digest) {}

            /// The slot of `vertex`: the one holding it, or the empty one where it would go.
            uint32_t Slot(uint16_t vertex) const
            {
                uint32_t at = (vertex * 0x9E3779B1u) >> (32 - kBits);
                while (m_slots[at] && m_digest.m_vertexIndices[m_slots[at] - 1] != vertex)
                    at = (at + 1) & (kSlots - 1);
                return at;
            }

            /// The local vertex in a slot, false for an empty slot.
            bool Find(uint32_t slot, uint16_t& local) const
            {
                if (!m_slots[slot])
                    return false;
                local = static_cast<uint16_t>(m_slots[slot] - 1);
                return true;
            }

            void Put(uint32_t slot, uint16_t local) { m_slots[slot] = static_cast<uint16_t>(local + 1); }

        private:
            static constexpr uint32_t kBits = 10;
            static constexpr uint32_t kSlots = 1u << kBits;
            static_assert(kSlots >= 2 * kDigestVertices);

            const client::CAaBspNodeDigest& m_digest;
            uint16_t m_slots[kSlots] = {};
        };
    }

    void __fastcall CAaBspDigestCache_GenerateDigest(client::CAaBspDigestCache*, void*, client::CAaBspNodeDigest* digest,
                                                     const client::CAaBsp& bsp, const client::CAaBspNode* node, client::SMOPoly* faces,
                                                     const client::C3Vector* vertices, const uint16_t* faceVertexIndices)
    {
        std::memset(digest, 0, sizeof *digest);
        digest->m_node = node;
        if (node->m_nFaces > kDigestFaces)
        {
            digest->m_status = kDigestTooManyFaces;
            return;
        }

        const uint32_t recordSize = bind::g_polyQuery.size;
        const uint16_t* leafFaces = bsp.m_nodeFaceIndices + node->m_faceStart;
        LocalVertices locals(*digest);

        for (uint32_t k = 0; k < node->m_nFaces; ++k)
        {
            const uint16_t face = leafFaces[k];
            digest->m_faceIndices[k] = face;
            for (uint32_t corner = 0; corner < 3; ++corner)
            {
                const uint16_t vertex = faceVertexIndices[3u * face + corner];
                const uint32_t slot = locals.Slot(vertex);
                uint16_t local;
                if (!locals.Find(slot, local))
                {
                    if (digest->m_nVertices >= kDigestVertices)
                    {
                        digest->m_status = kDigestTooManyVertices;
                        return;
                    }
                    local = digest->m_nVertices;
                    digest->m_vertices[local] = vertices[vertex];
                    digest->m_vertexIndices[local] = vertex;
                    ++digest->m_nVertices;
                    locals.Put(slot, local);
                }
                digest->m_faceVertexIndices[3 * k + corner] = local;
            }
            const uint8_t flags = static_cast<uint8_t>(bind::FaceFlags(faces, face, recordSize) & ~kFaceVisited);
            digest->m_faceFlags[k] = flags;   // its high byte zero
            ++digest->m_nFaces;
        }
        digest->m_status = kDigestValid;
    }
}
