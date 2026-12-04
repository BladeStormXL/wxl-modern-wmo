// SPDX-License-Identifier: GPL-3.0-or-later
// What the native test's walk of the placements reads beside its other parts: the client's lists, world and barrier.

#pragma once

#include "bind/DoodadLight.hpp"
#include "lod/Bases.hpp"
#include "lod/Doodads.hpp"
#include "lod/Horizon.hpp"

#include "wxl/offsets/CBarrier.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMapDoodadDef.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldView.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/G.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>
