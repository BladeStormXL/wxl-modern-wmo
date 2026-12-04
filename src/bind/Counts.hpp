// SPDX-License-Identifier: GPL-3.0-or-later
// What the native map object load left out or changed in the client's fields, counted for the log and the tests.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    struct Counts
    {
        uint32_t roots = 0;          ///< roots of newer clients read
        uint32_t groups = 0;         ///< their groups made
        uint32_t widePolys = 0;      ///< groups left out: MPY2 polys (no MOPY; setting WidePolys off)
        uint32_t widePolyGroups = 0; ///< groups made with MPY2 faces, read at their size
        uint32_t wideIndices = 0;    ///< groups left out: MOVX indices
        uint32_t noBsp = 0;          ///< groups left out: no BSP tree for the client's collision
        uint32_t cutGroups = 0;      ///< groups left out: no MOGP, or a sub-chunk past its end
        uint32_t absentGroups = 0;   ///< group files not in the archives
        uint32_t flagsCleared = 0;   ///< group flags whose chunk the file lacks, cleared in the client's field
        uint32_t wideBatches = 0;    ///< batches reading their material by the wide id
        uint32_t batchesPastMaterials = 0; ///< batches naming a material their root lacks (they read the first)
        uint32_t liquidsLeftOut = 0; ///< group liquids whose type the client's tables lack
        uint32_t liquidsNoMaterial = 0; ///< group liquids naming a material past their root's (the client stops on them)
        uint32_t liquidsKept = 0;    ///< newer group liquids kept (MLIQ read in place)
        uint32_t doodadsLeftOut = 0; ///< groups whose doodads are named by FileDataID (setting Doodads off)
        uint32_t doodadsPlaced = 0;  ///< doodads of newer roots placed (their model name given to the client)
        uint32_t doodadsUnnamed = 0; ///< doodads whose MODI id is zero or past the list
        uint32_t doodadsAbsent = 0;  ///< doodads whose model file is not in the archives
        uint32_t doodadsNoReader = 0; ///< doodads of a model format the client has no reader for (.m3)
        uint32_t shadersMapped = 0;  ///< materials of a newer shader given their stock family (the fallback)
        uint32_t lodRoots = 0;       ///< newer roots with LOD levels (MOHD 0x10, numLod > 1, GFID's level entries)
        uint32_t lodFiles = 0;       ///< GFID level entries naming a file (levels 1 on)
        uint32_t lodNoFile = 0;      ///< GFID level entries of zero (no file at that level)
        uint32_t lodShortGfid = 0;   ///< roots whose GFID holds fewer levels than numLod (the levels it holds kept)
        uint32_t lodGroupInfo2 = 0;  ///< roots with MGI2 (read, not applied)
        uint32_t unnamed = 0;        ///< FileDataIDs nothing names
        uint32_t absentTextures = 0; ///< texture files not in the archives
        uint32_t programBatches = 0;     ///< batches drawn by our programs
        uint32_t programFallbacks = 0;   ///< batches of a newer shader our programs could not draw (their stock family drew)
        uint32_t programSlotsStoodIn = 0; ///< texture slots a named but absent file left to the first colour texture
        uint32_t programSlotsUnused = 0;  ///< texture slots a material leaves at FileDataID 0 (the first colour texture bound)
        uint32_t fadeEnter = 0, fadeLeave = 0;   ///< batches drawn in a level cross-fade, by the level's role
        uint32_t fadeDithered[24] = {};  ///< of those, drawn dithered by our programs, by shader id
        uint32_t fadeExcluded[24] = {};  ///< and not dithered, by shader id
        uint32_t fadeSkipped = 0;        ///< not dithered and left to the level holding most of the pixels
    };

    Counts& GetCounts();

    /// True the first `limit` times for a kind of message (then the count goes on, silently).
    bool LogFew(uint32_t& told, uint32_t limit = 16);
}
