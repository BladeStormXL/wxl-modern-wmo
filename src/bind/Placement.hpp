// SPDX-License-Identifier: GPL-3.0-or-later
// What does not follow a placement's matrix by itself once the matrix carries a uniform scale: the bounding radii the
// client prepares from the root, each doodad's own size, and the normals where the client draws without programs.

#pragma once

#include "client/Types.hpp"

namespace wxl_modern_wmo::bind
{
    /// The uniform scale a matrix carries in its rotation rows (row a's length).
    float MatrixScale(const client::C44Matrix& m);

    /// A scale that is not the same on the three axes (the rows' lengths apart by more than a thousandth).
    bool UnevenScale(const client::C44Matrix& m);

    /// A placement whose normals the device renormalises where the client draws without programs (its scale off 1
    /// by more than 0.001, as the client's rule for models).
    bool NeedsNormalize(const client::C44Matrix& m);

    /// After the client prepared the def from its root: the sphere's radius, and each def group's, times the scale
    /// the matrix carries (the client transforms the centres and boxes by the matrix but keeps the root's radii).
    void ScaleBounds(client::CMapObjDef* def);

    /// A doodad made under a parent matrix that carries a scale: its own scale times the parent's, once (the
    /// client sizes its bounding sphere by it; the doodad's matrix already has both from the parent's).
    void ScaleDoodad(client::CMapDoodadDef* doodad, float ownScale, const client::C44Matrix& parent);
}
