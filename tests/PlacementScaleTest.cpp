// SPDX-License-Identifier: GPL-3.0-or-later
// A placement whose matrix carries a uniform scale (translate, rotate, scale, as the terrain extension builds it),
// through Wow.exe's own code: a group's world vertices, a ray hit through CMapObj::Intersect, the bounds the client
// prepares from the root, a doodad made under it; an unscaled placement leaves every byte as the client makes it.

#include "Check.hpp"
#include "StockImage.hpp"
#include "WmoFixture.hpp"

#include "bind/Placement.hpp"

#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSHashTable.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    namespace bind = wxl_modern_wmo::bind;
    using namespace fixture;
    using test::Check;

    void __cdecl StubAllocVertArray(void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }
    void __fastcall StubGenLiquidVerts(CMapObjGroup*, void*) {}
    void __fastcall StubHandleAntiportal(CMapObjGroup*, void*) {}
    void* __stdcall StubAlloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(size ? size : 1, 1); }
    int32_t __stdcall StubFree(void* p, const char*, int32_t, uint32_t)
    {
        std::free(p);
        return 1;
    }
    void* __cdecl StubLoadTexture(const char*) { return reinterpret_cast<void*>(1); }
    size_t __cdecl StubPrintf(char* out, size_t size, const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        const int n = std::vsnprintf(out, size, format, args);
        va_end(args);
        return n < 0 ? 0 : static_cast<size_t>(n);
    }

    // What Wow.exe's PrepareMapObjDef and CreateDoodadDef allocate and link, from fixed pools.
    CMapObjDefGroup g_defGroups[16];
    uint32_t g_defGroupsMade = 0;
    CMapObjDefGroup* __cdecl StubAllocDefGroup()
    {
        CMapObjDefGroup* group = &g_defGroups[g_defGroupsMade++ % 16];
        std::memset(group, 0, sizeof *group);
        return group;
    }
    CMapBaseObjLink g_links[16];
    uint32_t g_linksMade = 0;
    CMapBaseObjLink* __cdecl StubAllocLink(CMapBaseObj* owner)
    {
        CMapBaseObjLink* link = &g_links[g_linksMade++ % 16];
        std::memset(link, 0, sizeof *link);
        link->m_owner = owner;
        return link;
    }
    CMapDoodadDef g_doodad;
    CMapDoodadDef* __cdecl StubAllocDoodadDef()
    {
        std::memset(&g_doodad, 0, sizeof g_doodad);
        return &g_doodad;
    }
    void* __fastcall StubHashPtr(void*, void*, uint32_t, void*) { return nullptr; }
    void __fastcall StubHashInsert(void*, void*, void*, uint32_t, void*) {}
    void __fastcall StubLinkToTail(void*, void*, void*) {}
    void* __fastcall StubCreateModel(void*, void*, const char*, uint32_t) { return nullptr; }

    using Load = void(__fastcall*)(CMapObj*, void*);
    using Create = void(__fastcall*)(CMapObjGroup*, void*);
    using Rotate = void(__fastcall*)(C44Matrix*, void*, float);
    using Scale = void(__fastcall*)(C44Matrix*, void*, float);
    using Inverse = C44Matrix*(__fastcall*)(const C44Matrix*, void*, C44Matrix*);
    using Prepare = void(__cdecl*)(CMapObjDef*, CMapObj*);
    using MakeDoodad = CMapDoodadDef*(__cdecl*)(uint32_t, SMODoodadDef*, char*, uint32_t, C44Matrix*, uint16_t);
    using Intersect = bool(__fastcall*)(CMapObj*, void*, C3Vector&, C3Vector&, float*, uint32_t, uint32_t, uint32_t, int32_t*);

    C3Vector Mul(const C3Vector& v, const C44Matrix& m)
    {
        return {v.x * m.a0 + v.y * m.b0 + v.z * m.c0 + m.d0, v.x * m.a1 + v.y * m.b1 + v.z * m.c1 + m.d1,
                v.x * m.a2 + v.y * m.b2 + v.z * m.c2 + m.d2};
    }
    bool Close(float a, float b, float tolerance = 1e-4f) { return std::fabs(a - b) <= tolerance * (1.0f + std::fabs(b)); }
    bool Close(const C3Vector& a, const C3Vector& b) { return Close(a.x, b.x) && Close(a.y, b.y) && Close(a.z, b.z); }

    /// A def placed as the terrain extension places one: Wow.exe's translation and rotations, then C44Matrix::Scale;
    /// the inverse undoes both (Wow.exe's AffineInverse of the rotation, its columns divided by the scale).
    void Place(CMapObjDef& def, CMapObj* root, float s)
    {
        std::memset(&def, 0, sizeof def);
        def.m_position = {100.0f, -50.0f, 20.0f};
        C44Matrix& m = def.m_mat;
        m.a0 = m.b1 = m.c2 = m.d3 = 1.0f;
        m.d0 = def.m_position.x, m.d1 = def.m_position.y, m.d2 = def.m_position.z;
        reinterpret_cast<Rotate>(off::C44Matrix::RotateAroundZ)(&m, nullptr, 0.7f + 3.1415927f);
        reinterpret_cast<Rotate>(off::C44Matrix::RotateAroundY)(&m, nullptr, 0.2f);
        reinterpret_cast<Rotate>(off::C44Matrix::RotateAroundX)(&m, nullptr, -0.1f);
        reinterpret_cast<Inverse>(off::C44Matrix::AffineInverse)(&m, nullptr, &def.m_invMat);
        if (s != 1.0f)
        {
            reinterpret_cast<Scale>(off::C44Matrix::Scale_4C1BF0)(&m, nullptr, s);
            C44Matrix& i = def.m_invMat;
            for (float* row : {&i.a0, &i.b0, &i.c0, &i.d0})
                row[0] /= s, row[1] /= s, row[2] /= s;
        }
        auto& list = def.m_mapObjDefGroupLinkList;
        list.m_linkoffset = offsetof(CMapBaseObjLink, m_refLink);
        list.m_terminator.m_prevLink = &list.m_terminator;
        list.m_terminator.m_next = reinterpret_cast<CMapBaseObjLink*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
        def.m_owner = root;
    }

    /// A box root and group (half-size 2) through Wow.exe's Load and Create; the root's box set in its header.
    CMapObj& BoxRoot()
    {
        static Bytes rootFile = MakeRoot(false, false, false, 1), groupFile = MakeBox(Layout::Client);
        static CMapObj root;
        static CMapObjGroup group;
        std::memset(&root, 0, sizeof root);
        std::memset(&group, 0, sizeof group);
        root.m_pWmoData = rootFile.data();
        root.m_wmoFileSize = static_cast<int32_t>(rootFile.size());
        auto& groups = root.m_mapObjGroupList;
        groups.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
        groups.m_terminator.m_prevLink = &groups.m_terminator;
        groups.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&groups.m_terminator) | 1);
        group.m_parent = &root;
        group.m_filePtr = groupFile.data();
        group.m_fileSize = static_cast<int32_t>(groupFile.size());
        root.m_mapObjGroupArray[0] = &group;
        root.m_isGroupLoaded = 1;
        reinterpret_cast<Load>(off::CMapObj::Load)(&root, nullptr);
        reinterpret_cast<Load>(off::CMapObj::CreateMaterials)(&root, nullptr);
        reinterpret_cast<Create>(off::CMapObjGroup::Create)(&group, nullptr);
        // The box the client keeps from the header once the root is in (what CMapObj::GetBounds hands back).
        root.m_bbox = {{-2, -2, -2}, {2, 2, 2}};
        return root;
    }

    /// The def as the extension's hooks leave it after the client prepared it.
    void Prepared(CMapObjDef& def, CMapObj* root)
    {
        reinterpret_cast<Prepare>(off::CMap::PrepareMapObjDef)(&def, root);
        bind::ScaleBounds(&def);
    }

    CMapObjDefGroup* FirstGroup(CMapObjDef& def)
    {
        auto& groups = def.m_defGroups;
        return groups.m_count == 0xFFFFFFFFu ? groups.m_dynamic.m_data[0] : groups.m_inline[0];
    }

    void Vertices(CMapObj& root)
    {
        const float s = 0.75f;
        static CMapObjDef plain, scaled;
        Place(plain, &root, 1.0f);
        Place(scaled, &root, s);
        const CMapObjGroup& group = *root.m_mapObjGroupArray[0];
        bool same = group.m_vertexListCount == 8;
        for (int32_t i = 0; i < group.m_vertexListCount; ++i)
        {
            const C3Vector v = group.m_vertexList[i];
            same = same && Close(Mul(v, scaled.m_mat), Mul(C3Vector{v.x * s, v.y * s, v.z * s}, plain.m_mat));
        }
        Check(same, "a group's world vertices: each the file's vertex times the scale, then the placement");
    }

    void Ray(CMapObj& root)
    {
        for (float s : {1.0f, 0.5f, 2.0f})
        {
            static CMapObjDef def;
            Place(def, &root, s);
            // Along the box's own z axis in the world, from 20 yards out through its centre.
            const float len = std::sqrt(def.m_mat.c0 * def.m_mat.c0 + def.m_mat.c1 * def.m_mat.c1 + def.m_mat.c2 * def.m_mat.c2);
            const C3Vector dir{def.m_mat.c0 / len, def.m_mat.c1 / len, def.m_mat.c2 / len};
            const C3Vector c = def.m_position;
            const C3Vector start{c.x + 20 * dir.x, c.y + 20 * dir.y, c.z + 20 * dir.z};
            const C3Vector end{c.x - 20 * dir.x, c.y - 20 * dir.y, c.z - 20 * dir.z};
            C3Vector ls = Mul(start, def.m_invMat), le = Mul(end, def.m_invMat);
            float t = 1.0f;
            int32_t face = -1;
            const bool hit = reinterpret_cast<Intersect>(off::CMapObj::Intersect)(&root, nullptr, ls, le, &t, 0, 0, 0, &face);
            // The face at the box's local z = 2 lies 2 * s yards from the centre.
            char what[160];
            std::snprintf(what, sizeof what, "scale %g: Wow.exe's ray query through the inverse hits the box %g yards out", s, 2 * s);
            Check(hit && Close(t, (20.0f - 2.0f * s) / 40.0f), what);
        }
    }

    void Bounds(CMapObj& root)
    {
        const float s = 2.0f;
        static CMapObjDef plain, scaled;
        Place(plain, &root, 1.0f);
        Place(scaled, &root, s);
        Prepared(plain, &root);
        const CMapObjDefGroup plainGroup = *FirstGroup(plain);
        Prepared(scaled, &root);
        const CMapObjDefGroup& scaledGroup = *FirstGroup(scaled);
        // The world box of the scaled cube: its eight corners through the unscaled placement.
        CAaBox want{{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
        for (int i = 0; i < 8; ++i)
        {
            const C3Vector p = Mul({(i & 1) ? 2 * s : -2 * s, (i & 2) ? 2 * s : -2 * s, (i & 4) ? 2 * s : -2 * s}, plain.m_mat);
            want.b = {std::min(want.b.x, p.x), std::min(want.b.y, p.y), std::min(want.b.z, p.z)};
            want.t = {std::max(want.t.x, p.x), std::max(want.t.y, p.y), std::max(want.t.z, p.z)};
        }
        Check(Close(scaled.m_bbox.b, want.b) && Close(scaled.m_bbox.t, want.t),
              "the client's prepared box: the root's box through the scaled instance");
        Check(Close(scaled.m_sphere.r, plain.m_sphere.r * s) && Close(scaled.m_sphere.c, plain.m_sphere.c) &&
                  Close(scaledGroup.m_sphere.r, plainGroup.m_sphere.r * s),
              "the prepared spheres: the root's and each group's radius times the scale, the centres where they were");
    }

    void Doodad(CMapObj& root)
    {
        const float s = 0.5f;
        static CMapObjDef plain, scaled;
        Place(plain, &root, 1.0f);
        Place(scaled, &root, s);
        SMODoodadDef placement{};
        placement.m_position = {3.0f, -1.0f, 4.0f};
        placement.m_orientation = {0.0f, 0.0f, 0.0f, 1.0f};
        placement.m_scale = 1.5f;
        char name[] = "world\\doodad.m2";
        CMapDoodadDef* doodad =
            reinterpret_cast<MakeDoodad>(off::CMap::CreateDoodadDef_7BEF40)(1, &placement, name, 1, &scaled.m_mat, 0);
        bind::ScaleDoodad(doodad, placement.m_scale, scaled.m_mat);
        const C3Vector want = Mul({3.0f * s, -1.0f * s, 4.0f * s}, plain.m_mat);
        Check(doodad && Close(doodad->m_position, want), "a doodad's world position: its place in the file times the scale");
        Check(doodad && Close(doodad->m_scale, 1.5f * s) && Close(bind::MatrixScale(doodad->m_mat), 1.5f * s),
              "a doodad's own scale times the instance's, in its matrix and its scale (its bounding sphere)");
        const float before = doodad->m_scale;
        bind::ScaleDoodad(doodad, placement.m_scale, scaled.m_mat);
        Check(doodad->m_scale == before, "a doodad already sized is left as it is (the client hands back an existing one)");
    }

    void Unchanged(CMapObj& root)
    {
        {
            static CMapObjDef a, b;
            Place(a, &root, 1.0f);
            Place(b, &root, 1.0f);
            reinterpret_cast<Prepare>(off::CMap::PrepareMapObjDef)(&a, &root);
            Prepared(b, &root);
            const bool prepared = std::memcmp(&a.m_bbox, &b.m_bbox, sizeof a.m_bbox) == 0 &&
                                  std::memcmp(&a.m_sphere, &b.m_sphere, sizeof a.m_sphere) == 0 &&
                                  std::memcmp(&a.m_mat, &b.m_mat, 2 * sizeof a.m_mat) == 0 &&
                                  std::memcmp(&FirstGroup(a)->m_sphere, &FirstGroup(b)->m_sphere, sizeof(CAaSphere)) == 0 &&
                                  std::memcmp(&FirstGroup(a)->m_bbox, &FirstGroup(b)->m_bbox, sizeof(CAaBox)) == 0;
            SMODoodadDef placement{};
            placement.m_orientation = {0.0f, 0.0f, 0.0f, 1.0f};
            placement.m_scale = 1.25f;
            char name[] = "world\\doodad.m2";
            CMapDoodadDef* doodad =
                reinterpret_cast<MakeDoodad>(off::CMap::CreateDoodadDef_7BEF40)(1, &placement, name, 1, &b.m_mat, 0);
            const CMapDoodadDef before = *doodad;
            bind::ScaleDoodad(doodad, placement.m_scale, b.m_mat);
            const bool doodadSame = std::memcmp(&before, doodad, sizeof before) == 0;
            char what[160];
            std::snprintf(what, sizeof what, "an unscaled placement: its prepared bounds and its doodads byte for byte the client's");
            Check(prepared && doodadSame, what);
        }
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (argument or WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(&StubAllocVertArray));
    stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(&StubGenLiquidVerts));
    stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&StubHandleAntiportal));
    stock::Stub(off::CMap::LoadTexture, reinterpret_cast<const void*>(&StubLoadTexture));
    stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&StubAlloc));
    stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&StubFree));
    stock::Stub(off::SStrPrintf, reinterpret_cast<const void*>(&StubPrintf));
    stock::Stub(off::CMap::AllocMapObjDefGroup, reinterpret_cast<const void*>(&StubAllocDefGroup));
    stock::Stub(off::CMap::AllocBaseObjLink, reinterpret_cast<const void*>(&StubAllocLink));
    CMapObj& root = BoxRoot();
    Vertices(root);
    Ray(root);
    Bounds(root);
    // CreateDoodadDef's services last: the hash, the doodad list and the model scene, none of them needed here.
    stock::Stub(off::CMap::AllocDoodadDef, reinterpret_cast<const void*>(&StubAllocDoodadDef));
    stock::Stub(off::TSHashTable_CMapDoodadDef_HASHKEY_DWORD::Ptr, reinterpret_cast<const void*>(&StubHashPtr));
    stock::Stub(off::TSHashTable_T_TKey::Insert_7BEA70, reinterpret_cast<const void*>(&StubHashInsert));
    stock::Stub(off::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail,
                reinterpret_cast<const void*>(&StubLinkToTail));
    stock::Stub(off::CM2Scene::CreateModel, reinterpret_cast<const void*>(&StubCreateModel));
    Doodad(root);
    Unchanged(root);
    return test::Result();
}
