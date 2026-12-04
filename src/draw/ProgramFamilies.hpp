// SPDX-License-Identifier: GPL-3.0-or-later
// Our map object program families: one vertex family for each coordinate kind and one pixel family for each material
// form (and its cross-fade variant), each in the client's permutations. Device-free: the table, the macros of a
// permutation and the shader ids each family covers.

#pragma once

#include "limits/Shaders.hpp"

#include <cstdint>
#include <string>

namespace wxl_modern_wmo::draw::programs
{
    /// The client's permutations: vertex lit + 2 (lights + 5 bones + 15 shadow), pixel shadow value + 4 PCF + 8 alpha test.
    inline constexpr uint32_t kVertexPermutations = 90, kPixelPermutations = 16;

    struct Family
    {
        const char* name;    ///< the name the device knows the family by
        bool vertex;         ///< a vertex family (vs_3_0), else a pixel one (ps_3_0)
        limits::Kind kind;   ///< what the vertex program passes (a pixel family reads the same coordinates)
        uint32_t form;       ///< pixel: the material's shader id (the client's own 0, 3, 4, 5, 6 only in the fade variants)
        bool fade;           ///< pixel: the variant that tests the level cross-fade's row
    };

    uint32_t FamilyCount();
    const Family& FamilyAt(uint32_t index);

    /// The family of a vertex kind, or of a pixel form (`fade`: its cross-fade variant); FamilyCount() when there is none.
    uint32_t VertexFamily(limits::Kind kind);
    uint32_t PixelFamily(uint32_t form, bool fade);

    inline uint32_t Permutations(const Family& family) { return family.vertex ? kVertexPermutations : kPixelPermutations; }
    inline const char* Profile(const Family& family) { return family.vertex ? "vs_3_0" : "ps_3_0"; }
    inline const char* Entry() { return "main"; }

    /// The macro lines ("#define NAME value") a permutation is compiled with, permutations with the same program giving
    /// the same text.
    std::string Macros(const Family& family, uint32_t permutation);

    /// The shader ids a family covers: a pixel family its form, a vertex family the forms whose pixel families pass its
    /// kind (the log and the tests).
    std::string Covers(const Family& family);
}
