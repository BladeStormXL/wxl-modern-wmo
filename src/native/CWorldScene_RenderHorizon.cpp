// SPDX-License-Identifier: GPL-3.0-or-later
// CWorldScene::RenderHorizon: the horizon's map objects drawn as many as are listed (the client's arrays hold 256), a
// root with LOD levels at its coarsest level (lod/Horizon), its base never read; the rest as the client draws them.

// baseline: gen/CWorldScene_RenderHorizon.gen.cpp 0xb3c3cd99ffbc48c3

#include "gen/Types.gen.hpp"
#include "lod/Horizon.hpp"

#include <windows.h>

#include <algorithm>
#include <vector>

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_wmo::native
{
    using namespace gen;

    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CWorldScene_BuildHorizonProjection = reinterpret_cast<void(__cdecl*)(C44Matrix *)>(::wxl::offsets::CWorldScene::BuildHorizonProjection);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline const auto GxXformSetViewport = reinterpret_cast<void(__cdecl*)(float, float, float, float, float, float)>(::wxl::offsets::GxXformSetViewport);
            inline const auto CGxDevice_RsPush = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPush);
            inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
            inline const auto CGxDevice_XformPushAndSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxXform, const C44Matrix &)>(::wxl::offsets::CGxDevice::XformPushAndSet);
            inline const auto CMap_RenderLowDetail = reinterpret_cast<void(__cdecl*)(CMapAreaLow *)>(::wxl::offsets::CMap::RenderLowDetail);
            inline const auto CMapObj_IsGroupLoaded = reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, int32_t)>(::wxl::offsets::CMapObj::IsGroupLoaded);
            inline const auto CMapObj_GetGroup = reinterpret_cast<CMapObjGroup *(__fastcall*)(CMapObj*, void*, int32_t, int32_t)>(::wxl::offsets::CMapObj::GetGroup);
            inline const auto CMapObj_IsGroupLoading = reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, int32_t)>(::wxl::offsets::CMapObj::IsGroupLoading);
            inline const auto CMapObj_ReadGroup = reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(::wxl::offsets::CMapObj::ReadGroup);
            inline const auto DayNight_GetInfo = reinterpret_cast<DayNight::DNInfo *(__cdecl*)()>(::wxl::offsets::DayNight::GetInfo);
            inline const auto CMapObj_RenderMapObjGroupsColor = reinterpret_cast<void(__cdecl*)(CMapObjGroup **, uint32_t, C44Matrix **, const C44Matrix *, int32_t *)>(::wxl::offsets::CMapObj::RenderMapObjGroupsColor);
            inline const auto CGxDevice_RsPop = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::CGxDevice::RsPop);
            inline auto& s_horizonMinZ = *reinterpret_cast<float*>(::wxl::offsets::s_horizonMinZ);
            inline auto& s_horizonMaxZ = *reinterpret_cast<float*>(::wxl::offsets::s_horizonMaxZ);
            inline auto& CWorldScene_s_activeWorldView = *reinterpret_cast<C3Vector*>(::wxl::offsets::CWorldScene::s_camPos);
            inline auto& CWorldScene_sortTable = *reinterpret_cast<CSortTable*>(::wxl::offsets::CWorldScene::sortTable);
        }
    }

    // TSLink<CMapAreaLow>::Next, inlined in Wow.exe: a function of its own here.
    static CMapAreaLow * __cdecl TSLink_CMapAreaLow_Next(TSLink_CMapAreaLow* self)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSGetExplicitLink<CMapAreaLow>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapAreaLow * __cdecl TSGetExplicitLink_CMapAreaLow_Link(CMapAreaLow * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        return reinterpret_cast<TSLink_CMapAreaLow*>(reinterpret_cast<uint8_t*>(nodeptr) + linkoffset);
    }

    // TSList<CMapAreaLow, TSGetExplicitLink<CMapAreaLow>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapAreaLow * __cdecl TSList_CMapAreaLow_TSGetExplicitLink_Link(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow* self, CMapAreaLow * ptr)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapAreaLow;
        return ptr ? TSGetExplicitLink_CMapAreaLow_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CMapAreaLow, TSGetExplicitLink<CMapAreaLow>>::Next, inlined in Wow.exe: a function of its own here.
    static CMapAreaLow * __cdecl TSList_CMapAreaLow_TSGetExplicitLink_Next(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow* self, CMapAreaLow * ptr)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapAreaLow;
        return TSLink_CMapAreaLow_Next(TSList_CMapAreaLow_TSGetExplicitLink_Link(self, ptr));
    }

    // TSLink<CMapObjDef>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSLink_CMapObjDef_Next(TSLink_CMapObjDef* self)
    {
        using T [[maybe_unused]] = CMapObjDef;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSGetExplicitLink<CMapObjDef>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjDef * __cdecl TSGetExplicitLink_CMapObjDef_Link(CMapObjDef * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObjDef;
        return reinterpret_cast<TSLink_CMapObjDef*>(reinterpret_cast<uint8_t*>(nodeptr) + linkoffset);
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Link(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self, CMapObjDef * ptr)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return ptr ? TSGetExplicitLink_CMapObjDef_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Next, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Next(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self, CMapObjDef * ptr)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return TSLink_CMapObjDef_Next(TSList_CMapObjDef_TSGetExplicitLink_Link(self, ptr));
    }

    // TSLink<CMapAreaLow>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapAreaLow * __cdecl TSLink_CMapAreaLow_NextLink(TSLink_CMapAreaLow* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CMapAreaLow*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CMapAreaLow*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CMapAreaLow>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CMapAreaLow_Unlink(TSLink_CMapAreaLow* self)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        if (self->m_prevLink) {
            TSLink_CMapAreaLow_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // TSLink<CMapObjDef>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CMapObjDef * __cdecl TSLink_CMapObjDef_NextLink(TSLink_CMapObjDef* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CMapObjDef;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CMapObjDef*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CMapObjDef*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CMapObjDef>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CMapObjDef_Unlink(TSLink_CMapObjDef* self)
    {
        using T [[maybe_unused]] = CMapObjDef;
        if (self->m_prevLink) {
            TSLink_CMapObjDef_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // C44Matrix::C44Matrix, inlined in Wow.exe: a function of its own here.
    static void __cdecl C44Matrix_ctor(C44Matrix* self)
    {
        self->a0 = 1.0f;
        self->a1 = 0.0f;
        self->a2 = 0.0f;
        self->a3 = 0.0f;
        self->b0 = 0.0f;
        self->b2 = 0.0f;
        self->b3 = 0.0f;
        self->c0 = 0.0f;
        self->c1 = 0.0f;
        self->c3 = 0.0f;
        self->d0 = 0.0f;
        self->d1 = 0.0f;
        self->d2 = 0.0f;
        self->b1 = 1.0f;
        self->c2 = 1.0f;
        self->d3 = 1.0f;
    }

    // TSList<CMapAreaLow, TSGetExplicitLink<CMapAreaLow>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapAreaLow * __cdecl TSList_CMapAreaLow_TSGetExplicitLink_Head(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow* self)
    {
        using T [[maybe_unused]] = CMapAreaLow;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapAreaLow;
        return TSLink_CMapAreaLow_Next(&(self->m_terminator));
    }

    // TSList<CMapObjDef, TSGetExplicitLink<CMapObjDef>>::Head, inlined in Wow.exe: a function of its own here.
    static CMapObjDef * __cdecl TSList_CMapObjDef_TSGetExplicitLink_Head(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef* self)
    {
        using T [[maybe_unused]] = CMapObjDef;
        using TGetLink [[maybe_unused]] = TSGetExplicitLink_CMapObjDef;
        return TSLink_CMapObjDef_Next(&(self->m_terminator));
    }

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    static CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, float value)
    {
        if (!stock::g_theGxDevicePtr->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), which);

        if (value != state.m_value.m_data.f[0]) {
            stock::CGxDevice_IRsDirty(stock::g_theGxDevicePtr, nullptr, which);
            state.m_value.m_data.f[0] = value;
        }
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, int32_t value)
    {
        if (!stock::g_theGxDevicePtr->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), which);

        if (state.m_value.m_data.p != reinterpret_cast<void*>(static_cast<intptr_t>(value))) {
            stock::CGxDevice_IRsDirty(stock::g_theGxDevicePtr, nullptr, which);
            state.m_value.m_data.p = reinterpret_cast<void*>(static_cast<intptr_t>(value));
        }
    }

    // GxXformPop, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxXformPop(EGxXform xf)
    {
        CGxMatrixStack& stack = stock::g_theGxDevicePtr->m_xforms[xf];
        stack.m_dirty = 1;

        if (stack.m_level) {
            stack.m_level--;
        }
    }

    // CWorldScene::RenderHorizon, Wow.exe 0x00795F80 (cdecl): arrays sized by the list, levels on the horizon.
    void __cdecl CWorldScene_RenderHorizon(void)
    {
        // Timed for the minute's line (lod::horizon::NotePass): two counter reads a pass, two more when it draws groups.
        LARGE_INTEGER passStart, drawStart{}, drawEnd{}, passEnd;
        QueryPerformanceCounter(&passStart);
        C44Matrix savedProjection = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        C44Matrix projection = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        stock::CWorldScene_BuildHorizonProjection(&projection);
        stock::C44Matrix_op_set(&(savedProjection), nullptr, stock::g_theGxDevicePtr->m_projection);
        [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, const C44Matrix &)>((*reinterpret_cast<void* const* const*>(wxl_o))[40])(wxl_o, nullptr, projection); }(stock::g_theGxDevicePtr);
        float minX = stock::g_theGxDevicePtr->m_viewport.m_x.m_l;
        float maxX = stock::g_theGxDevicePtr->m_viewport.m_x.m_h;
        float minY = stock::g_theGxDevicePtr->m_viewport.m_y.m_l;
        float maxY = stock::g_theGxDevicePtr->m_viewport.m_y.m_h;
        float minZ = stock::g_theGxDevicePtr->m_viewport.m_z.m_l;
        float maxZ = stock::g_theGxDevicePtr->m_viewport.m_z.m_h;
        stock::GxXformSetViewport(minX, maxX, minY, maxY, stock::s_horizonMinZ, stock::s_horizonMaxZ);
        stock::CGxDevice_RsPush(stock::g_theGxDevicePtr, nullptr);
        C44Matrix world = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        stock::C44Matrix_Translate(&(world), nullptr, C3Vector(-stock::CWorldScene_s_activeWorldView.x, -stock::CWorldScene_s_activeWorldView.y, -stock::CWorldScene_s_activeWorldView.z));
        stock::CGxDevice_XformPushAndSet(stock::g_theGxDevicePtr, nullptr, GxXform_World, world);

        CMapAreaLow* nextArea;

        for (CMapAreaLow* area = TSList_CMapAreaLow_TSGetExplicitLink_Head(&(stock::CWorldScene_sortTable.m_horizonChunkList)); area; area = nextArea) {
            nextArea = TSList_CMapAreaLow_TSGetExplicitLink_Next(&(stock::CWorldScene_sortTable.m_horizonChunkList), area);
            stock::CMap_RenderLowDetail(area);
            TSLink_CMapAreaLow_Unlink(&(area->m_horizonLink));
        }

        // The groups and their matrices, kept from frame to frame (the draw is single-threaded).
        static std::vector<CMapObjGroup*> groups;
        static std::vector<C44Matrix*> matrices;
        groups.clear(), matrices.clear();
        lod::horizon::Counters& counters = lod::horizon::Now();
        CMapObjDef* nextDef;

        for (CMapObjDef* def = TSList_CMapObjDef_TSGetExplicitLink_Head(&(stock::CWorldScene_sortTable.m_horizonMapObjList)); def; def = nextDef) {
            CMapObj* mapObj = def->m_owner;
            nextDef = TSList_CMapObjDef_TSGetExplicitLink_Next(&(stock::CWorldScene_sortTable.m_horizonMapObjList), def);
            const bool leveled = lod::horizon::Leveled(mapObj);

            for (int32_t i = 0; i < mapObj->m_groupInfoCount; i++) {
                if (leveled) {
                    // An exterior group at its coarsest level; while it loads, its base if already read, else nothing.
                    if (!(mapObj->m_groupInfo[i].m_flags & 0x8))
                        continue;
                    CMapObjGroup* group = lod::horizon::Pick(mapObj, static_cast<uint32_t>(i));
                    if (group) {
                        ++counters.levels;
                    } else if (stock::CMapObj_IsGroupLoaded(mapObj, nullptr, i)) {
                        group = stock::CMapObj_GetGroup(mapObj, nullptr, i, 0);
                        ++counters.bases;
                    } else {
                        ++counters.loading;
                    }
                    if (group && (group->m_flags & 0x8))
                        groups.push_back(group), matrices.push_back(&def->m_mat);
                } else if (stock::CMapObj_IsGroupLoaded(mapObj, nullptr, i)) {
                    CMapObjGroup* group = stock::CMapObj_GetGroup(mapObj, nullptr, i, 0);

                    if (group->m_flags & 0x8) {
                        groups.push_back(group);
                        matrices.push_back(&def->m_mat);
                    }
                } else if (!stock::CMapObj_IsGroupLoading(mapObj, nullptr, i)) {
                    stock::CMapObj_ReadGroup(mapObj, nullptr, i);
                    ++counters.read;
                }
            }

            TSLink_CMapObjDef_Unlink(&(def->m_horizonLink));
        }

        const uint32_t count = static_cast<uint32_t>(groups.size());
        ++counters.frames;
        counters.mostGroups = std::max(counters.mostGroups, count);

        if (count) {
            DayNight::DNInfo* info = stock::DayNight_GetInfo();
            GxRsSet(GxRs_FogStart, 0.0f);
            GxRsSet(GxRs_FogEnd, 1.0f);
            GxRsSet(GxRs_FogColor, *reinterpret_cast<int32_t*>(&info->m_fog.m_color));
            GxRsSet(GxRs_Fog, 1);
            GxRsSet(GxRs_Lighting, 0);
            int32_t a5 = -1;
            QueryPerformanceCounter(&drawStart);
            stock::CMapObj_RenderMapObjGroupsColor(groups.data(), count, matrices.data(), &world, &a5);
            QueryPerformanceCounter(&drawEnd);
        }

        GxXformPop(GxXform_World);
        stock::CGxDevice_RsPop(stock::g_theGxDevicePtr, nullptr);
        stock::GxXformSetViewport(minX, maxX, minY, maxY, minZ, maxZ);
        [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, const C44Matrix &)>((*reinterpret_cast<void* const* const*>(wxl_o))[40])(wxl_o, nullptr, savedProjection); }(stock::g_theGxDevicePtr);
        QueryPerformanceCounter(&passEnd);
        static LARGE_INTEGER frequency{};   // the counter's frequency does not change while the system runs
        if (!frequency.QuadPart)
            QueryPerformanceFrequency(&frequency);
        const double toMs = frequency.QuadPart ? 1000.0 / static_cast<double>(frequency.QuadPart) : 0.0;
        lod::horizon::NotePass(count, static_cast<double>(passEnd.QuadPart - passStart.QuadPart) * toMs,
                               static_cast<double>(drawEnd.QuadPart - drawStart.QuadPart) * toMs);
    }
}
