// SPDX-License-Identifier: GPL-3.0-or-later
// The map objects followed, the renderer told of them and of each frame, the minute's lines.

#include "building/Buildings.hpp"

#include "bind/RootSide.hpp"
#include "building/Colours.hpp"
#include "building/Message.hpp"
#include "building/Teller.hpp"
#include "draw/Config.hpp"
#include "draw/DecalCache.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "lod/Draw.hpp"

#include "wxl/Light.hpp"
#include "wxl/Log.hpp"
#include "wxl/PlaceLight.hpp"
#include "wxl/SceneFog.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/DayNight.hpp"
#include "wxl/offsets/free/S.hpp"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <format>

namespace wxl_modern_wmo::building
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uint64_t kEveryMs = 60000;
        constexpr uint32_t kDrawsMapObjects = 0x100;   ///< CWorld's enables: 0x007964A0 draws no group without it
        constexpr uint32_t kGroupMade = 0x1;           ///< CMapObjGroup::m_unkLoadedFlag
        /// The object the player points at (written at 0x00743CA5, cleared at 0x00743BF6): 0x007964A0 draws the placement of
        /// that GUID lighter.
        constexpr uintptr_t kPointedAt = 0x00CD7770;

        const wxl::GxBuilding* FindRenderer()
        {
            static const wxl::Service<wxl::GxBuilding> service;
            return service.Get();
        }

        bool CurrentLight(WXL_LightState& out)
        {
            static const wxl::Service<wxl::Light> service;
            const wxl::Light* light = service.Get();
            return light && light->Table()->Current(&out) != 0;
        }

        bool RetailFogRuns()
        {
            static const wxl::Service<wxl::SceneFog> service;
            const wxl::SceneFog* fog = service.Get();
            return fog && fog->Active();
        }

        bool g_on = false;
        bool g_byRenderer = false;             // as the last pass found it
        bool g_forget = false;                 // switched off: the renderer still has something told
        Teller g_teller;
        Counters g_counters;
        uint64_t g_logAt = 0;
        std::vector<WXL_GxBuildingVisible> g_visible;
        wxl::GxBuilding::Bits g_ready;
        bool g_toldFrame = false;

        bool SwitchedOn()
        {
            const ModernWmoDiagnosticsSettings* settings = draw::LiveDiagnostics();
            return g_on && settings && settings->BuildingsByRenderer;
        }

        uint64_t ClockNow()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }

        double ClockMs(uint64_t ticks)
        {
            static const double perMs = [] {
                LARGE_INTEGER hz;
                QueryPerformanceFrequency(&hz);
                return static_cast<double>(hz.QuadPart) / 1000.0;
            }();
            return static_cast<double>(ticks) / perMs;
        }

        Refusal MakeRoot(const void* root, uint32_t number, BuildingMessage& out, bool& later)
        {
            later = !MakeBuilding(static_cast<const CMapObj*>(root), number, out);
            return Refusal::None;
        }

        Refusal MakeOne(const void* key, const void* root, uint32_t number, uint32_t building, GroupMessage& out, bool& later)
        {
            const auto* group = static_cast<const CMapObjGroup*>(key);
            const uint8_t* flat = nullptr;
            // The batches laid on another's surface, which the client's draw asks for too: so many groups a frame.
            if (draw::g_config.decalBias > 0.0f)
            {
                flat = draw::DecalFlags(static_cast<const CMapObj*>(root), group);
                later = !flat && group->m_batchListCount > 1 && group->m_vertexList && group->m_indices && group->m_batchList;
                if (later)
                    return Refusal::None;
            }
            return MakeGroup(group, static_cast<const CMapObj*>(root), number, building, flat, out);
        }

        bool GlowNow(const void* root, uint32_t material, uint8_t (&out)[4])
        {
            return GlowOf(static_cast<const CMapObj*>(root)->m_materialList[material], out);
        }

        constexpr Teller::Maker kMaker = {&MakeRoot, &MakeOne, &GlowNow};

        /// One of the client's intrusive lists: where an object has its link, then the list's own link.
        struct List
        {
            ptrdiff_t link;
            uintptr_t previous, first;
        };

        /// Every placed group in view, in the client's order: fn(def group, its placement). The client takes each off the list as
        /// it draws it, so this is before its pass.
        template <class Fn>
        void EachInView(Fn&& fn)
        {
            if (!(*reinterpret_cast<const uint32_t*>(off::CWorld::enables) & kDrawsMapObjects))
                return;
            const List& list = *reinterpret_cast<const List*>(off::CWorldScene::s_sortedMapObjDefGroups);
            for (uintptr_t at = list.first; at && !(at & 1);)
            {
                const uintptr_t next = *reinterpret_cast<const uintptr_t*>(at + list.link + sizeof(uintptr_t));
                const auto* group = reinterpret_cast<const CMapObjDefGroup*>(at);
                // Its first parent link names the placement.
                const auto parent = reinterpret_cast<uintptr_t>(reinterpret_cast<const List&>(group->m_parentLinkList).first);
                if (parent && !(parent & 1))
                    if (auto* def = reinterpret_cast<CMapObjDef*>(reinterpret_cast<const CMapBaseObjLink*>(parent)->m_ref); def && def->m_owner)
                        fn(*group, *def);
                at = next;
            }
        }

        /// The group the client draws for a placed one, all its pixels or most of them; null: none.
        const CMapObjGroup* Drawn(const CMapObjDef& def, uint32_t index)
        {
            const lod::Pick pick = lod::PickAhead(def.m_owner, index, &def.m_invMat);
            const CMapObjGroup* level = pick.group;
            if (pick.fading)
            {
                const bool entering = pick.mix >= 0.5f;
                if (entering ? pick.enterEmpty : pick.leaveEmpty)
                    return nullptr;
                level = entering ? pick.group : pick.leaving;
            }
            else if (pick.kind == lod::Pick::kSkip)
                return nullptr;
            return level ? level : def.m_owner->m_mapObjGroupArray[index];
        }

        struct InView
        {
            const CMapObjGroup* group;
            const CMapObjDef* def;
            uint32_t marks;
        };
        std::vector<InView> g_inView;

        /// The groups in view and their places, these told to the teller.
        void Look()
        {
            g_inView.clear();
            const uint64_t pointedAt = *reinterpret_cast<const uint64_t*>(kPointedAt);
            EachInView([&](const CMapObjDefGroup& placed, const CMapObjDef& def) {
                if (placed.m_groupNum >= std::size(def.m_owner->m_mapObjGroupArray))
                    return;
                const CMapObjGroup* group = Drawn(def, placed.m_groupNum);
                if (!group || !(group->m_unkLoadedFlag & kGroupMade))
                    return;   // its file is not read yet: the client draws nothing of it either
                uint64_t guid;
                static_assert(sizeof def.m_objectGuid == sizeof guid);
                std::memcpy(&guid, &def.m_objectGuid, sizeof guid);
                const uint32_t marks = (static_cast<uint32_t>(placed.m_flags) & MAPOBJ_FLAG_INT_FOG ? WXL_GX_BUILDING_MARK_INTERIOR : 0u) |
                                       (guid && guid == pointedAt ? WXL_GX_BUILDING_MARK_HIGHLIGHTED : 0u);
                g_inView.push_back({group, &def, marks});
                g_teller.PlaceSeen(&def, def.m_owner, reinterpret_cast<const float*>(&def.m_mat), static_cast<uint32_t>(def.m_doodadSet));
            });
        }

        /// The frame's list from the groups in view, those not told counted. The count of those not told yet is the answer.
        uint32_t MakeList(uint32_t& ready, uint32_t& clients)
        {
            uint32_t untold = 0;
            g_visible.clear();
            for (const InView& seen : g_inView)
            {
                WXL_GxBuildingVisible entry{0u, 0u, seen.marks};
                const Teller::State group = g_teller.GroupOf(seen.group, entry.group), place = g_teller.PlaceOf(seen.def, entry.place);
                if (group == Teller::State::Told && place == Teller::State::Told && g_visible.size() < WXL_GX_BUILDING_MAX_VISIBLE)
                {
                    g_visible.push_back(entry);
                    ready += wxl::GxBuilding::IsReady(g_ready, entry.group);
                }
                else if (group == Teller::State::Waiting || (group == Teller::State::Told && place == Teller::State::Waiting))
                    ++untold;
                else
                    ++clients;
            }
            return untold;
        }

        void Colour(const CImVector& from, float (&to)[3])
        {
            to[0] = static_cast<float>(from.r) / 255.0f;
            to[1] = static_cast<float>(from.g) / 255.0f;
            to[2] = static_cast<float>(from.b) / 255.0f;
        }

        void SendFrame(const wxl::GxBuilding& renderer, uint32_t untold)
        {
            const auto& day = *reinterpret_cast<const DayNight::DNInfo*>(off::DayNight::g_dnInfo);
            WXL_GxBuildingFrame frame = wxl::GxBuilding::MakeFrame();
            // A map whose ground faces down (MPHD 0x20) turns the culling of its ground alone: the flag of such a frame is never set.
            Colour(day.m_light1.m_mid0, frame.windowSunColour);
            Colour(day.m_light1.m_mid1, frame.windowAmbient);
            const std::vector<WXL_GxBuildingGlow>& glows = g_teller.ChangedGlows(kMaker);
            frame.glows = glows.empty() ? nullptr : glows.data();
            frame.glowCount = static_cast<uint32_t>(glows.size());
            frame.visible = g_visible.empty() ? nullptr : g_visible.data();
            frame.visibleCount = static_cast<uint32_t>(g_visible.size());
            frame.untoldCount = untold;
            frame.drawCount = 0;   // the client draws them all

            uint32_t result = renderer.Frame(frame);
            WXL_GxBuildingLight light;
            WXL_GxGroundFog fog;
            if (result == WXL_GX_BUILDING_NO_LIGHT)
            {
                // The ground told none in this frame: the same values, made by the same code.
                WXL_LightState state = {};
                const bool retail = g_sources.light(state);
                light = wxl::GxBuilding::Light();
                wxl::FillPlaceLight(day.m_light0, retail ? &state : nullptr, light);
                if (!g_sources.screenFog() && wxl::FillClientFog(day.m_fog, fog))
                    light.fogs = &fog, light.fogCount = 1;
                frame.light = &light;
                ++g_counters.ownLight;
                result = renderer.Frame(frame);
            }
            if (result == WXL_GX_BUILDING_OK)
            {
                g_counters.glows += glows.size();
                g_teller.GlowsTaken();
                return;
            }
            ++g_counters.refusedFrames;
            if (!g_toldFrame && result == WXL_GX_BUILDING_INVALID)
            {
                g_toldFrame = true;
                wxl::Log::Warn("buildings: the renderer refused a frame: {} (further ones are counted)", renderer.LastError());
            }
        }

        void TellFrame(const wxl::GxBuilding& renderer)
        {
            Look();
            const auto& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
            const Teller::Sent sent = g_teller.Send(renderer, {camera.x, camera.y, camera.z}, kMaker);
            renderer.Ready(g_ready);
            uint32_t ready = 0, clients = 0;
            const uint32_t untold = MakeList(ready, clients);
            SendFrame(renderer, untold);

            Counters& c = g_counters;
            ++c.frames;
            c.listed += g_visible.size(), c.ready += ready, c.untold += untold, c.clients += clients;
            c.mostListed = std::max(c.mostListed, static_cast<uint32_t>(g_visible.size()));
            c.buildings += sent.buildings, c.groups += sent.groups, c.places += sent.places, c.gone += sent.gone, c.unnamed += sent.unnamed;
            c.bytes += sent.bytes, c.mostBytes = std::max(c.mostBytes, sent.bytes), c.putOff += sent.putOff;
        }

        void Log(uint32_t map, bool left)
        {
            for (const std::string& line : Lines(map, left))
                wxl::Log::Info("{}", line);
            g_counters = {};
            g_logAt = 0;
        }
    }

    Sources g_sources = {&FindRenderer, &CurrentLight, &RetailFogRuns};

    void Start() { g_on = true; }

    void RootRead(const CMapObj* root, bool newer)
    {
        if (g_on && g_sources.renderer())
            g_teller.RootRead(root, newer ? CheckRoot(root) : Refusal::Stock);
    }

    void RootFreed(const CMapObj* root)
    {
        if (g_on)
            g_teller.RootGone(root);
    }

    void GroupBegins(const CMapObjGroup* group)
    {
        if (g_on)
            colours::Drop(group);
    }

    void ColoursRead(const CMapObjGroup* group, const CMapObj* root, const uint8_t* list, uint32_t size)
    {
        if (!SwitchedOn() || !bind::SideOf(root) ||
            !colours::Written(root->m_header->m_flags, static_cast<uint32_t>(group->m_flags), group->m_transparencyBatchesCount))
            return;
        // A renderer that is not there yet: as switched off.
        if (const wxl::GxBuilding* renderer = g_sources.renderer(); renderer && renderer->Available())
            colours::Keep(group, list, size);
    }

    void GroupMade(const CMapObjGroup* group, const CMapObj* root)
    {
        if (!g_on || !g_sources.renderer())
            return;
        // Its file looked at now, so that a building with a group that cannot be told is not begun.
        GroupMessage message;
        const Refusal why = bind::SideOf(root) ? MakeGroup(group, root, 0, 0, nullptr, message) : Refusal::None;
        const CAaBox& box = group->m_bbox;
        g_teller.GroupMade(group, root, {(box.b.x + box.t.x) * 0.5f, (box.b.y + box.t.y) * 0.5f, (box.b.z + box.t.z) * 0.5f}, why);
    }

    void GroupFreed(const CMapObjGroup* group)
    {
        if (!g_on)
            return;
        g_teller.GroupGone(group);
        colours::Drop(group);
    }

    void PlaceFreed(const CMapObjDef* def)
    {
        if (g_on)
            g_teller.PlaceGone(def);
    }

    void MapLeft(uint32_t map)
    {
        Log(map, true);
        g_teller.MapLeft();
        g_inView.clear(), g_visible.clear();
    }

    void PassBegin()
    {
        const bool byRenderer = SwitchedOn();
        if (byRenderer != g_byRenderer)
        {
            g_byRenderer = byRenderer;
            g_forget = !byRenderer;
            g_logAt = 0;   // the lines' minute starts with the switch
        }
        if (!g_byRenderer && !g_forget)
            return;
        const wxl::GxBuilding* renderer = g_sources.renderer();
        if (!renderer || !renderer->Available())
            return;
        if (!g_byRenderer)
        {
            // Switched off: what the renderer was told is forgotten, then nothing more is said.
            if (g_teller.Forget(*renderer))
                g_forget = false;
            return;
        }
        const uint64_t start = ClockNow();
        TellFrame(*renderer);
        const uint64_t took = ClockNow() - start;
        g_counters.ticks += took, g_counters.worst = std::max(g_counters.worst, took);

        const uint64_t now = GetTickCount64();
        if (!g_logAt)
            g_logAt = now + kEveryMs;
        else if (now >= g_logAt)
            Log(*reinterpret_cast<const uint32_t*>(off::s_mapId), false);
    }

    void PassEnd() { lod::DropPicks(); }

    const Counters& Now() { return g_counters; }

    std::vector<std::string> Lines(uint32_t map, bool left)
    {
        const Counters& c = g_counters;
        if (!c.frames)
            return {};
        const auto frames = static_cast<double>(c.frames);
        const auto each = [&](uint64_t count) { return static_cast<double>(count) / frames; };
        const Teller::Tally t = g_teller.Count();
        const colours::Held kept = colours::Now();
        const std::string head = std::format("buildings told on map {} ({})", map, left ? "left" : "so far");
        std::vector<std::string> lines;
        lines.push_back(std::format("{}: of the placed groups in view of a frame {:.1f} told (at most {}), {:.1f} of them ready, {:.1f} not told yet, "
                                    "{:.1f} not to be told; the client draws them all ({} frames, {} not taken, {} with a light of their own)",
                                    head, each(c.listed), c.mostListed, each(c.ready), each(c.untold), each(c.clients), c.frames, c.refusedFrames,
                                    c.ownLight));
        lines.push_back(std::format("{}: told {} buildings, {} groups, {} places, {} lights of the night, {} gone, {} KiB (at most {} KiB a frame, {} "
                                    "frames put some off), {:.3f} ms each frame (worst {:.3f}); now {} of {} buildings, {} of {} groups and {} of {} places "
                                    "told, {} groups waiting; {} pictures without a known path; the colours of {} groups kept, {} KiB",
                                    head, c.buildings, c.groups, c.places, c.glows, c.gone, c.bytes >> 10, c.mostBytes >> 10, c.putOff,
                                    ClockMs(c.ticks) / frames, ClockMs(c.worst), t.toldBuildings, t.buildings, t.toldGroups, t.groups, t.toldPlaces,
                                    t.places, t.waiting, c.unnamed, kept.groups, kept.bytes >> 10));
        std::string why;
        for (size_t i = 1; i < static_cast<size_t>(Refusal::Count); ++i)
            if (t.refused[i])
                why += std::format("{} {}: {} (the first {})", why.empty() ? "" : ";", NameOf(static_cast<Refusal>(i)), t.refused[i],
                                   static_cast<const CMapObj*>(t.first[i])->m_wmoName);
        lines.push_back(std::format("{}: buildings not told, the client's whole:{}", head, why.empty() ? " none" : why));
        return lines;
    }
}
