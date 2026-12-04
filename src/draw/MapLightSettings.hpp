// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the map lights of a map object group (wxl.maplight): how the lights asked for a group are kept.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoMapLightSettings
{
    /// A group's map lights (from wxl.maplight) are kept from one frame to the next while its placed box, its transform and the
    /// service's Generation and ColourStamp stay: the service is asked again only when one of them changes. The colour stamp
    /// changes at every frame while a light flickers, so a map with animated lights asks at every group draw. Off: asked at
    /// each group draw. Followed at once; the line "map object lights" counts both.
    WXL_SETTING() bool MapLightGroupCache = true;
    /// The lights kept for a group (MapLightGroupCache) are kept in the group's own space too, as the vertex programs read
    /// them: a placement that keeps its box keeps its transform, so the rows placed once (when the lights are asked) are sent
    /// as they are at each draw. Off: each draw moves the kept rows by the camera and undoes the group's world transform on
    /// them again (the same rows within the rounding of a float, 1/5000 of a yard). Followed at once; the line "map object
    /// lights" counts both. Needs MapLightGroupCache.
    WXL_SETTING() bool MapLightModelRows = true;
};
