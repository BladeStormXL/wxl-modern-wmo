// SPDX-License-Identifier: GPL-3.0-or-later
// The client's map object functions replaced whole by the native ones or wrapped by them, group by group (low_level).

#include "native/Install.hpp"

#include "native/InstallParts.hpp"

#include "bind/Ambient.hpp"
#include "bind/Census.hpp"
#include "bind/DoodadLight.hpp"
#include "bind/Features.hpp"
#include "bind/Polys.hpp"
#include "bind/RootSide.hpp"
#include "building/Buildings.hpp"
#include "building/Lamps.hpp"
#include "draw/BatchCull.hpp"
#include "draw/Config.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/DrawStats.hpp"
#include "draw/GreenWatch.hpp"
#include "draw/MapLights.hpp"
#include "draw/NonPow2.hpp"
#include "draw/PassTrace.hpp"
#include "draw/DecalCache.hpp"
#include "draw/Programs.hpp"
#include "draw/Streams.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"
#include "lod/Environment.hpp"
#include "lod/Fade.hpp"
#include "lod/LodSettings.hpp"
#include "lod/Store.hpp"
#include "minimap/Inside.hpp"
#include "minimap/MinimapSettings.hpp"
#include "native/NativeSettings.hpp"
#include "native/Natives.hpp"
#include "wxl/offsets/FrameTime.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Listener.hpp"
#include "wxl/Log.hpp"
#include "wxl/Scene.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/BspQuery_Volume.hpp"
#include "wxl/offsets/BspQuery_SegmentLink.hpp"
#include "wxl/offsets/BspQuery_Segment.hpp"
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CMapDoodadDef.hpp"
#include "wxl/offsets/CWorldScene.hpp"

namespace wxl_modern_wmo::install
{
    namespace
    {
        /// What the level store takes from the code above it: the client's Create for a level group, the pass trace's
        /// timing of the level file opens.
        class LodEnvironment final : public lod::Environment
        {
        public:
            void CreateGroup(client::CMapObjGroup* group) override { native::CMapObjGroup_Create(group, nullptr); }

            void GroupCleared(client::CMapObjGroup* group) override { building::GroupFreed(group); }

            uint64_t OpenBegin() override { return draw::trace::On() ? draw::trace::Now() : 0; }

            void OpenEnd(uint64_t begun) override
            {
                if (begun)
                    draw::trace::Add(draw::trace::Part::kLevelOpen, draw::trace::Now() - begun);
            }
        };

        LodEnvironment g_lodEnvironment;

        void __cdecl FreeMapObj(client::CMapObj* root);
        void __cdecl PostloadCallback(void* root);
        void __fastcall LoadRaised(client::CMapObj* root, void* edx);
        void __fastcall CreateRaised(client::CMapObjGroup* group, void* edx);

        // A root's side follows the client's root (observed, then passed on).
        wxl::Hook<decltype(&FreeMapObj)> g_freeMapObj;
        // The root's ambient colour, after the client set it from the header (observed, then passed on).
        wxl::Hook<decltype(&PostloadCallback)> g_postload;

        void __cdecl FreeMapObj(client::CMapObj* root)
        {
            // Its LOD level groups first (they read its materials and portals), then its side.
            lod::bases::ForgetRoot(root);
            lod::ForgetRoot(root);
            lod::ReleaseRoot(root);
            bind::ReleaseTextures(root);
            bind::ReleaseRoot(root);
            bind::census::RootFreed(root);
            building::RootFreed(root);
            building::lamps::RootFreed(root);
            g_freeMapObj(root);
        }

        // The LOD level groups' timers: their vertex buffers and their release, each frame after the client's own pass
        // over the roots' groups (observed, then passed on).
        void __cdecl PrepareUpdate();
        wxl::Hook<decltype(&PrepareUpdate)> g_prepareUpdate;

        void __cdecl PrepareUpdate()
        {
            g_prepareUpdate();
            const float seconds = *reinterpret_cast<const float*>(wxl::offsets::FrameTime::s_tickTimeSec);
            lod::Refresh();
            lod::TickStates(seconds);
            lod::bases::Age(seconds);
            lod::Tick(seconds);
            draw::stats::Frame();
            draw::green::Frame();
        }

        // The platform's load events, for every root and group: raised with the file's buffer read, before its chunks
        // are walked (a handler may reshape the buffer), then the native walk.
        wxl::Hook<decltype(&LoadRaised)> g_loadRaised;
        wxl::Hook<decltype(&CreateRaised)> g_createRaised;

        void __fastcall LoadRaised(client::CMapObj* root, void* edx)
        {
            wxl::Emit<wxl::WmoRootLoad>({root});
            native::CMapObj_Load(root, edx);
        }

        void __fastcall CreateRaised(client::CMapObjGroup* group, void* edx)
        {
            wxl::Emit<wxl::WmoGroupLoad>({group});
            native::CMapObjGroup_Create(group, edx);
        }

        void __cdecl PostloadCallback(void* root)
        {
            g_postload(root);
            bind::ApplyGlobalAmbient(static_cast<client::CMapObj*>(root));
        }

        // A doodad the client frees takes its light direction with it (observed, then passed on).
        void __cdecl FreeDoodadDef(client::CMapDoodadDef* doodad);
        wxl::Hook<decltype(&FreeDoodadDef)> g_freeDoodadDef;

        void __cdecl FreeDoodadDef(client::CMapDoodadDef* doodad)
        {
            bind::doodadlight::Forget(doodad);
            g_freeDoodadDef(doodad);
        }

        wxl::Hook<decltype(&native::CWorldScene_RenderHorizon)> g_renderHorizon;
        // The horizon drawn here holds as many groups as are listed: the scene is told there is no bound for its producers.
        wxl::Service<wxl::Scene> g_scene;

        // A group the client frees takes what is kept by group with it (observed, then passed on).
        void __cdecl FreeMapObjGroup(client::CMapObjGroup* group);
        wxl::Hook<decltype(&FreeMapObjGroup)> g_freeMapObjGroup;

        void __cdecl FreeMapObjGroup(client::CMapObjGroup* group)
        {
            draw::ForgetDecals(group);
            draw::streams::Drop(group);
            draw::maplight::Forget(group);
            bind::census::GroupFreed(group);
            building::GroupFreed(group);
            g_freeMapObjGroup(group);
        }

        // A placement the client frees: a renderer told of it is told it is gone (observed, then passed on).
        void __cdecl FreeMapObjDef(client::CMapObjDef* def);
        wxl::Hook<decltype(&FreeMapObjDef)> g_freeMapObjDef;

        void __cdecl FreeMapObjDef(client::CMapObjDef* def)
        {
            building::PlaceFreed(def);
            building::lamps::PlaceFreed(def);
            g_freeMapObjDef(def);
        }

        // The client frees a group's vertex buffers (unseen for 5 seconds): our second stream's block goes with them
        // (observed, then passed on).
        uint32_t __fastcall FreeGroupBuffers(client::CMapObjGroup* group, void* edx);
        wxl::Hook<decltype(&FreeGroupBuffers)> g_freeVB;

        uint32_t __fastcall FreeGroupBuffers(client::CMapObjGroup* group, void* edx)
        {
            draw::streams::FreeBlock(group);
            return g_freeVB(group, edx);
        }

        // Each replacement is the whole function: the hooks' next links are never called.
        wxl::Hook<decltype(&native::CMapObj_CreateMaterial)> g_createMaterial;
        wxl::Hook<decltype(&native::CMapObjGroup_CreateDataPointers)> g_dataPointers;
        wxl::Hook<decltype(&native::CMapObjGroup_CreateOptionalDataPointers)> g_optionalPointers;
        wxl::Hook<decltype(&native::CMapObjGroup_QueryLighting)> g_queryLighting;
        wxl::Hook<decltype(&native::CMapObj_CreateRefs)> g_createRefs;
        wxl::Hook<decltype(&native::CMapObj_UnifiedRender)> g_unifiedRender;
        wxl::Hook<decltype(&native::CMapObj_RenderMapObjGroupsShadowMap)> g_groupsShadow;
        wxl::Hook<decltype(&native::CMap_PrepareMapObjDefs)> g_prepareDefs;

        void InstallRoots(const InstallSettings& s);
    }
}

namespace wxl_modern_wmo
{
    void InstallNative(const InstallSettings& s)
    {
        // The settings followed at once are read from the modules' own copies of the references.
        lod::Follow(&s.lod);
        draw::Follow(&s.draw, &s.diagnostics);
        if (!s.native.Enabled)
            return;
        // LOD off until its frame pass is installed with the groups.
        lod::Disable();
        install::InstallRoots(s);
        install::InstallPass();
        install::InstallRenderGroup();
        minimap::Install(s.minimap.MinimapBlackInside);
    }
}

namespace wxl_modern_wmo::install
{
    namespace
    {
        void InstallRoots(const InstallSettings& s)
        {
            namespace off = wxl::offsets;
            // The load events are raised and the files read natively: roots by tag, groups by tag.
            Replace(g_loadRaised, "CMapObj::Load", off::CMapObj::Load, &LoadRaised);
            Replace(g_createRaised, "CMapObjGroup::Create", off::CMapObjGroup::Create, &CreateRaised);
            InstallScale();
            // The viewer's traversal first: the exterior reopened after it (OutdoorGate) and a split child's parent started
            // with it; the sort table's cull is observed only when the traversal is, so that no hook stays attached for
            // nothing (wxl::Hook has no detach).
            const bool traversal =
                Replace(g_renderWithCallback, "CMapObjDef::RenderWithCallback", off::CMapObjDef::RenderWithCallback, &RenderWithCallback);
            g_outdoorGate = traversal &&
                            Replace(g_cullSortTable, "CWorldScene::CullSortTable", off::CWorldScene::CullSortTable, &CullSortTable);
            if (!traversal)
                wxl::Log::Warn("map objects: the viewer's traversal is not observed: open-sided interiors do not reopen the exterior, "
                               "a split child the camera stands in does not start from its parent");
            g_splitGroups = g_groupCallback.Attach("CWorldScene::AddMapObjDefGroupToSortTable",
                                                   off::CWorldScene::AddMapObjDefGroupToSortTable, &GroupCallback);
            // The root by tag and its materials go with the release of its side; nothing of a newer root reaches the
            // client's positional walk.
            if (!Replace(g_freeMapObj, "CMap::FreeMapObj", off::CMap::FreeMapObj, &FreeMapObj))
                return;
            Wrap("CMapObj::CreateMaterials", off::CMapObj::CreateMaterials, &native::CMapObj_CreateMaterials,
                 native::original::CMapObj_CreateMaterials);
            Replace(g_createMaterial, "CMapObj::CreateMaterial", off::CMapObj::CreateMaterial, &native::CMapObj_CreateMaterial);
            // The groups by tag and every reader of what a newer group lacks: batch boxes, vertex colours. A group opened
            // by its GFID name only once ReadGroup's call of CMap::SafeOpen is redirected: until then, and without it, by
            // the client's name.
            bind::g_features.groupFileIds = false;
            if (Wrap("CMapObj::ReadGroup", off::CMapObj::ReadGroup_7D85E0, &native::CMapObj_ReadGroup,
                     native::original::CMapObj_ReadGroup)) {
                bind::g_features.groupFileIds = Patch("CMapObj::ReadGroup's open", {patch::ReadGroupOpenSite()});
                if (!bind::g_features.groupFileIds)
                    wxl::Log::Warn("map objects: ReadGroup's open is not redirected: a newer root's groups are opened by the client's names only");
            }
            Replace(g_dataPointers, "CMapObjGroup::CreateDataPointers", off::CMapObjGroup::CreateDataPointers,
                    &native::CMapObjGroup_CreateDataPointers);
            Replace(g_optionalPointers, "CMapObjGroup::CreateOptionalDataPointers",
                    off::CMapObjGroup::CreateOptionalDataPointers, &native::CMapObjGroup_CreateOptionalDataPointers);
            Wrap("CMapObj::CullBatch", off::CMapObj::CullBatch, &native::CMapObj_CullBatch,
                 native::original::CMapObj_CullBatch);
            Replace(g_queryLighting, "CMapObjGroup::QueryLighting", off::CMapObjGroup::QueryLighting_,
                    &native::CMapObjGroup_QueryLighting);
            // Every reader of a batch's material: the wide id where a newer file keeps it (the classic draws corrected
            // in place).
            Replace(g_unifiedRender, "CMapObj::UnifiedRender", off::CMapObj::UnifiedRender, &native::CMapObj_UnifiedRender);
            if (!Patch("the classic draws' batch material", patch::BatchMaterialSites()))
                wxl::Log::Warn("map objects: the classic draws read a batch's material from its byte: a newer group's wide materials "
                               "are not drawn there");
            Replace(g_groupsShadow, "CMapObj::RenderMapObjGroupsShadowMap", off::CMapObj::RenderMapObjGroupsShadowMap,
                    &native::CMapObj_RenderMapObjGroupsShadowMap);
            // The horizon: every listed group drawn, roots with levels at their coarsest.
            if (Replace(g_renderHorizon, "CWorldScene::RenderHorizon", off::CWorldScene::RenderHorizon, &native::CWorldScene_RenderHorizon))
                g_scene.OnReady([](wxl::Scene& scene)
                {
                    if (!scene.SetHorizonBudget(0))
                        wxl::Log::Warn("map objects: the scene has no horizon budget: far map objects are bound by the client's own {} groups",
                                       WXL_SCENE_HORIZON_CLIENT_GROUPS);
                });
            // The LOD distances and switches, and the level groups' frame pass.
            const bool lodFrame = g_prepareUpdate.Attach("CMapObj::PrepareUpdate", off::CMapObj::PrepareUpdate, &PrepareUpdate);
            if (!lodFrame)
                wxl::Log::Warn("map objects: CMapObj::PrepareUpdate is not observed: no LOD level groups");
            lod::SetEnvironment(&g_lodEnvironment);
            lod::Configure(s.lod, lodFrame);
            // The walk that reads bases replaced only when it has something to leave unread.
            if ((s.lod.LodBases || s.lod.LodInteriorDoodads) && lod::Current().enabled &&
                !Replace(g_prepareDefs, "CMap::PrepareMapObjDefs", off::CMap::PrepareMapObjDefs, &native::CMap_PrepareMapObjDefs)) {
                lod::bases::Configure(false, 0.0f);
                lod::doodads::Configure(false, 1);
            }
            draw::Configure(s.draw, s.diagnostics);
            draw::nonpow2::Install(true);
            // Our programs (compiled at start): a cross-fade dithered by them where its variants are all made, and the
            // second vertex stream's block given back with the group's buffers.
            lod::fade::SetPrograms(draw::programs::FadeReady());
            if (draw::programs::Active())
                g_freeVB.Attach("CMapObjGroup::FreeVB", off::CMapObjGroup::FreeVB, &FreeGroupBuffers);
            // What we keep by group (its batch boxes, always made; its decals and map lights) follows the client's free of the
            // group, whatever is on: kept by a freed group's address, they would only grow.
            const bool groupFrees = g_freeMapObjGroup.Attach("CMap::FreeMapObjGroup", off::CMap::FreeMapObjGroup, &FreeMapObjGroup);
            if (!groupFrees)
                wxl::Log::Warn("map objects: CMap::FreeMapObjGroup is not observed: what is kept by group (batch boxes, decals, "
                               "map lights) stays until its address is made again");
            // The buildings told to a renderer that draws them (wxl.gxbuilding): only with every free of what it is told seen.
            const bool placeFrees = g_freeMapObjDef.Attach("CMap::FreeMapObjDef", off::CMap::FreeMapObjDef, &FreeMapObjDef);
            if (groupFrees && placeFrees)
                building::Start();
            else
                wxl::Log::Warn("map objects: a free of the client's is not observed: no renderer is told the buildings");
            // The lights of their files (wxl.gxlamps): nothing is kept by group.
            if (placeFrees)
                building::lamps::Start();
            // MPY2 faces read at their size by every face reader; without all of them, MPY2 groups are left out.
            bind::g_features.widePolys = install::InstallWidePolys();
            // The query natives keep their faces in our arrays: past the client's 8,192.
            bind::g_features.largeLeaves = bind::g_features.widePolys;
            if (!bind::g_features.widePolys)
                wxl::Log::Warn("map objects: a face reader is not replaced: groups with MPY2 faces are left out");
            // A newer root's doodads by MODI (its groups' MODR kept for them).
            bind::g_features.doodads = Replace(g_createRefs, "CMapObj::CreateRefs", off::CMapObj::CreateRefs, &native::CMapObj_CreateRefs);
            // The doodads' own light directions follow the doodads (observed: forgotten as the client frees one).
            // ... and light them as an interior doodad's light is chosen (the client's direction for every other).
            const bool lighting = bind::g_features.doodads &&
                g_freeDoodadDef.Attach("CMap::FreeDoodadDef", off::CMap::FreeDoodadDef, &FreeDoodadDef) &&
                Wrap("CMapDoodadDef::SelectLights", off::CMapDoodadDef::SelectLights, &native::CMapDoodadDef_SelectLights,
                     native::original::CMapDoodadDef_SelectLights);
            bind::doodadlight::Configure(lighting);
            Replace(g_postload, "CMapObj::PostloadCallback", off::CMapObj::PostloadCallback, &PostloadCallback);
        }
    }
}
