// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::GetTrisFromQuery: the hits read from our arrays, up to what the collision pools hold.

// baseline: gen/CMapObjGroup_GetTrisFromQuery.gen.cpp 0x18e5a17bfc277bc5

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CFacet.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
            inline const auto CFacet_ctor = reinterpret_cast<void(__fastcall*)(CFacet*, void*, const C3Vector &, const C3Vector &, const C3Vector &)>(::wxl::offsets::CFacet::ctor_983940);
            inline const auto CMap_TestQueryAdd = reinterpret_cast<void(__cdecl*)(const CFacet &, CImVector, const C44Matrix *)>(::wxl::offsets::CMap::TestQueryAdd);
            inline const auto World_TriData_AllocBatch = reinterpret_cast<World::TriData_Batch *(__stdcall*)(uint32_t, uint32_t)>(::wxl::offsets::World::TriData::AllocBatch_7C7710);
            inline auto& CWorld_enables = *reinterpret_cast<uint32_t*>(::wxl::offsets::CWorld::enables);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
            inline auto& World_TriData_statusFlags = *reinterpret_cast<uint32_t*>(::wxl::offsets::World::TriData::statusFlags);
            inline auto& World_TriData_indexCursor = *reinterpret_cast<uint32_t*>(::wxl::offsets::World::TriData::indexCursor);
            inline uint16_t* const World_TriData_indexPool = reinterpret_cast<uint16_t*>(::wxl::offsets::World::TriData::indexPool);
            inline auto& World_TriData_faceIndexCursor = *reinterpret_cast<uint32_t*>(::wxl::offsets::World::TriData::faceIndexCursor);
            inline uint16_t* const World_TriData_faceIndexPool = reinterpret_cast<uint16_t*>(::wxl::offsets::World::TriData::faceIndexPool);
        }
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    static void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // CMapObjGroup::GetTrisFromQuery (wxl::offsets::CMapObjGroup::GetTrisFromQuery, thiscall).
    void __fastcall CMapObjGroup_GetTrisFromQuery(CMapObjGroup* self, void* /* edx */, World::TriData * triData, BspQuery * query, CMapObjDef * mapObjDef, uint32_t statusFlags)
    {
        if (stock::CWorld_enables & Enable_ShowQuery) {
            for (uint32_t i = 0; i < stock::BspQuery_testFaceSub; i++) {
                uint32_t base = 3 * bind::g_testFaces[i];
                C3Vector c = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base + 2]], mapObjDef->m_mat); return wxl_r; }();
                C3Vector b = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base + 1]], mapObjDef->m_mat); return wxl_r; }();
                C3Vector a = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base]], mapObjDef->m_mat); return wxl_r; }();
                CFacet facet = [&] { CFacet wxl_t; stock::CFacet_ctor(&wxl_t, nullptr, a, b, c); return wxl_t; }();
                CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                *reinterpret_cast<uint32_t*>(&color) = 0x7FFF0000;
                stock::CMap_TestQueryAdd(facet, color, nullptr);
            }

            for (uint32_t i = 0; i < stock::BspQuery_hitFaceSub; i++) {
                uint32_t base = 3 * bind::g_hitFaces[i];
                C3Vector c = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base + 2]], mapObjDef->m_mat); return wxl_r; }();
                C3Vector b = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base + 1]], mapObjDef->m_mat); return wxl_r; }();
                C3Vector a = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, self->m_vertexList[self->m_indices[base]], mapObjDef->m_mat); return wxl_r; }();
                CFacet facet = [&] { CFacet wxl_t; stock::CFacet_ctor(&wxl_t, nullptr, a, b, c); return wxl_t; }();
                CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                *reinterpret_cast<uint32_t*>(&color) = 0x7F00FF00;
                stock::CMap_TestQueryAdd(facet, color, nullptr);
            }
        }

        stock::World_TriData_statusFlags |= statusFlags;

        uint32_t hitCount = stock::BspQuery_hitFaceSub;

        // Past the client's 8,192 hits, as many as the collision pools hold (16,384 faces); more: none, as the client.
        if (!hitCount || hitCount > (bind::g_features.largeLeaves ? 0x4000u : 0x2000u)) {
            return;
        }

        World::TriData_Batch* batch = stock::World_TriData_AllocBatch(3 * hitCount, hitCount);

        if (!batch) {
            return;
        }

        batch->m_def = mapObjDef;

        uint16_t* indices;

        if (stock::World_TriData_indexCursor + 3 * stock::BspQuery_hitFaceSub >= 0xC000) {
            stock::World_TriData_statusFlags |= 1;
            indices = nullptr;
        } else {
            indices = &stock::World_TriData_indexPool[stock::World_TriData_indexCursor];
            stock::World_TriData_indexCursor += 3 * stock::BspQuery_hitFaceSub;
        }

        uint16_t* faceIndices;

        if (stock::World_TriData_faceIndexCursor + stock::BspQuery_hitFaceSub >= 0x4000) {
            stock::World_TriData_statusFlags |= 1;
            faceIndices = nullptr;
        } else {
            faceIndices = &stock::World_TriData_faceIndexPool[stock::World_TriData_faceIndexCursor];
            stock::World_TriData_faceIndexCursor += stock::BspQuery_hitFaceSub;
        }

        batch->m_matrix = &mapObjDef->m_mat;
        batch->m_vertexList = self->m_vertexList;
        batch->m_normalList = self->m_normalList;
        batch->m_faceCount = stock::BspQuery_hitFaceSub;
        batch->m_indexCount = 3 * stock::BspQuery_hitFaceSub;

        // The pools full: the batch stays empty, the client's overflow status already set (it would write through null).
        if (!indices || !faceIndices) {
            batch->m_faceCount = 0;
            batch->m_indexCount = 0;
            return;
        }

        uint16_t* out = indices;

        for (uint32_t i = 0; i < stock::BspQuery_hitFaceSub; i++) {
            uint16_t face = bind::g_hitFaces[i];
            faceIndices[i] = face;

            for (uint32_t j = 0; j < 3; j++) {
                uint16_t index = self->m_indices[3 * face + j];
                *out++ = index;

                if (index < batch->m_minVertexIndex) {
                    batch->m_minVertexIndex = index;
                }

                if (index > batch->m_maxVertexIndex) {
                    batch->m_maxVertexIndex = index;
                }
            }
        }

        batch->m_indices = indices;
        batch->m_faceIndices = faceIndices;
    }
}
