// SPDX-License-Identifier: GPL-3.0-or-later
// The client's map object functions replaced whole by the native ones or wrapped by them, group by group (low_level).

#include "native/Install.hpp"

#include <algorithm>
#include <vector>
#include "native/InstallParts.hpp"

#include "bind/Ambient.hpp"
#include "bind/DoodadLight.hpp"
#include "bind/Features.hpp"
#include "bind/OutdoorGate.hpp"
#include "bind/Placement.hpp"
#include "bind/SplitGroups.hpp"
#include "bind/Polys.hpp"
#include "bind/RootSide.hpp"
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
#include "occlusion/Groups.hpp"
#include "occlusion/OcclusionSettings.hpp"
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
#include "wxl/offsets/CWorldView.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo
{
    namespace
    {
        /// What the level store takes from the code above it: the client's Create for a level group, the pass trace's
        /// timing of the level file opens.
        class LodEnvironment final : public lod::Environment
        {
        public:
            void CreateGroup(client::CMapObjGroup* group) override { native::CMapObjGroup_Create(group, nullptr); }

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
        void __fastcall RenderWithCallback(client::CMapObjDef* def, void* edx, void* groups);
        void __cdecl CullSortTable(void* rect);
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
            g_freeMapObj(root);
            if (!bind::LiveRoots())
                occlusion::Summary();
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

        // The exterior reopened from open-sided interiors: after the client's traversal of the viewer's groups, and
        // before its sort table cull (observed, then passed on).
        wxl::Hook<decltype(&RenderWithCallback)> g_renderWithCallback;
        wxl::Hook<decltype(&CullSortTable)> g_cullSortTable;

        bool g_outdoorGate = false, g_splitGroups = false;   // set when their hooks are made
        std::vector<uint32_t> g_starts, g_family;

        uint32_t GroupsOf(const client::CMapObj* root) { return std::min<uint32_t>(512u, static_cast<uint32_t>(std::max(0, root->m_groupInfoCount))); }

        void __fastcall RenderWithCallback(client::CMapObjDef* def, void* edx, void* groups)
        {
            // A viewer standing in a split child (no portal) starts the traversal from its parent too.
            auto* list = static_cast<client::TSBaseArray_unsignedint*>(groups);
            const bind::RootSide* side = g_splitGroups && def && def->m_owner ? bind::SideOf(def->m_owner) : nullptr;
            if (side && side->split && list && list->m_data) {
                bind::split::ViewerStarts(side->splitParentPlus1, GroupsOf(def->m_owner), list->m_data, list->m_count, g_starts);
                if (g_starts.size() != list->m_count) {
                    client::TSBaseArray_unsignedint starts{static_cast<uint32_t>(g_starts.size()), static_cast<uint32_t>(g_starts.size()), g_starts.data()};
                    g_renderWithCallback(def, edx, &starts);
                    if (g_outdoorGate)
                        bind::AfterViewerTraversal(def, groups);
                    return;
                }
            }
            g_renderWithCallback(def, edx, groups);
            if (g_outdoorGate)
                bind::AfterViewerTraversal(def, groups);
        }

        // CMapObjDef::GroupRenderCallback (wxl::offsets::CWorldScene::AddMapObjDefGroupToSortTable, cdecl: the group's index, the def), which the client's portal
        // traversal calls for each group it reaches (the def group linked to the render list with the current portal
        // frustum): called again for the rest of a split group's family (observed, then passed on).
        void __cdecl GroupCallback(uint32_t index, client::CMapObjDef* def);
        wxl::Hook<decltype(&GroupCallback)> g_groupCallback;
        inline const auto CMapObj_GetGroup = reinterpret_cast<client::CMapObjGroup*(__fastcall*)(client::CMapObj*, void*, int32_t, int32_t)>(wxl::offsets::CMapObj::GetGroup);

        void __cdecl GroupCallback(uint32_t index, client::CMapObjDef* def)
        {
            g_groupCallback(index, def);
            if (!g_splitGroups || !def || !def->m_owner)
                return;
            const bind::RootSide* side = bind::SideOf(def->m_owner);
            if (!side || !side->split)
                return;
            client::CMapObj* root = def->m_owner;
            bind::split::Family(side->splitParentPlus1, GroupsOf(root), index, g_family);
            auto& groups = def->m_defGroups;
            const bool dynamic = groups.m_count == 0xFFFFFFFFu;
            const uint32_t defCount = dynamic ? groups.m_dynamic.m_count : groups.m_count;
            for (const uint32_t g : g_family) {
                // What the client checks before it calls back for a group: its def group there, the group made.
                if (g >= defCount || side->Refused(g))
                    continue;
                const client::CMapObjDefGroup* defGroup = dynamic ? groups.m_dynamic.m_data[g] : groups.m_inline[g];
                if (!defGroup || defGroup->m_groupNum != g || !CMapObj_GetGroup(root, nullptr, static_cast<int32_t>(g), 0))
                    continue;
                // Seen only through the view the one reached is seen through: the client's current frustum (the portal's,
                // or the whole view for the viewer's own groups), in the world as the def group's box.
                const bool outside =
                                     reinterpret_cast<wxl::offsets::CWorldScene::FrustumCullFn>(wxl::offsets::CWorldScene::FrustumCull)(
                                         const_cast<client::CAaBox*>(&defGroup->m_bbox));
                draw::NoteSplitMember(outside);
                if (outside)
                    continue;
                g_groupCallback(g, def);
            }
        }

        void __cdecl CullSortTable(void* rect)
        {
            bind::BeforeCullSortTable();
            g_cullSortTable(rect);
        }

        void __cdecl PostloadCallback(void* root)
        {
            g_postload(root);
            bind::ApplyGlobalAmbient(static_cast<client::CMapObj*>(root));
        }

        // A placement whose matrix carries a uniform scale (made so by the terrain extension): the radii the client
        // prepares from the root, and each doodad's own size (observed, then passed on).
        void __cdecl PrepareMapObjDef(client::CMapObjDef* def, client::CMapObj* root);
        client::CMapDoodadDef* __cdecl CreateDoodadDef(uint32_t ref, client::SMODoodadDef* placement, char* name, uint32_t key,
                                                    client::C44Matrix* parent, uint16_t doodadSet);

        wxl::Hook<decltype(&PrepareMapObjDef)> g_prepareMapObjDef;
        wxl::Hook<decltype(&CreateDoodadDef)> g_createDoodadDef;

        void __cdecl PrepareMapObjDef(client::CMapObjDef* def, client::CMapObj* root)
        {
            g_prepareMapObjDef(def, root);
            bind::ScaleBounds(def);
        }

        client::CMapDoodadDef* __cdecl CreateDoodadDef(uint32_t ref, client::SMODoodadDef* placement, char* name, uint32_t key,
                                                    client::C44Matrix* parent, uint16_t doodadSet)
        {
            client::CMapDoodadDef* doodad = g_createDoodadDef(ref, placement, name, key, parent, doodadSet);
            if (doodad && placement && parent)
                bind::ScaleDoodad(doodad, placement->m_scale, *parent);
            return doodad;
        }

        // A placement's group drawn at its LOD level: the level group in the root's slot for the client's draw, the base
        // put back after; nothing for an interior group dropped at its level. A scaled placement drawn without
        // programs: its normals renormalised by the device, as the client does for a scaled model (observed: the
        // state pushed around the client's draw of the group, then popped).
        void __fastcall RenderGroup(client::CMapObj* root, void* edx, uint32_t group, uint32_t matrix, uint32_t frustums);
        wxl::Hook<decltype(&RenderGroup)> g_renderGroup;

        void __fastcall RenderGroup(client::CMapObj* root, void* edx, uint32_t group, uint32_t matrix, uint32_t frustums)
        {
            namespace off = wxl::offsets;
            namespace trace = draw::trace;
            const auto* m = reinterpret_cast<const client::C44Matrix*>(static_cast<uintptr_t>(matrix));
            // PassTrace: the hook whole, the occlusion and the client's draw in it (the level choice is what is left).
            const uint64_t start = trace::On() ? trace::Now() : 0;
            const auto hidden = [&](const lod::Pick& pick) {
                const trace::Scope timed(trace::Part::kOcclusion);
                return occlusion::Hidden(root, group, m, pick);
            };
            lod::DrawPicked(root, group, m, hidden, [&] {
                const trace::Scope timed(trace::Part::kClientGroup);
                if (*reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders) || !m ||
                    !bind::NeedsNormalize(*m))
                    return g_renderGroup(root, edx, group, matrix, frustums);
                void* device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
                reinterpret_cast<off::CGxDevice::RsPushFn>(off::CGxDevice::RsPush)(device, nullptr);
                reinterpret_cast<off::GxRsSet_408BF0Fn>(off::GxRsSet_408BF0)(client::GxRs_NormalizeNormals, 1);
                g_renderGroup(root, edx, group, matrix, frustums);
                reinterpret_cast<off::CGxDevice::RsPopFn>(off::CGxDevice::RsPop)(device, nullptr);
            });
            if (start) {
                const uint64_t ticks = trace::Now() - start;
                trace::Add(trace::Part::kGroupHook, ticks);
                trace::Group(root, group, ticks);
            }
        }

        void InstallScale()
        {
            namespace off = wxl::offsets;
            const bool made = g_prepareMapObjDef.Attach("CMap::PrepareMapObjDef", off::CMap::PrepareMapObjDef,
                                                        &PrepareMapObjDef) &&
                              g_createDoodadDef.Attach("CMap::CreateDoodadDef", off::CMap::CreateDoodadDef_7BEF40,
                                                       &CreateDoodadDef);
            if (!made)
                wxl::Log::Warn("map objects: a scaled placement's bounds and doodads are left as the client makes them (a hook point refused)");
        }

        // A doodad the client frees takes its light direction with it (observed, then passed on).
        void __cdecl FreeDoodadDef(client::CMapDoodadDef* doodad);
        wxl::Hook<decltype(&FreeDoodadDef)> g_freeDoodadDef;

        void __cdecl FreeDoodadDef(client::CMapDoodadDef* doodad)
        {
            bind::doodadlight::Forget(doodad);
            g_freeDoodadDef(doodad);
        }

        wxl::Hook<decltype(&native::CMapDoodadDef_SelectLights)> g_selectLights;
        wxl::Hook<decltype(&native::CWorldScene_RenderHorizon)> g_renderHorizon;
        // The horizon drawn here holds as many groups as are listed: the scene is told there is no bound for its producers.
        wxl::Service<wxl::Scene> g_scene;

        // A freed def group gives its LOD holds back (observed, then passed on).
        void __cdecl FreeMapObjDefGroup(client::CMapObjDefGroup* group);
        wxl::Hook<decltype(&FreeMapObjDefGroup)> g_freeMapObjDefGroup;

        void __cdecl FreeMapObjDefGroup(client::CMapObjDefGroup* group)
        {
            lod::ForgetDefGroup(group);
            lod::doodads::Forget(group);
            g_freeMapObjDefGroup(group);
        }

        // The map object pass of the world framed for the occlusion (its camera before, the depth taken after) and timed
        // (observed, then passed on); the segments of antiportal groups given to the client's own occluders, counted.
        void __cdecl RenderMapObjDefGroups();
        wxl::Hook<decltype(&RenderMapObjDefGroups)> g_renderMapObjDefGroups;
        void __cdecl AddOccluder(const client::C3Vector& a, const client::C3Vector& b);
        wxl::Hook<decltype(&AddOccluder)> g_addOccluder;

        void __cdecl RenderMapObjDefGroups()
        {
            LARGE_INTEGER t0, t1;
            static LARGE_INTEGER f{};   // the counter's frequency does not change while the system runs
            if (!f.QuadPart)
                QueryPerformanceFrequency(&f);
            occlusion::BeginPass();
            draw::trace::PassBegin();
            draw::DecalsFrame();
            QueryPerformanceCounter(&t0);
            const uint64_t start = draw::trace::Now();
            g_renderMapObjDefGroups();
            const uint64_t ticks = draw::trace::Now() - start;
            QueryPerformanceCounter(&t1);
            draw::trace::PassEnd(ticks);
            occlusion::EndPass(f.QuadPart ? static_cast<double>(t1.QuadPart - t0.QuadPart) * 1e6 / static_cast<double>(f.QuadPart) : 0.0);
        }

        void __cdecl AddOccluder(const client::C3Vector& a, const client::C3Vector& b)
        {
            occlusion::NoteClientOccluder();
            g_addOccluder(a, b);
        }

        void InstallOcclusion(const ModernWmoOcclusionSettings& s)
        {
            occlusion::Configure(&s);
            if (!g_renderMapObjDefGroups.Attach("CWorldScene::RenderMapObjDefGroups", wxl::offsets::CWorldScene::RenderMapObjDefGroups,
                                                &RenderMapObjDefGroups))
                wxl::Log::Warn("map objects: CWorldScene::RenderMapObjDefGroups is not observed: no occlusion, the pass not timed");
            g_addOccluder.Attach("CWorldView::AddOccluder", wxl::offsets::CWorldView::AddOccluder, &AddOccluder);
        }

        // The group draw observed for scaled normals, LOD levels and the occlusion; LOD off when it is refused.
        void InstallRenderGroup()
        {
            const bool lod = lod::Current().enabled;
            if (g_renderGroup.Attach("CMapObj::RenderGroup", wxl::offsets::CMapObj::RenderGroup, &RenderGroup)) {
                // Without it, a freed def group's holds are given back after a second unseen, or when its address is
                // drawn again for another group.
                if (lod && !g_freeMapObjDefGroup.Attach("CMap::FreeMapObjDefGroup", wxl::offsets::CMap::FreeMapObjDefGroup,
                                                        &FreeMapObjDefGroup))
                    wxl::Log::Warn("map objects: CMap::FreeMapObjDefGroup is not observed: a freed placement's LOD holds are given back after a second unseen");
                return;
            }
            wxl::Log::Warn("map objects: a scaled placement's normals are left as the client draws them without programs (a hook point refused)");
            if (lod) {
                wxl::Log::Warn("map objects: CMapObj::RenderGroup is not observed: no LOD levels drawn");
                lod::Disable();
            }
        }

        // A group the client frees takes what is kept by group with it (observed, then passed on).
        void __cdecl FreeMapObjGroup(client::CMapObjGroup* group);
        wxl::Hook<decltype(&FreeMapObjGroup)> g_freeMapObjGroup;

        void __cdecl FreeMapObjGroup(client::CMapObjGroup* group)
        {
            draw::ForgetDecals(group);
            draw::ForgetBatchBoxes(group);
            draw::streams::Drop(group);
            draw::maplight::Forget(group);
            g_freeMapObjGroup(group);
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

        // The wraps pass on to the client's own through their hooks' trampolines (native::original).
        wxl::Hook<decltype(&native::CMapObj_CreateMaterials)> g_createMaterials;
        wxl::Hook<decltype(&native::CMapObj_ReadGroup)> g_readGroup;
        wxl::Hook<decltype(&native::CMapObj_CullBatch)> g_cullBatch;

        // The open of the client's ReadGroup under a newer group's GFID name (native::ReadGroupFileName; observed, then
        // passed on).
        int32_t __cdecl SafeOpen(const char* name, client::SFileImpl** file);
        wxl::Hook<decltype(&SafeOpen)> g_safeOpen;

        int32_t __cdecl SafeOpen(const char* name, client::SFileImpl** file)
        {
            return g_safeOpen(native::ReadGroupFileName(name), file);
        }

        // Each replacement is the whole function: the hooks' next links are never called.
        wxl::Hook<decltype(&native::CMapObj_CreateMaterial)> g_createMaterial;
        wxl::Hook<decltype(&native::CMapObjGroup_CreateDataPointers)> g_dataPointers;
        wxl::Hook<decltype(&native::CMapObjGroup_CreateOptionalDataPointers)> g_optionalPointers;
        wxl::Hook<decltype(&native::CMapObjGroup_QueryLighting)> g_queryLighting;
        wxl::Hook<decltype(&native::CMapObj_CreateRefs)> g_createRefs;
        wxl::Hook<decltype(&native::CMapObj_UnifiedRender)> g_unifiedRender;
        wxl::Hook<decltype(&native::CMapObj_ExteriorRender)> g_exteriorRender;
        wxl::Hook<decltype(&native::CMapObj_InteriorRender)> g_interiorRender;
        wxl::Hook<decltype(&native::CMapObj_RenderGroupColorTex)> g_colorTex;
        wxl::Hook<decltype(&native::CMapObj_RenderMapObjGroupsColor)> g_groupsColor;
        wxl::Hook<decltype(&native::CMapObj_RenderMapObjGroupsShadowMap)> g_groupsShadow;
        wxl::Hook<decltype(&native::CMap_PrepareMapObjDefs)> g_prepareDefs;

        using install::Replace;
        using install::Wrap;

        void InstallRoots(const InstallSettings& s);
    }

    void InstallNative(const InstallSettings& s)
    {
        // The settings followed at once are read from the modules' own copies of the references.
        lod::Follow(&s.lod);
        draw::Follow(&s.draw, &s.diagnostics);
        if (!s.native.Enabled)
            return;
        // LOD off until its frame pass is installed with the groups.
        lod::Disable();
        InstallRoots(s);
        InstallOcclusion(s.occlusion);
        InstallRenderGroup();
        minimap::Install(s.minimap.MinimapBlackInside);
    }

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
            Wrap(g_createMaterials, "CMapObj::CreateMaterials", off::CMapObj::CreateMaterials, &native::CMapObj_CreateMaterials,
                 native::original::CMapObj_CreateMaterials);
            Replace(g_createMaterial, "CMapObj::CreateMaterial", off::CMapObj::CreateMaterial, &native::CMapObj_CreateMaterial);
            // The groups by tag and every reader of what a newer group lacks: batch boxes, vertex colours. A group opened
            // by its GFID name only once CMap::SafeOpen is observed: until then, and without it, by the client's name.
            bind::g_features.groupFileIds = false;
            if (Wrap(g_readGroup, "CMapObj::ReadGroup", off::CMapObj::ReadGroup_7D85E0, &native::CMapObj_ReadGroup,
                     native::original::CMapObj_ReadGroup)) {
                bind::g_features.groupFileIds = g_safeOpen.Attach("CMap::SafeOpen", off::CMap::SafeOpen, &SafeOpen);
                if (!bind::g_features.groupFileIds)
                    wxl::Log::Warn("map objects: CMap::SafeOpen is not observed: a newer root's groups are opened by the client's names only");
            }
            Replace(g_dataPointers, "CMapObjGroup::CreateDataPointers", off::CMapObjGroup::CreateDataPointers,
                    &native::CMapObjGroup_CreateDataPointers);
            Replace(g_optionalPointers, "CMapObjGroup::CreateOptionalDataPointers",
                    off::CMapObjGroup::CreateOptionalDataPointers, &native::CMapObjGroup_CreateOptionalDataPointers);
            Wrap(g_cullBatch, "CMapObj::CullBatch", off::CMapObj::CullBatch, &native::CMapObj_CullBatch,
                 native::original::CMapObj_CullBatch);
            Replace(g_queryLighting, "CMapObjGroup::QueryLighting", off::CMapObjGroup::QueryLighting_,
                    &native::CMapObjGroup_QueryLighting);
            // Every reader of a batch's material: the wide id where a newer file keeps it.
            Replace(g_unifiedRender, "CMapObj::UnifiedRender", off::CMapObj::UnifiedRender, &native::CMapObj_UnifiedRender);
            Replace(g_exteriorRender, "CMapObj::ExteriorRender", off::CMapObj::ExteriorRender, &native::CMapObj_ExteriorRender);
            Replace(g_interiorRender, "CMapObj::InteriorRender", off::CMapObj::InteriorRender, &native::CMapObj_InteriorRender);
            Replace(g_colorTex, "CMapObj::RenderGroupColorTex", off::CMapObj::RenderGroupColorTex,
                    &native::CMapObj_RenderGroupColorTex);
            Replace(g_groupsColor, "CMapObj::RenderMapObjGroupsColor", off::CMapObj::RenderMapObjGroupsColor,
                    &native::CMapObj_RenderMapObjGroupsColor);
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
            if (!g_freeMapObjGroup.Attach("CMap::FreeMapObjGroup", off::CMap::FreeMapObjGroup, &FreeMapObjGroup))
                wxl::Log::Warn("map objects: CMap::FreeMapObjGroup is not observed: what is kept by group (batch boxes, decals, "
                               "map lights) stays until its address is made again");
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
                Wrap(g_selectLights, "CMapDoodadDef::SelectLights", off::CMapDoodadDef::SelectLights,
                     &native::CMapDoodadDef_SelectLights, native::original::CMapDoodadDef_SelectLights);
            bind::doodadlight::Configure(lighting);
            Replace(g_postload, "CMapObj::PostloadCallback", off::CMapObj::PostloadCallback, &PostloadCallback);
        }
    }
}
