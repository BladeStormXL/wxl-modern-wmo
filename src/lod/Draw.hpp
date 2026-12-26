// SPDX-License-Identifier: GPL-3.0-or-later
// A placement's group drawn at its level: chosen at CMapObj::RenderGroup from the def group's distance and size, the
// level group put in the root's slot for that one call and the base put back (the client's own draw, unchanged).

#pragma once

#include "client/Types.hpp"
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
        client::CMapObjGroup* group = nullptr;   ///< the level group (kLevel)
        uint32_t level = 0;                   ///< the level drawn
        // A cross-fade in progress: this pick is the level coming in, `leaving` the one going out (a base: null group).
        bool fading = false;
        client::CMapObjGroup* leaving = nullptr;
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
    Pick Choose(client::CMapObj* root, uint32_t index, const client::C44Matrix* invMat);

    /// A pick made before the pass that draws it, for one who has to know what the pass draws: Choose gives it back to the draw
    /// of the same group, so that the level is chosen once and nothing is counted twice. The passes draw in the order they were
    /// made in. DropPicks once the pass is over.
    Pick PickAhead(client::CMapObj* root, uint32_t index, const client::C44Matrix* invMat);
    void DropPicks();

    /// The level of the group being drawn by DrawPicked (0: the base), for the logs.
    inline uint32_t g_drawLevel = 0;

    /// The root's slot of a group holding `group` for the guard's life, the base back on every path (null: untouched).
    class Slot
    {
    public:
        Slot(client::CMapObj* root, uint32_t index, client::CMapObjGroup* group);
        ~Slot();
        Slot(const Slot&) = delete;
        Slot& operator=(const Slot&) = delete;

    private:
        client::CMapObj* m_root = nullptr;
        uint32_t m_index = 0;
        client::CMapObjGroup* m_saved = nullptr;
    };

    /// Whether the root draws on the client's unified path (its header's flag), the one our programs are bound on.
    bool Unified(const client::CMapObj* root);

    /// The client's draw of a group (`draw`) under its pick: not made for a group skipped (an interior group its level
    /// file leaves out), else made with the level group in the slot and the base back after, whatever way the draw
    /// returns. A cross-fade draws both levels
    /// where our pixel programs are ready (each keeps its share of the pixels), else the level holding most of them.
    template <class Draw>
    void DrawPicked(client::CMapObj* root, uint32_t index, const client::C44Matrix* invMat, Draw&& draw)
    {
        const Pick pick = Choose(root, index, invMat);
        if (pick.kind == Pick::kSkip && !pick.fading)
            return;
        if (!pick.fading) {
            const Slot slot(root, index, pick.group);
            g_drawLevel = pick.kind == Pick::kLevel && pick.group ? pick.level : 0;
            draw();
            g_drawLevel = 0;
            return;
        }
        // A root drawn on the unified path with our pixel programs ready: both levels drawn, each keeping its share of the
        // pixels (the entering one those whose screen-door threshold is below the mix, the leaving one the others), so
        // every pixel is drawn once and none twice. A draw that cannot keep any pixel is not made.
        if (fade::ProgramsReady() && Unified(root)) {
            const auto level = [&](fade::Role role, bool empty, client::CMapObjGroup* group, uint32_t file) {
                if (empty || !fade::Draws(role, pick.mix))
                    return;
                const fade::Scope scope(role, pick.mix, pick.mirrored, true);
                const Slot slot(root, index, group);
                g_drawLevel = group ? file : 0;
                draw();
                g_drawLevel = 0;
            };
            level(fade::Role::kEnter, pick.enterEmpty, pick.group, pick.level);
            level(fade::Role::kLeave, pick.leaveEmpty, pick.leaving, pick.leavingLevel);
            return;
        }
        // Without them the client's programs keep no share of a draw's pixels: a cross-fade draws whole the one level
        // holding most of them (the entering one from half the fade on). Both drawn whole would fight for the same depth.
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
    void ForgetDefGroup(const client::CMapObjDefGroup* group);
    /// The root goes: its def groups' states forgotten (its level groups are freed by the store).
    void ForgetRoot(const client::CMapObj* root);
    void ForgetStates();

    /// The picks counted: by level (the base is 0, levels 1 to 7), the interior groups not drawn at their level, the roots
    /// with such a group, and the level groups held back for a texture not loaded.
    struct DrawCounters
    {
        uint64_t base = 0, levels[8] = {}, skipped = 0;
        uint64_t missingTexture = 0;   ///< level group draws held back (the base, or the level before, drawn) for a texture not loaded
        uint32_t rootsDropping = 0;    ///< roots with an interior group not drawn at its level
    };
    const DrawCounters& Draws();
    /// The first missing texture file named for each root (up to a few dozen roots).
    const std::vector<std::pair<std::string, std::string>>& MissingTextures();
    /// The counters and the missing textures cleared.
    void ResetDraws();
}
