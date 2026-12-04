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
        uint32_t unreachableUndrawn = 0; ///< groups flagged unreachable (0x80) whose batches are not drawn
        uint32_t wideIndices = 0;    ///< groups left out: MOVX indices
        uint32_t noBsp = 0;          ///< groups left out: no BSP tree for the client's collision
        uint32_t cutGroups = 0;      ///< groups left out: no MOGP, or a sub-chunk past its end
        uint32_t absentGroups = 0;   ///< group files not in the archives
        uint32_t flagsCleared = 0;   ///< group flags whose chunk the file lacks, cleared in the client's field
        uint32_t wideBatches = 0;    ///< batches reading their material by the wide id
        uint32_t batchesPastMaterials = 0; ///< batches naming a material their root lacks (they read the first)
        uint32_t liquidsLeftOut = 0; ///< group liquids whose type the client's tables lack
        uint32_t liquidsNoMaterial = 0; ///< group liquids naming a material past their root's (the client stops on them)
        uint32_t liquidsOff = 0;     ///< newer group liquids left out (setting Liquids off)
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
        uint32_t blendedLast = 0;    ///< blended batches of a newer root drawn after their group's others, depth not written
        uint32_t unnamed = 0;        ///< FileDataIDs nothing names
        uint32_t absentTextures = 0; ///< texture files not in the archives
    };

    Counts& GetCounts();

    /// True the first `limit` times for a kind of message (then the count goes on, silently).
    bool LogFew(uint32_t& told, uint32_t limit = 16);
}
