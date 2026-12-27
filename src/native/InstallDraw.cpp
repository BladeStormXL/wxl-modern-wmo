// SPDX-License-Identifier: GPL-3.0-or-later
// The world's map object draw observed: a scaled placement's bounds, doodads and normals, a placement's group drawn at
// its LOD level, a freed def group's LOD holds given back, and the map object pass framed for the trace and the decals
// and timed (low_level).

#include "native/InstallParts.hpp"

#include "bind/Census.hpp"
#include "bind/Placement.hpp"
#include "building/Buildings.hpp"
#include "building/Lamps.hpp"
#include "draw/DecalCache.hpp"
#include "draw/PassTrace.hpp"
#include "lod/Config.hpp"
#include "lod/Doodads.hpp"
#include "lod/Draw.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"

#include <windows.h>

namespace wxl_modern_wmo::install
{
    namespace
    {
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
            bind::census::Placed(def, root);
            building::lamps::PlaceReady(def, root);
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
        // state pushed around the client's draw of the group, then popped). Nothing at all for a group the buildings'
        // renderer draws in this pass, both its levels in a fade: what the client keeps of the device (its states and
        // their stack, the streams, the caches of the fog, the light and the shadow) is changed inside the draw,
        // together with the device, so the two still agree.
        void __fastcall RenderGroup(client::CMapObj* root, void* edx, uint32_t group, uint32_t matrix, uint32_t frustums);
        wxl::Hook<decltype(&RenderGroup)> g_renderGroup;

        void __fastcall RenderGroup(client::CMapObj* root, void* edx, uint32_t group, uint32_t matrix, uint32_t frustums)
        {
            namespace off = wxl::offsets;
            namespace trace = draw::trace;
            bind::census::GroupInView();
            const auto* m = reinterpret_cast<const client::C44Matrix*>(static_cast<uintptr_t>(matrix));
            if (building::DrawnByRenderer(m, group))
                return trace::LeftOut();
            // PassTrace: the hook whole and the client's draw in it (the level choice is what is left).
            const uint64_t start = trace::On() ? trace::Now() : 0;
            lod::DrawPicked(root, group, m, [&] {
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

    namespace
    {
        // A freed def group gives its LOD holds back (observed, then passed on).
        void __cdecl FreeMapObjDefGroup(client::CMapObjDefGroup* group);
        wxl::Hook<decltype(&FreeMapObjDefGroup)> g_freeMapObjDefGroup;

        void __cdecl FreeMapObjDefGroup(client::CMapObjDefGroup* group)
        {
            lod::ForgetDefGroup(group);
            lod::doodads::Forget(group);
            g_freeMapObjDefGroup(group);
        }

        // The map object pass of the world framed for the trace and the decals' frame, and timed (observed, then passed
        // on).
        void __cdecl RenderMapObjDefGroups();
        wxl::Hook<decltype(&RenderMapObjDefGroups)> g_renderMapObjDefGroups;

        void __cdecl RenderMapObjDefGroups()
        {
            bind::census::PassBegin();
            draw::trace::PassBegin();
            draw::DecalsFrame();
            building::PassBegin();
            const uint64_t start = draw::trace::Now();
            g_renderMapObjDefGroups();
            building::PassEnd();
            draw::trace::PassEnd(draw::trace::Now() - start);
            const uint32_t map = *reinterpret_cast<const uint32_t*>(wxl::offsets::s_mapId);
            if (bind::census::PassEnd(map, GetTickCount64()))
                building::lamps::Log(map, false);
        }
    }

    void InstallPass()
    {
        if (!g_renderMapObjDefGroups.Attach("CWorldScene::RenderMapObjDefGroups", wxl::offsets::CWorldScene::RenderMapObjDefGroups,
                                            &RenderMapObjDefGroups))
            wxl::Log::Warn("map objects: CWorldScene::RenderMapObjDefGroups is not observed: the pass not timed, the decals "
                           "looked at without a limit a frame");
    }

    // The group draw observed for scaled normals and LOD levels; LOD off when it is refused.
    void InstallRenderGroup()
    {
        const bool lod = lod::Current().enabled;
        if (g_renderGroup.Attach("CMapObj::RenderGroup", wxl::offsets::CMapObj::RenderGroup, &RenderGroup)) {
            building::Allow(true);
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
}
