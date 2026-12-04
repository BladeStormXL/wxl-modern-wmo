// SPDX-License-Identifier: GPL-3.0-or-later
// The parts of the native functions as installed: all on, but what the installer could not hook (and the remaining
// settings: debug, decals, the green guard, the draw statistics); the tests turn some off to compare with the client's path.

#pragma once

#include "bind/Batches.hpp"

struct ModernWmoSettings;

namespace wxl_modern_wmo::native
{
    struct Switches
    {
        bool wideMaterials = true; ///< a batch's material by its wide id, its material's extra textures loaded
        bool doodads = true;       ///< a root's doodads named by FileDataID placed (MODI, MDDI)
        bool skybox = true;        ///< a root's skybox named by FileDataID (MOSI)
        bool ambient = true;       ///< a root's ambient colour from its global ambient volume (MAVG)
        bool widePolys = true;     ///< a group's MPY2 faces (4 bytes) read by every face reader, not left out
        bool largeLeaves = true;   ///< BSP queries test every face of a leaf past the client's 8,192
        bool liquids = true;       ///< a newer group's liquid (MOGP's type, MLIQ) kept for the client to draw and query
        float decalBias = 0.0f;    ///< constant depth bias of the batches lying on another's surface (draw/Decals.hpp); 0: none
        float decalSlope = 0.0f;   ///< and its slope-scaled part
        bool debug = false;        ///< the diagnostics that cost per batch (the level groups' draws told once each)
        bool greenGuard = true;    ///< the client's green placeholder emptied from a newer material's draw (draw/GreenWatch.hpp)
        bool drawStats = true;     ///< the colour pass's draws counted and timed one frame in eight (draw/DrawStats.hpp)
    };

    inline Switches g_switches;
    /// The settings as /wxl set changes them (those followed at once read here); null before InstallNative.
    inline const ::ModernWmoSettings* g_live = nullptr;

    /// The material a batch draws with: its wide id where a newer file keeps it (one its root lacks reads the
    /// first), else the client's byte.
    inline uint32_t BatchMaterial(const gen::SMOBatch& batch, const gen::CMapObj* root)
    {
        if (!g_switches.wideMaterials || !(batch.m_flags & wxl::formats::wmo::kBatchFlagWideMaterial))
            return batch.m_texture;
        const uint32_t material = bind::MaterialOf(batch);
        return material < static_cast<uint32_t>(root->m_materialsCount) ? material : 0;
    }
}
