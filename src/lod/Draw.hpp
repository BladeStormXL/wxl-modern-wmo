// SPDX-License-Identifier: GPL-3.0-or-later
// A placement's group drawn at its level: chosen at CMapObj::RenderGroup from the def group's distance and size, the
// level group put in the root's slot for that one call and the base put back (the client's own draw, unchanged).

#pragma once

#include "gen/Types.gen.hpp"
#include "lod/Fade.hpp"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wxl_modern_wmo::lod
{
    /// What one def group's draw takes this frame.
    struct Pick
    {
        enum Kind : uint8_t { kBase, kLevel, kSkip } kind = kBase;
        gen::CMapObjGroup* group = nullptr;   ///< the level group (kLevel)
        uint32_t level = 0;                   ///< the level drawn
        // A cross-fade in progress: this pick is the level coming in, `leaving` the one going out (a base: null group).
        bool fading = false;
        gen::CMapObjGroup* leaving = nullptr;
        uint32_t leavingLevel = 0;            ///< the level going out (0: the base)
        float mix = 1.0f;                     ///< the share of the level coming in
        bool mirrored = false;                ///< the fade was turned round (lod/Fade.hpp)
        // A side of the fade that draws nothing (an interior group dropped at that level): its pixels
        // left empty, the group faded out or in across the level's band.
        bool enterEmpty = false, leaveEmpty = false;
    };

    /// The pick for (root, group index) drawn under `invMat` (the def's m_invMat, as RenderGroup is given it): the base in
    /// a debug render mode, for the placement the camera is in, for a root without levels or a def group not found; a
    /// level once its group is ready (the nearest ready lower one, else the base, while it loads); nothing for an
    /// interior group with no file at its level. The def group's level and holds follow.
    Pick Choose(gen::CMapObj* root, uint32_t index, const gen::C44Matrix* invMat);

    /// The level of the group being drawn by DrawPicked (0: the base), for the logs.
    inline uint32_t g_drawLevel = 0;

    /// The root's slot of a group holding `group` for the guard's life, the base back on every path (null: untouched).
    class Slot
    {
    public:
        Slot(gen::CMapObj* root, uint32_t index, gen::CMapObjGroup* group);
        ~Slot();
        Slot(const Slot&) = delete;
        Slot& operator=(const Slot&) = delete;

    private:
        gen::CMapObj* m_root = nullptr;
        uint32_t m_index = 0;
        gen::CMapObjGroup* m_saved = nullptr;
    };

    /// The client's draw of a group (`draw`) under its pick: not made for a group skipped, nor for one `hidden` says
    /// is hidden (it is asked with the pick: a group in a cross-fade is drawn as the fade wants), else made with the
    /// level group in the slot and the base back after, whatever way the draw returns.
    template <class Hidden, class Draw>
    void DrawPicked(gen::CMapObj* root, uint32_t index, const gen::C44Matrix* invMat, Hidden&& hidden, Draw&& draw)
    {
        const Pick pick = Choose(root, index, invMat);
        // A skipped group is shown to `hidden` too (it may note why it is not drawn); it is not drawn whatever it answers.
        if (hidden(pick) || (pick.kind == Pick::kSkip && !pick.fading))
            return;
        if (!pick.fading) {
            const Slot slot(root, index, pick.group);
            g_drawLevel = pick.kind == Pick::kLevel && pick.group ? pick.level : 0;
            draw();
            g_drawLevel = 0;
            return;
        }
        // The client's programs keep no share of a draw's pixels: a cross-fade draws whole the one level holding most of
        // them (the entering one from half the fade on). Both drawn whole would fight for the same depth.
        const bool entering = pick.mix >= 0.5f;
        if (entering ? pick.enterEmpty : pick.leaveEmpty)
            return;
        const fade::Scope scope(entering ? fade::Role::kEnter : fade::Role::kLeave, pick.mix, pick.mirrored);
        const Slot slot(root, index, entering ? pick.group : pick.leaving);
        g_drawLevel = entering ? (pick.group ? pick.level : 0) : (pick.leaving ? pick.leavingLevel : 0);
        draw();
        g_drawLevel = 0;
    }

    /// A frame passed: the def groups not drawn for a second give their holds back and are forgotten.
    void TickStates(float seconds);
    /// The def group is freed: its holds given back, its state forgotten.
    void ForgetDefGroup(const gen::CMapObjDefGroup* group);
    /// The root goes: its def groups' states forgotten (its level groups are freed by the store).
    void ForgetRoot(const gen::CMapObj* root);
    void ForgetStates();

    struct DrawCounters
    {
        uint64_t base = 0, levels[8] = {}, loading = 0, skipped = 0, fades = 0;
        uint64_t missingTexture = 0;   ///< level group draws held back (the base, or the level before, drawn) for a texture not loaded
        // Cross-fades: started, run to their end, turned round, replaced by another level change, cut (the level going out
        // not drawable), and level changes made at once because the client draws without shaders; picks drawn at both levels.
        uint64_t fadesStarted = 0, fadesEnded = 0, fadesReversed = 0, fadesReplaced = 0, fadesCut = 0, fadesRefusedNoShaders = 0;
        // The steps of the levels shown (wxl/lod/Blend.hpp): taken at once on coming into view, held back by the fade's pace or
        // by a level not ready; groups whose level moved, those of them with the player still and the camera alone moving;
        // groups drawn at two levels with their level at rest (in a band, standing); frames.
        uint64_t snapped = 0, timed = 0, held = 0, moved = 0, movedCameraOnly = 0, resting = 0, frames = 0;
        // Levels that came ready while the level shown waited for them, and the levels it then had to catch up.
        uint64_t late = 0;
        double lateGap = 0.0;
        uint32_t rootsDropping = 0;   ///< roots with an interior group not drawn at its level
    };
    const DrawCounters& Draws();
    /// The first missing texture file named for each root (up to a few dozen roots), for the log.
    const std::vector<std::pair<std::string, std::string>>& MissingTextures();
    /// The level path's CPU time (the choice of each group's level and the frame's timers), measured on one frame in eight.
    struct LevelPathTime
    {
        uint64_t timedFrames = 0;
        double microsecondsPerFrame = 0.0, groupsPerFrame = 0.0;
    };
    LevelPathTime PathTime();
    void ResetDraws();
}
