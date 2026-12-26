// SPDX-License-Identifier: GPL-3.0-or-later
// The map objects followed, the renderer told of them and of each frame, the minute's lines.

#include "building/Buildings.hpp"

#include "bind/LevelBuild.hpp"
#include "bind/RootSide.hpp"
#include "building/Colours.hpp"
#include "building/LevelAmbient.hpp"
#include "building/Message.hpp"
#include "building/Teller.hpp"
#include "draw/Config.hpp"
#include "draw/DecalCache.hpp"
#include "draw/DiagnosticsSettings.hpp"
#include "draw/Gx.hpp"
#include "lod/Draw.hpp"

#include "wxl/Light.hpp"
#include "wxl/Log.hpp"
#include "wxl/PlaceLight.hpp"
#include "wxl/SceneFog.hpp"
#include "wxl/offsets/CMapObj.hpp"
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
        constexpr uint32_t kDoorsLessened = 0x2;       ///< the same: AttenTransVerts has been over its colours, or is not to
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
        bool g_possible = false;               // the client's draw of a group can leave one out
        Teller g_teller;
        Choice g_choice;
        Counters g_counters;
        uint64_t g_logAt = 0;
        wxl::GxBuilding::Bits g_ready;
        bool g_toldFrame = false, g_toldImpossible = false;
        // Of this map: the renderer draws; passes in a row that did not meet what was left out, said once; given up.
        bool g_toldDraws = false, g_toldAstray = false, g_givenUp = false;
        uint32_t g_astray = 0;

        bool SwitchedOn()
        {
            const ModernWmoDiagnosticsSettings* settings = draw::LiveDiagnostics();
            return g_on && settings && settings->BuildingsByRenderer && !g_givenUp;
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
            const auto* of = static_cast<const CMapObj*>(root);
            const uint8_t* flat = nullptr;
            // The batches laid on another's surface, which the client's draw asks for too: so many groups a frame.
            if (draw::g_config.decalBias > 0.0f)
            {
                const uint32_t batches = FileBatches(group);
                flat = draw::DecalFlags(of, group, batches);
                later = !flat && batches > 1 && group->m_vertexList && group->m_indices && group->m_batchList;
                if (later)
                    return Refusal::None;
            }
            const Refusal why = MakeGroup(group, of, number, building, flat, out);
            if (why == Refusal::None && out.group.batchCount && !out.group.ambient)
                out.group.ambient = levels::AmbientOf(group, of, later);
            return why;
        }

        bool GlowNow(const void* root, uint32_t material, uint8_t (&out)[4])
        {
            return GlowOf(static_cast<const CMapObj*>(root)->m_materialList[material], out);
        }

        constexpr Teller::Maker kMaker = {&MakeRoot, &MakeOne, &GlowNow};

        /// The lines' words for each Kept.
        constexpr const char* kKept[] = {"waiting to be told", "not ready", "ready in a building that waits for another of its groups",
                                         "of a building not to be told", "drawn into a texture", "that the client's draw cannot leave out",
                                         "in a frame the renderer did not take"};
        static_assert(std::size(kKept) == static_cast<size_t>(Kept::Count));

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

        /// What the client draws for a placed group: all its pixels or most of them, and in a fade the other ones; null: none.
        struct Levels
        {
            const CMapObjGroup *most = nullptr, *other = nullptr;
        };
        Levels Drawn(const CMapObjDef& def, uint32_t index)
        {
            const lod::Pick pick = lod::PickAhead(def.m_owner, index, &def.m_invMat);
            const CMapObjGroup* const base = def.m_owner->m_mapObjGroupArray[index];
            if (!pick.fading)
                return {pick.kind == lod::Pick::kSkip ? nullptr : pick.group ? pick.group : base, nullptr};
            const CMapObjGroup* const enters = pick.enterEmpty ? nullptr : pick.group ? pick.group : base;
            const CMapObjGroup* const leaves = pick.leaveEmpty ? nullptr : pick.leaving ? pick.leaving : base;
            return pick.mix >= 0.5f ? Levels{enters, leaves} : Levels{leaves, enters};
        }

        std::vector<InView> g_inView;

        /// The groups in view and their places, these told to the teller.
        void Look()
        {
            g_inView.clear();
            const uint64_t pointedAt = *reinterpret_cast<const uint64_t*>(kPointedAt);
            EachInView([&](const CMapObjDefGroup& placed, const CMapObjDef& def) {
                if (placed.m_groupNum >= std::size(def.m_owner->m_mapObjGroupArray))
                    return;
                const Levels levels = Drawn(def, placed.m_groupNum);
                const CMapObjGroup* const group = levels.most;
                if (group ? !(group->m_unkLoadedFlag & kGroupMade) : !levels.other)
                    return;   // its file is not read yet: the client draws nothing of it either
                // One its load left out stands there empty (native/CMapObjGroup_Create.cpp): no renderer hears of it, no building waits for it.
                if (uint32_t number; group && group->m_batchListCount <= 0 && g_teller.GroupOf(group, number) == Teller::State::Unknown)
                    return;
                uint64_t guid;
                static_assert(sizeof def.m_objectGuid == sizeof guid);
                std::memcpy(&guid, &def.m_objectGuid, sizeof guid);
                const uint32_t marks = (static_cast<uint32_t>(placed.m_flags) & MAPOBJ_FLAG_INT_FOG ? WXL_GX_BUILDING_MARK_INTERIOR : 0u) |
                                       (guid && guid == pointedAt ? WXL_GX_BUILDING_MARK_HIGHLIGHTED : 0u);
                g_inView.push_back({&def, &def.m_invMat, placed.m_groupNum, group, levels.other, marks});
                g_teller.PlaceSeen(&def, def.m_owner, reinterpret_cast<const float*>(&def.m_mat), static_cast<uint32_t>(def.m_doodadSet));
            });
        }

        bool IntoTexture()
        {
            const CGxDevice* device = draw::gx::Device();
            return device && (device->m_textureTarget[0].m_texture || device->m_textureTarget[1].m_texture);
        }

        /// What the client's draw of a group does to the group itself, once, and others read after: the first list of colours
        /// lessened at its doors (AttenTransVerts, 0x007D78C0), which gives the models of the room their light and is in the
        /// vertices that the shadow pass fills. The renderer's is the copy made before.
        void LessenDoors(const void* drawn)
        {
            auto* group = static_cast<CMapObjGroup*>(const_cast<void*>(drawn));
            if (group && (group->m_unkLoadedFlag & (kGroupMade | kDoorsLessened)) == kGroupMade)
                reinterpret_cast<void(__fastcall*)(CMapObj*, void*, CMapObjGroup*)>(off::CMapObj::AttenTransVerts)(group->m_parent, nullptr, group);
        }

        void Colour(const CImVector& from, float (&to)[3])
        {
            to[0] = static_cast<float>(from.r) / 255.0f;
            to[1] = static_cast<float>(from.g) / 255.0f;
            to[2] = static_cast<float>(from.b) / 255.0f;
        }

        /// The frame told. False: the renderer draws nothing of it.
        bool SendFrame(const wxl::GxBuilding& renderer)
        {
            const auto& day = *reinterpret_cast<const DayNight::DNInfo*>(off::DayNight::g_dnInfo);
            WXL_GxBuildingFrame frame = wxl::GxBuilding::MakeFrame();
            // A map whose ground faces down (MPHD 0x20) turns the culling of its ground alone: the flag of such a frame is never set.
            Colour(day.m_light1.m_mid0, frame.windowSunColour);
            Colour(day.m_light1.m_mid1, frame.windowAmbient);
            const std::vector<WXL_GxBuildingGlow>& glows = g_teller.ChangedGlows(kMaker);
            frame.glows = glows.empty() ? nullptr : glows.data();
            frame.glowCount = static_cast<uint32_t>(glows.size());
            const std::vector<WXL_GxBuildingVisible>& visible = g_choice.List();
            frame.visible = visible.empty() ? nullptr : visible.data();
            frame.visibleCount = static_cast<uint32_t>(visible.size());
            frame.untoldCount = g_choice.KeptFor(Kept::Untold);
            frame.drawCount = g_choice.DrawCount();

            uint32_t result = renderer.Frame(frame);
            WXL_GxBuildingLight light;
            WXL_GxGroundFog fog;
            if (result == WXL_GX_BUILDING_NO_LIGHT)
            {
                // The ground told none in this frame: the same values, made by the same code.
                WXL_LightState state = {};
                const bool retail = g_sources.light(state);
                light = wxl::GxBuilding::Light();
                wxl::FillPlaceLight(day.m_light1, retail ? &state : nullptr, light);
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
                return true;
            }
            ++g_counters.refusedFrames;
            if (!g_toldFrame && result == WXL_GX_BUILDING_INVALID)
            {
                g_toldFrame = true;
                wxl::Log::Warn("buildings: the renderer refused a frame: {} (further ones are counted)", renderer.LastError());
            }
            return false;
        }

        /// The renderer told of the frame, and g_leftOut what it draws of it.
        void TellFrame(const wxl::GxBuilding& renderer)
        {
            Look();
            const auto& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
            const Teller::Sent sent = g_teller.Send(renderer, {camera.x, camera.y, camera.z}, kMaker);
            renderer.Ready(g_ready);
            g_choice.Make(g_inView, g_teller, g_ready, !g_possible ? Kept::NotReplaced : IntoTexture() ? Kept::Texture : Kept::Count);
            if (SendFrame(renderer))
            {
                g_choice.Taken(g_teller);
                for (const InView& seen : g_inView)
                    if (g_leftOut.Has(seen.matrix, seen.index))
                        LessenDoors(seen.group), LessenDoors(seen.other);
                if (g_choice.Drawn() && !g_toldDraws)
                {
                    g_toldDraws = true;
                    wxl::Log::Info("buildings: the renderer draws on map {} from now on: {} of the {} placed groups in view in its first frame, the "
                                   "client the others", *reinterpret_cast<const uint32_t*>(off::s_mapId), g_choice.Drawn(), g_inView.size());
                }
            }
            else
                g_choice.NotTaken();

            Counters& c = g_counters;
            const auto listed = static_cast<uint32_t>(g_choice.List().size());
            ++c.frames;
            c.listed += listed, c.ready += g_choice.Ready(), c.drawn += g_choice.Drawn(), c.twice += g_choice.Twice();
            for (size_t i = 0; i < static_cast<size_t>(Kept::Count); ++i)
                c.kept[i] += g_choice.KeptFor(static_cast<Kept>(i));
            c.mostListed = std::max(c.mostListed, listed);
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

    void Allow(bool leavesOut) { g_possible = leavesOut; }

    void RootRead(const CMapObj* root, bool newer)
    {
        if (g_on && g_sources.renderer())
            g_teller.RootRead(root, newer ? CheckRoot(root) : Refusal::Stock);
    }

    void RootFreed(const CMapObj* root)
    {
        if (!g_on)
            return;
        g_teller.RootGone(root);
        levels::RootFreed(root);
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
        if (bind::g_levelBuild.active)
            levels::Made(group, bind::g_levelBuild.index);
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
        levels::GroupFreed(group);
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
        g_inView.clear(), g_leftOut.Clear();
        g_toldDraws = g_toldAstray = g_givenUp = false;
        g_astray = 0;
    }

    void PassBegin()
    {
        g_leftOut.Clear();
        const bool byRenderer = SwitchedOn();
        if (byRenderer != g_byRenderer)
        {
            g_byRenderer = byRenderer;
            g_forget = !byRenderer;
            g_logAt = 0;   // the lines' minute starts with the switch
            g_toldDraws = false, g_astray = 0;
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
        if (!g_possible && !g_toldImpossible)
        {
            g_toldImpossible = true;
            wxl::Log::Warn("buildings: the client's draw of a group is not observed: the renderer is told the buildings and draws none of them");
        }
        const uint64_t start = ClockNow();
        levels::NewFrame();
        TellFrame(*renderer);
        const uint64_t took = ClockNow() - start;
        g_counters.ticks += took, g_counters.worst = std::max(g_counters.worst, took);

        const uint64_t now = GetTickCount64();
        if (!g_logAt)
            g_logAt = now + kEveryMs;
        else if (now >= g_logAt)
            Log(*reinterpret_cast<const uint32_t*>(off::s_mapId), false);
    }

    void PassEnd()
    {
        lod::DropPicks();
        const uint32_t asked = g_leftOut.Asked(), met = g_leftOut.Met();
        g_leftOut.Clear();
        if (asked == met)
        {
            g_astray = asked ? 0 : g_astray;
            return;
        }
        ++g_counters.astray;
        if (!g_toldAstray)
        {
            g_toldAstray = true;
            wxl::Log::Warn("buildings: {} placed groups were left to the renderer, the client's pass came to such a group {} times: the two do not "
                           "agree on what is in view (said once a map)", asked, met);
        }
        if (++g_astray < kMostAstray)
            return;
        g_givenUp = true;
        wxl::Log::Warn("buildings: {} such passes in a row: the client draws every building until the next map, as with BuildingsByRenderer off",
                       kMostAstray);
    }

    const Counters& Now() { return g_counters; }

    std::vector<std::string> Lines(uint32_t map, bool left)
    {
        const Counters& c = g_counters;
        if (!c.frames)
            return {};
        const auto frames = static_cast<double>(c.frames);
        const auto each = [&](uint64_t count) { return static_cast<double>(count) / frames; };
        const Teller::Tally t = g_teller.Count();
        const colours::Held copies = colours::Now();
        const std::string head = std::format("buildings told on map {} ({})", map, left ? "left" : "so far");
        std::vector<std::string> lines;
        uint64_t byClient = 0;
        std::string kept;
        for (size_t i = 0; i < static_cast<size_t>(Kept::Count); ++i)
            if (c.kept[i])
            {
                byClient += c.kept[i];
                kept += std::format("{} {:.1f} {}", kept.empty() ? ":" : ",", each(c.kept[i]), kKept[i]);
            }
        lines.push_back(std::format("{}: of the placed groups in view of a frame the renderer drew {:.1f} and the client {:.1f}{}; {} of {} places are the "
                                    "renderer's now", head, each(c.drawn), each(byClient), kept, t.startedPlaces, t.places));
        lines.push_back(std::format("{}: of the placed groups in view of a frame {:.1f} listed (at most {}), {:.1f} of them ready ({} frames, {} not taken, "
                                    "{} with a light of their own); {} in a list already; {} passes that did not meet what was left to the renderer",
                                    head, each(c.listed), c.mostListed, each(c.ready), c.frames, c.refusedFrames, c.ownLight, c.twice, c.astray));
        lines.push_back(std::format("{}: told {} buildings, {} groups, {} places, {} lights of the night, {} gone, {} KiB (at most {} KiB a frame, {} "
                                    "frames put some off), {:.3f} ms each frame (worst {:.3f}); now {} of {} buildings, {} of {} groups and {} of {} places "
                                    "told, {} groups waiting; {} pictures without a known path; the colours of {} groups kept, {} KiB",
                                    head, c.buildings, c.groups, c.places, c.glows, c.gone, c.bytes >> 10, c.mostBytes >> 10, c.putOff,
                                    ClockMs(c.ticks) / frames, ClockMs(c.worst), t.toldBuildings, t.buildings, t.toldGroups, t.groups, t.toldPlaces,
                                    t.places, t.waiting, c.unnamed, copies.groups, copies.bytes >> 10));
        std::string why;
        for (size_t i = 1; i < static_cast<size_t>(Refusal::Count); ++i)
            if (t.refused[i])
                why += std::format("{} {}: {} (the first {})", why.empty() ? "" : ";", NameOf(static_cast<Refusal>(i)), t.refused[i],
                                   static_cast<const CMapObj*>(t.first[i])->m_wmoName);
        lines.push_back(std::format("{}: buildings not told, the client's whole:{}", head, why.empty() ? " none" : why));
        return lines;
    }
}
