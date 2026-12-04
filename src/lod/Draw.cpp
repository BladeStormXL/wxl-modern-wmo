// SPDX-License-Identifier: GPL-3.0-or-later
// The level of each def group, its holds on the level groups, and the slot guard.

#include "lod/Draw.hpp"

#include "bind/RootSide.hpp"
#include "lod/Config.hpp"
#include "lod/Levels.hpp"
#include "lod/Select.hpp"
#include "lod/Store.hpp"

#include "wxl/lod/Blend.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/World.hpp"
#include <algorithm>
#include <cmath>
#include "wxl/offsets/CWorldScene.hpp"

#include <cstddef>
#include <cstdint>
#include <windows.h>
#include <utility>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_wmo::lod
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace blend = ::wxl::lod::blend;

        // The def's matrix RenderGroup is given: the platform's field offset, held to the generated layout.
        constexpr uintptr_t kInvMatAt = off::CMapObjDef::fields::m_invMat;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
        static_assert(offsetof(CMapObjDef, m_invMat) == kInvMatAt);
#pragma clang diagnostic pop
        constexpr float kForgetSeconds = 1.0f;
        constexpr float kRetrySeconds = 1.0f;   // a level the memory cap refused, asked again after

        /// A def group's level: the level shown with its fraction (wxl/lod/Blend.hpp), and the level groups it holds (those it
        /// draws or passes through next, by their file's level: a level without a file draws the one below's).
        struct State
        {
            CMapObj* root = nullptr;
            uint32_t index = 0;
            blend::Shown shown;
            uint32_t holds = 0, refused = 0;   ///< file levels held, refused by the memory cap (bit L, L >= 1)
            float unseen = 0.0f, retry = 0.0f;
            uint64_t frame = 0;                ///< the frame it last moved in (a group drawn twice in a frame moves once)
            bool moved = false;
            // What is asked again every frame, kept: the files of the group at each level (fixed per root and group), and the
            // level groups held (a held level group stays made and textured while it is held).
            uint32_t mask = 0;
            bool maskKnown = false;
            CMapObjGroup* groups[blend::kMaxLevels] = {};
        };
        std::unordered_map<const CMapObjDefGroup*, State> g_states;
        std::unordered_set<const CMapObj*> g_dropping;
        DrawCounters g_draws;

        // The frame: its time, the camera's distance from the player held, whether the camera alone moved.
        float g_seconds = 0.0f, g_orbit = 0.0f;
        bool g_cameraOnly = false;
        C3Vector g_lastPlayer{}, g_lastCamera{};
        uint64_t g_stepFrame = 1;

        const C3Vector& Player() { return *reinterpret_cast<const C3Vector*>(off::World::s_currentWorldPos); }
        const C3Vector& Camera() { return *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos); }
        /// The point the camera turns round: its target (CWorldScene::Update, Wow.exe 0x00795400), above the feet, so the
        /// feet's distance to the camera moves with its pitch.
        const C3Vector& Pivot() { return *reinterpret_cast<const C3Vector*>(off::CWorldScene::camTarget); }
        float Between(const C3Vector& a, const C3Vector& b)
        {
            const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        /// How far a point stands from a def group's box (0 inside it), in yards.
        float BoxDistance(const CAaBox& box, const C3Vector& p)
        {
            const float dx = std::max({box.b.x - p.x, 0.0f, p.x - box.t.x});
            const float dy = std::max({box.b.y - p.y, 0.0f, p.y - box.t.y});
            const float dz = std::max({box.b.z - p.z, 0.0f, p.z - box.t.z});
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        std::vector<std::pair<std::string, std::string>> g_missing;   // (root, the first texture file it lacked)

        CMapObjDefGroup* DefGroupOf(CMapObjDef* def, uint32_t index)
        {
            auto& groups = def->m_defGroups;
            const bool dynamic = groups.m_count == 0xFFFFFFFFu;
            const uint32_t count = dynamic ? groups.m_dynamic.m_count : groups.m_count;
            // The def groups usually lie by group number: the one at the index first.
            if (index < count)
                if (CMapObjDefGroup* g = dynamic ? groups.m_dynamic.m_data[index] : groups.m_inline[index]; g && g->m_groupNum == index)
                    return g;
            for (uint32_t i = 0; i < count; ++i)
                if (CMapObjDefGroup* g = dynamic ? groups.m_dynamic.m_data[i] : groups.m_inline[i]; g && g->m_groupNum == index)
                    return g;
            return nullptr;
        }

        // The level path's own clock: one frame in eight is timed (two counter reads a group on those frames only).
        uint64_t Now()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }
        bool g_timed = false;
        uint64_t g_frameNo = 0, g_frameTicks = 0, g_ticks = 0, g_timedFrames = 0, g_timedCalls = 0, g_frameCalls = 0;

        struct Timer
        {
            uint64_t start = g_timed ? Now() : 0;
            ~Timer()
            {
                if (start)
                    g_frameTicks += Now() - start;
            }
        };

        void Unhold(State& s, uint32_t file)
        {
            if (file && (s.holds >> file & 1))
                Release(s.root, s.index, file);
            s.holds &= ~(1u << file);
            s.groups[file] = nullptr;
        }

        void DropAll(State& s)
        {
            for (uint32_t file = 1; file < blend::kMaxLevels; ++file)
                Unhold(s, file);
        }

        /// The level group of a file level held, looked up in the store once while it stays held (null while it loads).
        CMapObjGroup* GroupOf(State& s, uint32_t file)
        {
            if (!file || !(s.holds >> file & 1))
                return nullptr;
            if (!s.groups[file])
                s.groups[file] = Drawable(s.root, s.index, file);
            return s.groups[file];
        }

        void NoteMissing(const CMapObj* root, const char* file)
        {
            ++g_draws.missingTexture;
            for (const auto& [name, first] : g_missing)
                if (name == root->m_wmoName)
                    return;
            if (g_missing.size() < 64)
                g_missing.emplace_back(root->m_wmoName, file);
        }

        /// Whether a file level can be drawn whole now (the base always; a level made, held and its textures loaded:
        /// checked every frame, a texture purged since would be drawn by the client's green default).
        bool FileReady(State& s, uint32_t file)
        {
            if (!file)
                return true;
            CMapObjGroup* group = GroupOf(s, file);
            if (!group)
                return false;
            const char* missing = nullptr;
            if (TexturesLoaded(s.root, group, &missing))
                return true;
            if (missing)
                NoteMissing(s.root, missing);
            return false;
        }

        Pick Base()
        {
            ++g_draws.base;
            return {};
        }

        /// What one level draws: nothing (an interior group dropped there), the base (group null) or a level group.
        struct Side
        {
            bool empty = false;
            uint32_t file = 0;
            CMapObjGroup* group = nullptr;
        };
        Side SideAt(State& s, uint32_t level, bool interior)
        {
            const Choice c = Resolve(level, s.mask, interior);
            if (!c.drawn)
                return {true, 0, nullptr};
            return {false, c.level, GroupOf(s, c.level)};
        }
    }

    namespace
    {
        Pick ChooseLevel(CMapObj* root, uint32_t index, const C44Matrix* invMat);
    }

    Pick Choose(CMapObj* root, uint32_t index, const C44Matrix* invMat)
    {
        const Timer timer;
        g_frameCalls += g_timed;
        return ChooseLevel(root, index, invMat);
    }

    namespace
    {
    /// The level shown moved once a frame: toward the level its distance asks for, the levels it draws or passes
    /// through held.
    void StepLevel(State& s, CMapObjDefGroup* defGroup, const bind::RootSide& side, bool viewer, bool interior, bool fresh)
    {
        const Config& config = Current();
        // The distance from the camera's target to the box less the camera's held orbit: the camera turning round the
        // player changes nothing (validated).
        const float distance = blend::ViewDistance(BoxDistance(defGroup->m_bbox, Pivot()), BoxDistance(defGroup->m_bbox, Camera()),
                                                   g_orbit, config.orbitMax, true);
        const bool shadersOff = *reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders) == 0;
        const bool wanted = config.fadeSeconds > 0.0f, fades = wanted && !shadersOff;
        const uint32_t levels = std::min<uint32_t>(side.levels, blend::kMaxLevels);
        float starts[blend::kMaxLevels] = {}, widths[blend::kMaxLevels] = {};
        for (uint32_t l = 1; l < levels; ++l) {
            starts[l - 1] = Start(config.thresholds, l, defGroup->m_sphere.r);
            widths[l - 1] = fades ? blend::BandWidth(starts[l - 1], l > 1 ? starts[l - 2] : 0.0f, config.bandYards, config.bandShare) : 0.0f;
        }
        // The placement the camera is in: its base.
        const float target = viewer ? 0.0f : blend::Target(starts, widths, levels, distance, config.thresholds.hysteresis, s.shown.level);

        // The file levels drawn or passed through next held, the others given back; one the memory cap refused asked
        // again after a while.
        const uint32_t needed = (blend::Needed(s.shown.level, target) |
                                 (viewer ? 0u : blend::Ahead(starts, widths, levels, distance, config.preloadYards, config.thresholds.hysteresis, s.shown.level))) &
                                ((1u << levels) - 1);
        uint32_t files = 0;
        for (uint32_t l = 1; l < levels; ++l)
            if (needed >> l & 1)
                if (const Choice c = Resolve(l, s.mask, interior); c.drawn && c.level)
                    files |= 1u << c.level;
        for (uint32_t file = 1; file < levels; ++file) {
            const uint32_t bit = 1u << file;
            if ((s.holds & bit) && !(files & bit))
                Unhold(s, file);
            else if ((files & bit) && !(s.holds & bit) && (!(s.refused & bit) || s.retry <= 0.0f)) {
                // Paced (LodOpensPerFrame): a level whose file waits its frame is asked again the next, not after a second.
                if (const Hold hold = Acquire(s.root, s.index, file, false, true); hold.held)
                    s.holds |= bit, s.refused &= ~bit;
                else if (!hold.busy)
                    s.refused |= bit, s.retry = kRetrySeconds;
            }
        }
        // The levels that can be drawn now: a level drawing nothing (an interior dropped) or the base always can.
        uint32_t ready = 1;
        for (uint32_t l = 1; l < levels; ++l)
            if (needed >> l & 1) {
                const Choice c = Resolve(l, s.mask, interior);
                if (!c.drawn || FileReady(s, c.level))
                    ready |= 1u << l;
            }
        const float before = s.shown.level;
        const blend::Moved m = blend::Step(s.shown, target, ready, g_seconds, fades ? 1.0f / config.fadeSeconds : 0.0f, fresh);
        s.moved = s.shown.level != before;
        g_draws.loading += m.held;
        g_draws.fadesStarted += m.started, g_draws.fadesEnded += m.ended, g_draws.fadesReversed += m.reversed, g_draws.fadesCut += m.cut;
        g_draws.snapped += m.snapped, g_draws.timed += m.timed, g_draws.held += m.held;
        g_draws.late += m.late, g_draws.lateGap += m.lateGap;
        g_draws.fadesRefusedNoShaders += wanted && !fades && s.moved && !fresh;
        g_draws.moved += s.moved && !fresh, g_draws.movedCameraOnly += s.moved && !fresh && g_cameraOnly;
    }

    Pick ChooseLevel(CMapObj* root, uint32_t index, const C44Matrix* invMat)
    {
        const Config& config = Current();
        const int32_t mode = *reinterpret_cast<const int32_t*>(off::CMapObj::s_renderMode);
        if (!config.enabled || !root || !invMat || (mode >= 0 && mode <= 4))
            return {};
        const bind::RootSide* side = bind::SideOf(root);
        if (!side || side->levels <= 1 || index >= side->groups)
            return {};
        auto* def = reinterpret_cast<CMapObjDef*>(reinterpret_cast<uintptr_t>(invMat) - kInvMatAt);
        if (def->m_owner != root)
            return {};
        CMapObjDefGroup* defGroup = DefGroupOf(def, index);
        if (!defGroup)
            return {};

        State& s = g_states[defGroup];
        // A def group made where a freed one was: the old one's holds given back under its own root and group.
        if (s.root && (s.root != root || s.index != index)) {
            DropAll(s);
            s = State{};
        }
        // Not drawn just before (out of the view): nothing of it on screen to fade from.
        const bool fresh = !s.root || s.unseen > config.snapUnseen;
        s.root = root, s.index = index, s.unseen = 0.0f;
        const bool viewer = *reinterpret_cast<CMapObjDef* const*>(off::CWorldScene::s_viewerMapObjDef) == def;
        const bool interior = index < static_cast<uint32_t>(root->m_groupInfoCount) && (root->m_groupInfo[index].m_flags & 0x2000);
        if (!s.maskKnown)
            s.mask = FileMask(*side, index), s.maskKnown = true;
        if (s.frame != g_stepFrame) {
            s.frame = g_stepFrame;
            StepLevel(s, defGroup, *side, viewer, interior, fresh);
        }

        const blend::Pair p = blend::PairOf(s.shown.level);
        const Side lo = SideAt(s, p.lo, interior);
        const Side hi = p.both ? SideAt(s, p.hi, interior) : lo;
        const bool both = p.both && (lo.empty != hi.empty || lo.file != hi.file);
        const uint32_t nearer = both && p.mix >= 0.5f ? p.hi : p.lo;
        const Side& one = both && p.mix >= 0.5f ? hi : lo;
        if (lo.empty && hi.empty) {
            ++g_draws.skipped;
            if (g_dropping.insert(root).second)
                ++g_draws.rootsDropping;
            return {Pick::kSkip, nullptr, nearer};
        }
        if (!both) {
            if (!one.file)
                return Base();
            ++g_draws.levels[one.file < 8 ? one.file : 7];
            return {Pick::kLevel, one.group, one.file};
        }
        // Both levels, the coarser coming in by the mix (the finer keeping the other pixels: the same pixels each way, the
        // pattern fixed on the screen, so a level shown going back and forth never flickers).
        Pick pick;
        if (nearer == p.hi ? hi.file : lo.file)
            ++g_draws.levels[std::min<uint32_t>(nearer == p.hi ? hi.file : lo.file, 7)];
        else
            ++g_draws.base;
        pick.kind = hi.empty || !hi.file ? Pick::kBase : Pick::kLevel;
        pick.group = hi.empty ? nullptr : hi.group;
        pick.level = hi.file;
        pick.enterEmpty = hi.empty;
        pick.leaving = lo.empty ? nullptr : lo.group;
        pick.leavingLevel = lo.file;
        pick.leaveEmpty = lo.empty;
        pick.fading = true, pick.mix = p.mix, pick.mirrored = false;
        ++g_draws.fades;
        g_draws.resting += !s.moved;
        return pick;
    }
    }

    Slot::Slot(CMapObj* root, uint32_t index, CMapObjGroup* group)
    {
        if (!root || !group || index >= 512)
            return;
        m_root = root, m_index = index;
        m_saved = root->m_mapObjGroupArray[index];
        root->m_mapObjGroupArray[index] = group;
    }

    Slot::~Slot()
    {
        if (m_root)
            m_root->m_mapObjGroupArray[m_index] = m_saved;
    }

    void TickStates(float seconds)
    {
        if (g_timed)
            g_ticks += g_frameTicks, ++g_timedFrames, g_timedCalls += g_frameCalls;
        g_frameTicks = 0, g_frameCalls = 0;
        g_timed = (++g_frameNo & 7) == 0;
        const Timer timer;
        // The next frame's levels: its time, the camera's distance from the player held, whether the camera alone moved.
        ++g_stepFrame, ++g_draws.frames;
        g_seconds = seconds;
        const C3Vector player = Player(), camera = Camera();
        g_orbit = blend::HoldOrbit(g_orbit, Between(camera, Pivot()), seconds, Current().orbitFall, Current().orbitRise);
        constexpr float kStill = 0.01f;   // yards: a position that moved less stood still
        g_cameraOnly = Between(player, g_lastPlayer) < kStill && Between(camera, g_lastCamera) >= kStill;
        g_lastPlayer = player, g_lastCamera = camera;
        for (auto it = g_states.begin(); it != g_states.end();) {
            State& s = it->second;
            s.unseen += seconds;
            s.retry -= seconds;
            if (s.unseen > kForgetSeconds) {
                DropAll(s);
                it = g_states.erase(it);
                continue;
            }
            ++it;
        }
    }

    void ForgetDefGroup(const CMapObjDefGroup* group)
    {
        const auto it = g_states.find(group);
        if (it == g_states.end())
            return;
        DropAll(it->second);
        g_states.erase(it);
    }

    void ForgetRoot(const CMapObj* root)
    {
        for (auto it = g_states.begin(); it != g_states.end();)
            it = it->second.root == root ? g_states.erase(it) : std::next(it);
        g_dropping.erase(root);
    }

    void ForgetStates()
    {
        g_states.clear();
        g_dropping.clear();
    }

    const DrawCounters& Draws() { return g_draws; }

    void ResetDraws()
    {
        g_draws = {};
        g_dropping.clear();
        g_ticks = g_timedFrames = g_timedCalls = 0;
        g_missing.clear();
    }

    const std::vector<std::pair<std::string, std::string>>& MissingTextures() { return g_missing; }

    LevelPathTime PathTime()
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        LevelPathTime t;
        t.timedFrames = g_timedFrames;
        if (g_timedFrames && frequency.QuadPart) {
            t.microsecondsPerFrame = static_cast<double>(g_ticks) * 1e6 / static_cast<double>(frequency.QuadPart) / static_cast<double>(g_timedFrames);
            t.groupsPerFrame = static_cast<double>(g_timedCalls) / static_cast<double>(g_timedFrames);
        }
        return t;
    }
}
