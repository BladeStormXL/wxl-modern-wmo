// SPDX-License-Identifier: GPL-3.0-or-later
// CWorldScene::RenderHorizon replaced whole: the frame's horizon. Under the horizon projection, the horizon's depth
// range and a world transform centred on the camera, it draws the listed low-detail terrain areas, then every exterior
// group of the listed map object placements in one call, fogged by the day-night fog; both lists are emptied and a
// missing group is asked for. The device's projection, viewport, render states and world transform are then put back.
// Our changes: every listed group is drawn (no fixed bound), and a root with levels draws at its coarsest ready level
// (or its base when already read), never reading its base for the horizon (lod::horizon).

#include "client/Types.hpp"
#include "draw/Gx.hpp"
#include "lod/Horizon.hpp"
#include "native/Natives.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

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
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace horizon = ::wxl_modern_wmo::lod::horizon;

        /// The bit that marks a list's terminator in a link's next pointer.
        constexpr uintptr_t kTerminatorBit = 1;
        /// The device's XformSetProjection, by its slot in the device's table.
        constexpr uint32_t kSetProjectionSlot = 40;
        /// An exterior group (CMapObjGroup::m_flags, and MOGI's flags).
        constexpr uint32_t kExterior = 0x8;
        /// The draw's last argument: the value its int points at.
        constexpr int32_t kAllGroups = -1;

        bool EndOfList(const void* node)
        {
            return node == nullptr || (reinterpret_cast<uintptr_t>(node) & kTerminatorBit) != 0;
        }

        C44Matrix Identity()
        {
            C44Matrix m{};
            m.a0 = m.b1 = m.c2 = m.d3 = 1.0f;
            return m;
        }

        /// A node taken out of its list by its link `member` (its neighbours joined, its link cleared); nothing when it is
        /// in none.
        template <class Node, class Link>
        void Unlink(Node& node, Link Node::*member)
        {
            Link& link = node.*member;
            Link* previous = link.m_prevLink;
            if (previous == nullptr)
                return;
            auto* next = link.m_next;
            previous->m_next = next;
            if (next != nullptr) {
                const uintptr_t at = reinterpret_cast<uintptr_t>(next);
                Link* nextLink = (at & kTerminatorBit) != 0 ? reinterpret_cast<Link*>(at & ~kTerminatorBit) : &(next->*member);
                nextLink->m_prevLink = previous;
            }
            link.m_prevLink = nullptr;
            link.m_next = nullptr;
        }

        // The client's functions, at their addresses (thiscall through __fastcall with an unused edx).
        void SetProjection(CGxDevice* device, const C44Matrix* projection)
        {
            using Fn = void(__fastcall*)(CGxDevice*, void*, const C44Matrix*);
            reinterpret_cast<Fn>(device->vftable[kSetProjectionSlot])(device, nullptr, projection);
        }

        void SetViewport(float xl, float xh, float yl, float yh, float zl, float zh)
        {
            reinterpret_cast<void(__cdecl*)(float, float, float, float, float, float)>(off::GxXformSetViewport)(xl, xh, yl, yh, zl, zh);
        }

        void DeviceCall(CGxDevice* device, uintptr_t function)
        {
            reinterpret_cast<void(__fastcall*)(CGxDevice*, void*)>(function)(device, nullptr);
        }

        int32_t RootQuery(CMapObj* root, uintptr_t function, uint32_t index)
        {
            return reinterpret_cast<int32_t(__fastcall*)(CMapObj*, void*, uint32_t)>(function)(root, nullptr, index);
        }

        CMapObjGroup* GetGroup(CMapObj* root, uint32_t index)
        {
            using Fn = CMapObjGroup*(__fastcall*)(CMapObj*, void*, uint32_t, int32_t);
            return reinterpret_cast<Fn>(off::CMapObj::GetGroup)(root, nullptr, index, 0);
        }

        void ReadGroup(CMapObj* root, uint32_t index)
        {
            reinterpret_cast<void(__fastcall*)(CMapObj*, void*, uint32_t)>(off::CMapObj::ReadGroup)(root, nullptr, index);
        }

        /// A render state set as the device's own setter does: nothing without a context, else marked dirty (the old value
        /// still in place) and written when it differs. Floats compare as floats (NaN differs, -0 equals 0), the others
        /// by their 32 bits.
        template <class Value>
        void SetState(CGxDevice* device, EGxRenderState state, Value value)
        {
            static_assert(sizeof(Value) == sizeof(uint32_t));
            if (device->m_context == 0)
                return;
            auto& slot = device->m_appRenderStates.m_data[state].m_value.m_data;
            Value current;
            std::memcpy(&current, &slot, sizeof current);
            if (current == value)
                return;
            using DirtyFn = void(__fastcall*)(CGxDevice*, void*, uint32_t);
            reinterpret_cast<DirtyFn>(off::CGxDevice::IRsDirty)(device, nullptr, static_cast<uint32_t>(state));
            std::memcpy(&slot, &value, sizeof value);
        }

        // The frame's groups and their placements' matrices, in drawing order (kept from frame to frame: one thread).
        std::vector<CMapObjGroup*> g_groups;
        std::vector<C44Matrix*> g_matrices;

        /// The group the horizon draws for index `index` of a root with levels: its coarsest ready level, else its base
        /// when already read. An interior group by MOGI is skipped without a call; the base is never read here.
        CMapObjGroup* LeveledGroup(CMapObj* root, uint32_t index)
        {
            if ((root->m_groupInfo[index].m_flags & kExterior) == 0)
                return nullptr;
            CMapObjGroup* group = horizon::Pick(root, index);
            if (group == nullptr && RootQuery(root, off::CMapObj::IsGroupLoaded, index) != 0)
                group = GetGroup(root, index);
            return group;
        }

        /// The group the horizon draws for index `index` of a root without levels, as the client: the loaded group, else
        /// its read asked for when not already under way.
        CMapObjGroup* BaseGroup(CMapObj* root, uint32_t index)
        {
            if (RootQuery(root, off::CMapObj::IsGroupLoaded, index) != 0)
                return GetGroup(root, index);
            if (RootQuery(root, off::CMapObj::IsGroupLoading, index) == 0)
                ReadGroup(root, index);
            return nullptr;
        }

        /// The listed low-detail areas drawn and taken out of the list.
        void DrawAreas(CSortTable& table)
        {
            for (CMapAreaLow* area = table.m_horizonChunkList.m_terminator.m_next; !EndOfList(area);) {
                CMapAreaLow* next = area->m_horizonLink.m_next;
                reinterpret_cast<void(__cdecl*)(CMapAreaLow*)>(off::CMap::RenderLowDetail)(area);
                Unlink(*area, &CMapAreaLow::m_horizonLink);
                area = next;
            }
        }

        /// The exterior groups of the listed placements gathered with their matrices, each placement taken out of the list.
        void GatherGroups(CSortTable& table)
        {
            for (CMapObjDef* def = table.m_horizonMapObjList.m_terminator.m_next; !EndOfList(def);) {
                CMapObjDef* next = def->m_horizonLink.m_next;
                CMapObj* root = def->m_owner;
                const int32_t count = root->m_groupInfoCount;
                if (count > 0) {
                    const bool leveled = horizon::Leveled(root);
                    for (uint32_t i = 0; i < static_cast<uint32_t>(count); ++i) {
                        CMapObjGroup* group = leveled ? LeveledGroup(root, i) : BaseGroup(root, i);
                        if (group != nullptr && (static_cast<uint32_t>(group->m_flags) & kExterior) != 0) {
                            g_groups.push_back(group);
                            g_matrices.push_back(&def->m_mat);
                        }
                    }
                }
                Unlink(*def, &CMapObjDef::m_horizonLink);
                def = next;
            }
        }

        /// The gathered groups drawn in one call under the day-night fog.
        void DrawGroups(CGxDevice* device, const C44Matrix& world)
        {
            using InfoFn = const DayNight::DNInfo*(__cdecl*)();
            const DayNight::DNInfo* info = reinterpret_cast<InfoFn>(off::DayNight::GetInfo)();
            uint32_t fogColor;
            std::memcpy(&fogColor, &info->m_fog.m_color, sizeof fogColor);
            SetState(device, GxRs_FogStart, 0.0f);
            SetState(device, GxRs_FogEnd, 1.0f);
            SetState(device, GxRs_FogColor, fogColor);
            SetState(device, GxRs_Fog, uint32_t{1});
            SetState(device, GxRs_Lighting, uint32_t{0});
            int32_t which = kAllGroups;
            using DrawFn = void(__cdecl*)(CMapObjGroup**, uint32_t, C44Matrix**, const C44Matrix*, int32_t*);
            reinterpret_cast<DrawFn>(off::CMapObj::RenderMapObjGroupsColor)(g_groups.data(), static_cast<uint32_t>(g_groups.size()),
                                                                             g_matrices.data(), &world, &which);
        }
    }

    void __cdecl CWorldScene_RenderHorizon()
    {
        CGxDevice* device = draw::gx::Device();

        C44Matrix projection = Identity();
        reinterpret_cast<void(__cdecl*)(C44Matrix*)>(off::CWorldScene::BuildHorizonProjection)(&projection);
        const C44Matrix savedProjection = device->m_projection;
        SetProjection(device, &projection);

        const float xl = device->m_viewport.m_x.m_l, xh = device->m_viewport.m_x.m_h;
        const float yl = device->m_viewport.m_y.m_l, yh = device->m_viewport.m_y.m_h;
        const float zl = device->m_viewport.m_z.m_l, zh = device->m_viewport.m_z.m_h;
        SetViewport(xl, xh, yl, yh, *reinterpret_cast<const float*>(off::s_horizonMinZ), *reinterpret_cast<const float*>(off::s_horizonMaxZ));
        DeviceCall(device, off::CGxDevice::RsPush);

        C44Matrix world = Identity();
        const C3Vector& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
        const C3Vector toCamera{-camera.x, -camera.y, -camera.z};
        reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector*)>(off::C44Matrix::Translate)(&world, nullptr, &toCamera);
        using PushFn = void(__fastcall*)(CGxDevice*, void*, uint32_t, const C44Matrix*);
        reinterpret_cast<PushFn>(off::CGxDevice::XformPushAndSet)(device, nullptr, GxXform_World, &world);

        auto& table = *reinterpret_cast<CSortTable*>(off::CWorldScene::sortTable);
        DrawAreas(table);
        g_groups.clear();
        g_matrices.clear();
        GatherGroups(table);

        const auto drawn = static_cast<uint32_t>(g_groups.size());
        uint32_t& most = horizon::Now().mostGroups;
        most = std::max(most, drawn);
        if (drawn != 0)
            DrawGroups(device, world);

        CGxMatrixStack& worldStack = device->m_xforms[GxXform_World];
        if (worldStack.m_level != 0)
            --worldStack.m_level;
        worldStack.m_dirty = 1;

        DeviceCall(device, off::CGxDevice::RsPop);
        SetViewport(xl, xh, yl, yh, zl, zh);
        SetProjection(device, &savedProjection);
    }
}
