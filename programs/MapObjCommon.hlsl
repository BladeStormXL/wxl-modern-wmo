// SPDX-License-Identifier: GPL-3.0-or-later
// The map object programs (vs_3_0 / ps_3_0), their part shared by MapObjVertex.hlsl and MapObjPixel.hlsl: the
// client's unified-path lighting, fog and shadows around a material's form, for the shader ids it has no program for.
//
// Built once a permutation by the compile step, which defines:
//   VERTEX     1 for the vertex program, 0 for the pixel program
//   KIND       what the vertex program passes (its texture coordinates, below)
//   LIT, LIGHTS (0-4), SHADOW (0 none, 1 one map, 2 cascades): the vertex permutation, as the client's
//   FADE       1 for the pixel programs drawn while a level cross-fades (they test the fade row), else 0
//   FORM       the pixel program's material: a MOMT shader id (the client's own 0, 3, 4, 5, 6 for the tests)
//   MODE (0-3), PCF, ALPHATEST: the pixel permutation, as the client's (its shadow value, filtering, alpha test)
//
// Rows (the client's): vertex c2-c5 projection, c10 ambient, c11 sun colour, c12 sun direction, c17-c20 point light
// colours, c21-c24 their positions, c25-c27 their attenuation, c28 diffuse, c29 emissive, c30 fog, c31-c33 model to
// view, c224-c235 shadow matrices; pixel c2 fog colour and alpha reference, c3 the shadow's far plane, c4 its normal
// fade, c5-c12 the shadow taps' offsets. Samplers: s0-s3 and s8-s12 the material's textures, s4-s7 the shadow maps.

#define KIND_T1 0
#define KIND_T1_REFL 1
#define KIND_COMP 2
#define KIND_T1_ENV_T2 3
#define KIND_COMP_REFL 4
#define KIND_COMP_TERRAIN 5
#define KIND_COMP_ALPHA 6
#define KIND_FOUR 7
#define KIND_T1_LOD 8

// The level shader (form 21) matched to the base groups it replaces: a level group's colour texture is the building's
// albedo a little bright (0.875 of it gives the base's mean albedo over Undermine's roots) and its `_l` texture is the
// base groups' baked vertex colour (MOCV) divided by 1.38; the base adds that colour to the scene's light before
// multiplying the albedo, so a level does the same (tests/lod_light_check.py fits both over the exported roots).
// Form 23 (four layers): the colour the layers fade to by MOC2's alpha, a pixel constant (c15, set per group drawn).
// Retail: lerp(albedo, cb2[5].xyz, v9.w) (uber.bls, case 23); what cb2[5].xyz holds is not known: the material's diffuse
// colour (MOMT 0x1C, 0xFF959595 = 0.5843 in all 2014 exported shader 23 materials) is one guess, black (the layers
// darkened by the alpha) another.

#define LOD_ALBEDO 0.875
#define LOD_BAKE 1.38

// The material coordinates a kind passes, two sets a register past the client's own kinds, in TEXCOORD0 on: then the
// view position, the view normal and the shadow coordinates, as the client's programs (TEXCOORD6 at most, and FOG). The
// four layers' sphere map rides in the view position's and normal's w with shadows, else in TEXCOORD2.
#if KIND == KIND_T1 || KIND == KIND_T1_LOD
#define COORDS 1
#else
#define COORDS 2
#endif
#define ENV_REGISTER (KIND == KIND_FOUR && !SHADOWED)
// The second colour (MOCV2, or MOC2 for the four layers) passed beside the lit one.
#define HAS_COLOR1 (KIND != KIND_T1 && KIND != KIND_T1_REFL && KIND != KIND_T1_LOD)

#if VERTEX
#define SHADOWED (SHADOW != 0)
#else
#define SHADOWED (MODE != 0)
#endif
