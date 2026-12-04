// SPDX-License-Identifier: GPL-3.0-or-later
// Where the end of the view's fog starts, for the levels' fog rule (LodDistanceMode 1): the start the scene's fog state
// (wxl.scene.fog) publishes, else the far clip in use (World::s_farClip) times 0.7.

#pragma once

namespace wxl_modern_wmo::lod::viewfog
{
    /// The share of the far clip the end fog starts at when the scene's fog state gives none.
    inline constexpr float kFallbackShare = 0.7f;

    struct Reading
    {
        float farClip = 0.0f;   ///< the distance the world is drawn to, yards; 0 when nothing sensible is held
        float start = 0.0f;     ///< where the end fog starts, yards; 0 without a far clip
        bool fromScene = false; ///< `start` is the scene's fog state's (else farClip x kFallbackShare)
    };

    /// Main thread, in a world frame: the fog state read at each call (a copy). The scene's start is taken when its view
    /// distance is above 0 and its fog start is a number above 0 and at most that distance; otherwise, and when the
    /// service is absent, the far clip x kFallbackShare.
    Reading Read();
}
