// SPDX-License-Identifier: GPL-3.0-or-later
// A LOD level's group made by the client's Create in its render-only mode: while `active`, Create keeps the group out
// of the root's lists, leaves BSP, liquid, doodads and occluders out, and says why a level cannot be drawn.

#pragma once

namespace wxl_modern_wmo::bind
{
    struct LevelBuild
    {
        bool active = false;
        const char* refusal = nullptr;   ///< set by Create: why the level is not drawable (base kept)
    };
    inline LevelBuild g_levelBuild;

    /// One Create in the render-only mode.
    class LevelScope
    {
    public:
        LevelScope() { g_levelBuild = {true, nullptr}; }
        ~LevelScope() { g_levelBuild.active = false; }
        const char* Refusal() const { return g_levelBuild.refusal; }
    };
}
