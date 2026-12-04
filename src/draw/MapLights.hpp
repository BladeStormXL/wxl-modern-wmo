// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group's batches of our programs lit by every map light reaching the group (the wxl.maplight service, the
// wxl-modern-scene extension), not by the client's 4 nearest the group's sphere: our vertex programs
// (programs/MapObjVertex.hlsl) read the lights from c40 (x the count, y 1 when given) and from c41 on (four rows each),
// in the group's model space. The client's own batches (stock shader ids, their programs) keep the client's lights, and so
// do ours where the service is absent or no light reaches the group.
//
// The group's world transform (the device's GxXform_World when CMapObj::UnifiedRender draws it) and its box (model space)
// place the group in the world; the rows are asked, kept and moved by draw/MapLightRows.hpp.

#pragma once

#include "client/Types.hpp"

struct ModernWmoMapLightSettings;

namespace wxl_modern_wmo::draw::maplight
{
    /// The settings as /wxl set changes them: read at each use. Null until followed (the tests): the defaults.
    void Follow(const ModernWmoMapLightSettings* settings);

    /// The group's lights written to the device's vertex constants: c40 and, when a light reaches the group, c41 on. Called
    /// once a group, before its first batch of ours (draw/Retail.cpp): the register is then written for every group whose
    /// programs read it. Without the service, or with no light reaching the group, c40 is zero.
    void Upload(const client::CMapObjGroup* group);

    /// A group the client frees: the lights kept for its placements forgotten.
    void Forget(const client::CMapObjGroup* group);
}
