// SPDX-License-Identifier: GPL-3.0-or-later
// Map objects read as the client reads them, for the tests of what a renderer is told: a root's file through the native
// CMapObj::Load and CreateMaterials, a group's through the native CMapObjGroup::Create, with Wow.exe's own changes of what they
// hold; a placement and the client's sorted list of the groups in view.

#pragma once

#include "Check.hpp"
#include "StockImage.hpp"

#include "bind/Census.hpp"
#include "bind/FileCheck.hpp"
#include "bind/LevelBuild.hpp"
#include "bind/Liquids.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "building/Buildings.hpp"
#include "building/Lamps.hpp"
#include "draw/Config.hpp"
#include "draw/DecalCache.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#pragma clang diagnostic ignored "-Winvalid-offsetof"   // a game structure at its known offsets

namespace building_load
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    namespace native = wxl_modern_wmo::native;
    namespace bind = wxl_modern_wmo::bind;
    namespace building = wxl_modern_wmo::building;
    using namespace wxl_modern_wmo::client;
    using Bytes = std::vector<uint8_t>;

    inline ModernWmoDiagnosticsSettings g_settings;

    /// The files of the client's archives a test reads through its file layer; any other name is there, empty.
    inline std::function<Bytes(const char*)> g_archive;
    struct OpenFile
    {
        Bytes data;
        size_t at = 0;
    };
    inline uint32_t g_opened = 0, g_open = 0;   // those with something in them: in all, and not closed yet
    inline OpenFile* const g_empty = reinterpret_cast<OpenFile*>(1);
    inline int32_t __stdcall Open(const char* name, void** file)
    {
        Bytes data = g_archive ? g_archive(name) : Bytes{};
        *file = data.empty() ? g_empty : (++g_opened, ++g_open, new OpenFile{std::move(data)});
        return 1;
    }
    inline int32_t __stdcall Close(void* file)
    {
        if (file != g_empty)
            --g_open, delete static_cast<OpenFile*>(file);
        return 1;
    }
    inline uint32_t __stdcall FileSize(void* file, uint32_t*) { return file == g_empty ? 0 : static_cast<uint32_t>(static_cast<OpenFile*>(file)->data.size()); }
    inline uint32_t __stdcall Seek(void* file, int32_t to, uint32_t*, uint32_t)
    {
        return file == g_empty ? 0 : static_cast<uint32_t>(static_cast<OpenFile*>(file)->at = static_cast<uint32_t>(to));
    }
    inline int32_t __stdcall ReadFrom(void* file, void* to, uint32_t size, uint32_t* read, void*, uint32_t)
    {
        *read = 0;
        if (file == g_empty)
            return 0;
        auto& f = *static_cast<OpenFile*>(file);
        *read = static_cast<uint32_t>(std::min<size_t>(size, f.data.size() - std::min(f.at, f.data.size())));
        if (*read)   // nothing past the end
            std::memcpy(to, &f.data[f.at], *read), f.at += *read;
        return 1;
    }
    inline void* __stdcall Alloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(size ? size : 1, 1); }
    inline int32_t __stdcall Free(void*, const char*, int32_t, uint32_t) { return 1; }   // the files are the test's
    inline void* __cdecl LoadTexture(const char*) { return reinterpret_cast<void*>(0x1000); }
    inline void __cdecl HandleClose(void*) {}
    inline void* __cdecl HandleDuplicate(void* handle) { return handle; }
    inline void __cdecl AllocVertArray(void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }
    inline void __fastcall NoLiquid(CMapObjGroup*, void*) {}
    inline void __fastcall NoAntiportal(CMapObjGroup*, void*) {}
    inline bool LiquidsKnown(uint32_t) { return true; }

    /// The client's file layer and memory stood in for, its shaders on, the module followed as the installer starts it.
    inline void Install()
    {
        stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&Open));
        stock::Stub(off::SFileCloseFile, reinterpret_cast<const void*>(&Close));
        stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&FileSize));
        stock::Stub(off::SFile::SetFilePointer, reinterpret_cast<const void*>(&Seek));
        stock::Stub(off::SFileReadFile, reinterpret_cast<const void*>(&ReadFrom));
        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&Alloc));
        stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&Free));
        stock::Stub(off::CMap::LoadTexture, reinterpret_cast<const void*>(&LoadTexture));
        stock::Stub(off::HandleClose, reinterpret_cast<const void*>(&HandleClose));
        stock::Stub(off::HandleDuplicate, reinterpret_cast<const void*>(&HandleDuplicate));
        stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(&AllocVertArray));
        stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(&NoLiquid));
        stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(&NoAntiportal));
        // The native of each material, as the installer has it.
        stock::Stub(off::CMapObj::CreateMaterial, reinterpret_cast<const void*>(&native::CMapObj_CreateMaterial));
        *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders) = 1;
        *reinterpret_cast<uint32_t*>(off::CWorld::enables) |= 0x100;
        bind::SetLiquidCheck(&LiquidsKnown);
        wxl_modern_wmo::draw::Follow(nullptr, &g_settings);
        building::Start();
    }

    /// A root and its groups; freed as the client's frees are observed (native/Install.cpp).
    struct Object
    {
        Bytes file;
        std::unique_ptr<CMapObj> root = std::make_unique<CMapObj>();
        std::vector<std::pair<std::unique_ptr<CMapObjGroup>, Bytes>> groups, levels;

        Object(const char* name, Bytes bytes) : file(std::move(bytes))
        {
            root->m_pWmoData = file.data();
            root->m_wmoFileSize = static_cast<int32_t>(file.size());
            std::strncpy(root->m_wmoName, name, sizeof root->m_wmoName - 1);
            auto& list = root->m_mapObjGroupList;
            list.m_linkoffset = offsetof(CMapObjGroup, m_asyncLoadLink);
            list.m_terminator.m_prevLink = &list.m_terminator;
            list.m_terminator.m_next = reinterpret_cast<CMapObjGroup*>(reinterpret_cast<uintptr_t>(&list.m_terminator) | 1);
            native::CMapObj_Load(root.get(), nullptr);
            if (bind::SideOf(root.get()))
                native::CMapObj_CreateMaterials(root.get(), nullptr);
            // CMapObj::PostloadCallback: the client's ambient colour, then the newer client's in its place.
            root->m_argbColor = {};
            root->m_isGroupLoaded = 1;
        }
        Object(const Object&) = delete;
        ~Object()
        {
            building::RootFreed(root.get());
            building::lamps::RootFreed(root.get());
            for (auto* list : {&groups, &levels})
                for (auto& [group, bytes] : *list)
                    if (group)
                        Freed(group.get());
            bind::census::RootFreed(root.get());
            bind::ReleaseRoot(root.get());
        }
        static void Freed(CMapObjGroup* group)
        {
            wxl_modern_wmo::draw::ForgetDecals(group);
            bind::census::GroupFreed(group);
            building::GroupFreed(group);
        }

        /// A group made from its file at `index` of the root (again: the same object, as a freed address the client gives again).
        CMapObjGroup& Group(uint32_t index, Bytes bytes)
        {
            if (index >= groups.size())
                groups.resize(index + 1);
            auto& [group, held] = groups[index];
            if (!group)
                group = std::make_unique<CMapObjGroup>();
            else
                Freed(group.get());
            std::memset(static_cast<void*>(group.get()), 0, sizeof *group);
            held = std::move(bytes);
            group->m_parent = root.get();
            group->m_filePtr = held.data();
            group->m_fileSize = static_cast<int32_t>(held.size());
            root->m_mapObjGroupArray[index] = group.get();
            native::CMapObjGroup_Create(group.get(), nullptr);
            return *group;
        }

        /// A far level of the group at `index`, as the store of levels has the client make it; `why`: its refusal, or null.
        CMapObjGroup& Level(uint32_t index, Bytes bytes, const char** why = nullptr)
        {
            auto& [group, held] = levels.emplace_back(std::make_unique<CMapObjGroup>(), std::move(bytes));
            std::memset(static_cast<void*>(group.get()), 0, sizeof *group);
            group->m_parent = root.get();
            group->m_filePtr = held.data();
            group->m_fileSize = static_cast<int32_t>(held.size());
            const bind::LevelScope scope(index);
            native::CMapObjGroup_Create(group.get(), nullptr);
            if (why)
                *why = scope.Refusal();
            return *group;
        }
    };

    /// A placement of an object with so many placed groups, turned a quarter about z, scaled, and moved.
    struct Placement
    {
        CMapObjDef def{};
        std::vector<CMapObjDefGroup> placed;
        CMapBaseObjLink link{};

        Placement(Object& object, uint32_t groups, float x = 0.0f, float scale = 1.0f, uint32_t doodadSet = 0) : placed(groups)
        {
            def.m_owner = object.root.get();
            def.m_doodadSet = static_cast<int32_t>(doodadSet);
            Put(x, scale);
            link.m_ref = &def;
            for (uint32_t i = 0; i < groups; ++i)
            {
                placed[i].m_groupNum = i;
                *(reinterpret_cast<CMapBaseObjLink**>(&placed[i].m_parentLinkList) + 2) = &link;
            }
        }
        Placement(const Placement&) = delete;
        ~Placement() { building::PlaceFreed(&def), building::lamps::PlaceFreed(&def); }

        void Put(float x, float scale)
        {
            const float m[16] = {0, scale, 0, 0, -scale, 0, 0, 0, 0, 0, scale, 0, x, 20, 30, 1};
            const float back = 1.0f / scale;
            const float inverse[16] = {0, -back, 0, 0, back, 0, 0, 0, 0, 0, back, 0, -20 * back, x * back, -30 * back, 1};
            std::memcpy(&def.m_mat, m, sizeof m);
            std::memcpy(&def.m_invMat, inverse, sizeof inverse);
        }
    };

    /// The client's sorted list of the placed groups in view: these, in this order.
    inline void InView(const std::vector<CMapObjDefGroup*>& placed)
    {
        struct List
        {
            ptrdiff_t link;
            uintptr_t previous, first;
        };
        auto& list = *reinterpret_cast<List*>(off::CWorldScene::s_sortedMapObjDefGroups);
        const uintptr_t end = reinterpret_cast<uintptr_t>(&list.previous) | 1;
        list.link = offsetof(CMapObjDefGroup, m_sortTableLink);
        list.first = placed.empty() ? end : reinterpret_cast<uintptr_t>(placed[0]);
        for (size_t i = 0; i < placed.size(); ++i)
            placed[i]->m_sortTableLink.m_next = i + 1 < placed.size() ? placed[i + 1] : reinterpret_cast<CMapObjDefGroup*>(end);
    }

    /// A frame of the client's map object pass, nothing drawn.
    inline void Pass()
    {
        building::PassBegin();
        building::PassEnd();
    }
}
