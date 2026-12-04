// SPDX-License-Identifier: GPL-3.0-or-later
// The LOD level groups: objects of the client's group heap, read through its async file path by GFID's level entry,
// made by its Create in the render-only mode; asked and released by the def groups drawing them, freed 10 s after the
// last release and with their root, their vertex buffers freed after 5 s unseen (the client's pass walks only the
// root's own groups).

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod
{
    enum class LevelState : uint8_t
    {
        kLoading,
        kReady,
        kNotDrawable,   ///< its base draws (the reason logged once)
    };

    struct Level
    {
        gen::CMapObjGroup* group = nullptr;
        LevelState state = LevelState::kLoading;
        uint32_t refs = 0;
        float idle = 0.0f;       ///< seconds since the last release
        uint32_t bytes = 0;      ///< its file, while resident
        const char* why = nullptr;
        gen::CImVector* colors = nullptr;   ///< the neutral vertex colours given a group whose file has no MOCV (ours: freed with it)
        bool textured = false;   ///< every texture of its batches loaded (checked until it is)
    };

    /// A def group's hold on a level: the group to draw (null while it loads), and whether a reference was taken (none
    /// when the level cannot be drawn or the memory cap refused it: the base draws).
    struct Hold
    {
        gen::CMapObjGroup* group = nullptr;
        bool held = false;
        bool busy = false;   ///< not held because this frame's level files are all opened (LodOpensPerFrame): asked again next frame
    };
    /// One more reference on (root, group index, level >= 1), its read started at first need. `now` reads it at once
    /// (the corpus, tests). `paced`: a level not read yet is opened only while the frame has opened fewer than
    /// LodOpensPerFrame files (the draw's own asking, which asks again each frame); else `busy`.
    Hold Acquire(gen::CMapObj* root, uint32_t index, uint32_t level, bool now = false, bool paced = false);
    /// A reference given back (one per Acquire that held).
    void Release(const gen::CMapObj* root, uint32_t index, uint32_t level);
    /// The level's entry, null when never asked.
    const Level* Find(const gen::CMapObj* root, uint32_t index, uint32_t level);
    /// The level's group once it is made and every texture its batches read has a device texture (the client skips a
    /// batch whose texture is still loading): null until then.
    /// Whether the two textures of every batch's material of a level group are loaded now (the client draws one that is
    /// not by its default texture, green); `missing` takes the file name of the first that is not.
    bool TexturesLoaded(const gen::CMapObj* root, const gen::CMapObjGroup* group, const char** missing = nullptr);
    gen::CMapObjGroup* Drawable(const gen::CMapObj* root, uint32_t index, uint32_t level);

    /// A frame passed: vertex buffers of level groups unseen 5 s freed, groups released 10 s ago freed.
    void Tick(float seconds);
    /// The root goes: every level group of it freed first.
    void ReleaseRoot(const gen::CMapObj* root);

    struct Counters
    {
        uint32_t asked = 0, made = 0, notDrawable = 0, budget = 0, freed = 0, live = 0, vertexBuffersFreed = 0;
        uint64_t residentBytes = 0, peakBytes = 0;
        uint32_t movx = 0, portals = 0, files = 0, other = 0;   ///< not drawable by reason
    };
    Counters Now();
    /// The map's summary line (made, not drawable by reason, resident and peak bytes), its counters started again.
    void Summary();
    /// Every level group freed and every counter cleared (the tests' alone: in game each root's levels go with the root,
    /// ReleaseRoot from CMap::FreeMapObj, and the device is never made again; GxDevDestroy 0x00682B80 runs only at the exit).
    void Forget();
}
