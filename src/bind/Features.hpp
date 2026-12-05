// SPDX-License-Identifier: GPL-3.0-or-later
// The parts of the native readers as installed: on, but what the installer could not hook. The tests turn some off to
// compare with the client's path. Set only by the installer (native/Install.cpp); the readers read them here.

#pragma once

namespace wxl_modern_wmo::bind
{
    struct Features
    {
        bool doodads = true;       ///< a root's doodads named by FileDataID placed (MODI, MDDI)
        bool widePolys = true;     ///< a group's MPY2 faces (4 bytes) read by every face reader, not left out
        bool largeLeaves = true;   ///< BSP queries test every face of a leaf past the client's 8,192
        bool groupFileIds = true;  ///< a newer root's groups opened by their GFID names (ReadGroup's open redirected)
    };

    inline Features g_features;
}
