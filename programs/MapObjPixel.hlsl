// SPDX-License-Identifier: GPL-3.0-or-later
// The map object pixel programs (ps_3_0), after MapObjCommon.hlsl: the client's shadows, alpha test and fog, and each
// material's form.

float4 FogColor : register(c2);
float4 FarPlane : register(c3);
float4 NormalFade : register(c4);
float4 Tap[8] : register(c5);
#if FORM == 23
float4 LayerTint : register(c15);   // xyz: what the four layers fade to by MOC2's alpha, set per group drawn
#endif
#if FADE
// The cross-fade between a group's levels (src/lod/Fade.hpp), in the programs of the fade variant only (FADE 1, drawn
// while a level cross-fades; the others carry none of it): a pixel is kept when x * threshold + y >= 0, the row's
// slope and offset made on the CPU for the draw's role (lod::fade::RowOf). Not a row the client writes.
float4 Fade : register(c14);
#endif

sampler2D Slot0 : register(s0);
sampler2D Slot1 : register(s1);
sampler2D Slot2 : register(s2);
sampler2D Slot3 : register(s3);
sampler2D Slot4 : register(s8);
sampler2D Slot5 : register(s9);
sampler2D Slot6 : register(s10);
sampler2D Slot7 : register(s11);
sampler2D Slot8 : register(s12);
#if MODE
sampler2D Shadow0 : register(s4);
#endif
#if MODE >= 2
sampler2D Shadow1 : register(s5);
sampler2D Shadow2 : register(s6);
sampler2D Shadow3 : register(s7);
#endif

struct Input
{
    float4 diffuse : COLOR0;
#if HAS_COLOR1
    float4 color1 : COLOR1;
#endif
    float4 t0 : TEXCOORD0;
#if COORDS >= 2
    float4 t1 : TEXCOORD1;
#endif
#if ENV_REGISTER
    float4 t2 : TEXCOORD2;
#endif
#if MODE
#if COORDS == 1
    float4 view : TEXCOORD1;
    float4 normal : TEXCOORD2;
    float4 shadow0 : TEXCOORD3;
#if MODE >= 2
    float4 shadow1 : TEXCOORD4;
    float4 shadow2 : TEXCOORD5;
#endif
#else
    float4 view : TEXCOORD2;
    float4 normal : TEXCOORD3;
    float4 shadow0 : TEXCOORD4;
#if MODE >= 2
    float4 shadow1 : TEXCOORD5;
    float4 shadow2 : TEXCOORD6;
#endif
#endif
#endif
    float fog : FOG;
};

// --- shadows: the client's taps, cascades and fades, as its map object programs read them ---

#if MODE
/// One tap: lit (1) or not (0) against depth z; with PCF the hardware compares (the compile step makes this
/// projected read the client's explicit level-0 read of (u, v, z, 0)).
float ShadowTap(sampler2D s, float2 uv, float z)
{
#if PCF
    return tex2Dproj(s, float4(uv, z, 0)).x;
#else
    return tex2Dlod(s, float4(uv, 0, 0)).x - z >= 0 ? 1.0 : 0.0;
#endif
}

float Taps5(sampler2D s, float2 at, float z)
{
    float2 uv = at * 0.5 + 0.5;
    return ShadowTap(s, uv, z) + ShadowTap(s, uv + Tap[0].xy, z) + ShadowTap(s, uv + Tap[2].xy, z) +
           ShadowTap(s, uv + Tap[4].xy, z) + ShadowTap(s, uv + Tap[6].xy, z);
}

float Taps9(sampler2D s, float2 at, float z)
{
    float2 uv = at * 0.5 + 0.5;
    return ShadowTap(s, uv, z) + ShadowTap(s, uv + Tap[0].xy, z) + ShadowTap(s, uv + Tap[1].xy, z) +
           ShadowTap(s, uv + Tap[2].xy, z) + ShadowTap(s, uv + Tap[3].xy, z) + ShadowTap(s, uv + Tap[4].xy, z) +
           ShadowTap(s, uv + Tap[5].xy, z) + ShadowTap(s, uv + Tap[6].xy, z) + ShadowTap(s, uv + Tap[7].xy, z);
}

/// The near map: faded out at its edge, fewer taps far from the eye (the third mode: five taps, no fade).
float Near(Input i)
{
    float fade = saturate(max(abs(i.shadow0.x), abs(i.shadow0.y)) * -3.44827580e+00 + 3.41379309e+00);
#if MODE == 3
    if (fade > 0.0)
        return Taps5(Shadow0, i.shadow0.xy, i.shadow0.z) * 0.2;
    return 1.0;
#else
    if (fade > 0.01) {
        if (10.0 < i.view.z)
            return min(fade * (Taps5(Shadow0, i.shadow0.xy, i.shadow0.z) * 0.2 - 1.0) + 1.0, 1.0);
        return min(fade * (Taps9(Shadow0, i.shadow0.xy, i.shadow0.z) * 1.11111112e-01 - 1.0) + 1.0, 1.0);
    }
    return 1.0;
#endif
}

#if MODE >= 2
/// The farther cascades: the first whose map holds the point, the last faded out at its edge.
float Far(Input i)
{
    if (max(abs(i.shadow1.x), abs(i.shadow1.y)) < 1.0)
        return Taps5(Shadow1, i.shadow1.xy, i.shadow1.z) * 0.2;
    if (max(abs(i.shadow2.x), abs(i.shadow2.y)) < 1.0)
        return Taps5(Shadow2, i.shadow2.xy, i.shadow2.z) * 0.2;
    float2 at = float2(i.shadow0.w, i.shadow1.w);
    float fade = saturate(max(abs(at.x), abs(at.y)) * -1.11111107e+01 + 1.10000000e+01);
    return fade * (Taps5(Shadow3, at, i.shadow2.w) * 0.2 - 1.0) + 1.0;
}
#endif

/// The light the shadow leaves (0.7 in full shadow, 1 lit), faded out far away and on faces along the light.
float ShadowLight(Input i)
{
    float s = lerp(Near(i), 1.0, saturate(dot(i.view.xyz, FarPlane.xyz) + FarPlane.w));
#if MODE >= 2
    s = min(Far(i), s);
#endif
    float edge = 1.2 - abs(dot(NormalFade.xyz, i.normal.xyz));
    edge = saturate(edge * edge * (edge * edge));
    return lerp(s, 1.0, edge) * 0.3 + 0.7;
}
#endif

// --- the materials: their diffuse (lit, doubled), emissive (added) and opacity ---

#define UV0 i.t0.xy
#if KIND == KIND_FOUR
#define UV1 i.t0.zw
#define UV2 i.t1.xy
#define UV3 i.t1.zw
#if ENV_REGISTER
#define ENV i.t2.xy
#else
#define ENV float2(i.view.w, i.normal.w)
#endif
#elif KIND == KIND_T1_REFL || KIND == KIND_COMP || KIND == KIND_COMP_TERRAIN
#define C1 i.t1.xy
#elif KIND == KIND_T1_ENV_T2
#define C1 i.t1.xy
#define C2 i.t0.zw
#elif KIND == KIND_COMP_REFL || KIND == KIND_COMP_ALPHA
#define C1 i.t0.zw
#define C2 i.t1.xy
#endif

#if FADE
/// The 4x4 Bayer threshold of a pixel, in (0, 1): lod::fade::Bayer's table from the low two bits of each coordinate
/// (the same for the window's integer positions and for their centres, + 0.5, whichever the device gives).
float BayerThreshold(float2 pixel)
{
    float2 b0 = step(0.5, frac(pixel * 0.5));
    float2 b1 = step(0.5, frac(pixel * 0.25));
    float rank = abs(b0.x - b0.y) * 8.0 + b0.y * 4.0 + abs(b1.x - b1.y) * 2.0 + b1.y;
    return (rank + 0.5) / 16.0;
}
#endif

float4 main(Input i
#if FADE
            , float2 vpos : VPOS
#endif
            ) : COLOR0
{
#if FADE
    // Screen-door cross-fade: the entering level keeps the pixels whose threshold is below the mix, the leaving level
    // the rest (lod::fade::Keep), as one test.
    clip(Fade.x * BayerThreshold(vpos) + Fade.y);
#endif
    float3 diffuse = 0, emissive = 0, bake = 0;
    float opacity = 1.0;
#if HAS_COLOR1
    float4 second = i.color1;
#endif

#if FORM == 0 || FORM == 4 || FORM == 3 || FORM == 5
    // The client's own: Diffuse, Opaque, Env, EnvMetal.
    float4 t1 = tex2D(Slot0, UV0);
    diffuse = t1.rgb;
#if FORM == 0
    opacity = t1.a;
#elif FORM == 3
    emissive = t1.a * tex2D(Slot1, C1).rgb;
#elif FORM == 5
    emissive = t1.rgb * t1.a * tex2D(Slot1, C1).rgb;
#endif
#elif FORM == 21
    // Lod: the level's colour texture (the building's albedo, a little bright) times the scene's light and the baked
    // vertex colour the base groups add to it (the second texture, `_l`), doubled as every material, under the colour
    // texture's alpha. See LOD_ALBEDO and LOD_BAKE in MapObjCommon.hlsl.
    float4 t1 = tex2D(Slot0, UV0);
    diffuse = t1.rgb * LOD_ALBEDO;
    bake = tex2D(Slot1, UV0).rgb * LOD_BAKE;
    opacity = t1.a;
#elif FORM == 6
    // The client's composite: the first layer over the second by the second colour's alpha.
    float4 m = lerp(tex2D(Slot1, C1), tex2D(Slot0, UV0), second.a);
    diffuse = m.rgb;
    opacity = m.a;
#elif FORM == 7
    // TwoLayerEnvMetal: the layers mixed by the second colour's alpha, the mix's metal lighting the environment.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1);
    float4 m = lerp(t1, t2, 1.0 - second.a);
    diffuse = m.rgb;
    emissive = m.rgb * m.a * tex2D(Slot2, C2).rgb;
    // The layers' alpha is their metal mask (the environment's weight above), not a cut-out: the surface stays whole, as
    // the client's EnvMetal (form 5) keeps it. Read as an opacity, an alpha-keyed material (blend 1: alpha test at
    // 224/255, CGxDevice::s_alphaRef) lost every pixel: Black Rook Hold's library wall (material 69, its first
    // texture's alpha under 96 nearly everywhere) showed the sky through it.
#elif FORM == 8
    // TwoLayerTerrain: the second layer laid in the object's plane, under the first by the second colour's alpha.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1);
    diffuse = lerp(t2.rgb, t1.rgb, second.a);
    opacity = t1.a;
#elif FORM == 9
    // DiffuseEmissive: the second texture glowing by its alpha and the second colour's.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1);
    diffuse = t1.rgb;
    emissive = t2.rgb * t2.a * second.a;
    opacity = t1.a;
#elif FORM == 11
    // MaskedEnvMetal: the first texture times the environment, the third laid by its alpha, under the first's alpha.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1), t3 = tex2D(Slot2, C2);
    float f = saturate(t3.a * second.a);
    diffuse = lerp(lerp(t1.rgb * t2.rgb * 2.0, t3.rgb, f), t1.rgb, t1.a);
    opacity = t1.a;
#elif FORM == 12
    // EnvMetalEmissive: the metal lighting the environment, the third texture glowing by its alpha.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1), t3 = tex2D(Slot2, C2);
    diffuse = t1.rgb;
    emissive = t1.rgb * t1.a * t2.rgb + t3.rgb * t3.a * second.a;
    opacity = t1.a;
#elif FORM == 13
    // TwoLayerDiffuseOpaque: the first layer over the second by the second colour's alpha.
    diffuse = lerp(tex2D(Slot1, C1).rgb, tex2D(Slot0, UV0).rgb, second.a);
#elif FORM == 15
    // TwoLayerDiffuseEmissive: the second layer's dark part lit, its bright part glowing, under the first.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1);
    diffuse = lerp(t2.rgb * (1.0 - t2.a), t1.rgb, second.a);
    emissive = t2.rgb * t2.a * (1.0 - second.a);
    opacity = t1.a;
#elif FORM == 17
    // AdditiveMaskedEnvMetal: the environment's product plus the masked third texture, under the first's alpha.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1), t3 = tex2D(Slot2, C2);
    diffuse = lerp(t1.rgb * t2.rgb * 2.0 + t3.rgb * saturate(t3.a * second.a), t1.rgb, t1.a);
#elif FORM == 18 || FORM == 20
    // TwoLayerDiffuseMod2x / Alpha: the second layer over the first by its alpha, the first back by the second
    // colour's alpha (Mod2x) or the third texture's (Alpha), the result doubled by the third texture.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1), t3 = tex2D(Slot2, C2);
    float3 over = lerp(t1.rgb, t2.rgb, t2.a);
#if FORM == 18
    float3 back = lerp(over, t1.rgb, second.a);
#else
    float3 back = lerp(over, t1.rgb, t3.a);
#endif
    diffuse = back * t3.rgb * 2.0;
    opacity = t1.a;
#elif FORM == 19
    // TwoLayerDiffuseMod2xNA: the first texture doubled by the second where the second colour's alpha says.
    float4 t1 = tex2D(Slot0, UV0), t2 = tex2D(Slot1, C1);
    diffuse = lerp(t1.rgb, t1.rgb * t2.rgb * 2.0, second.a);
    opacity = t1.a;
#elif FORM == 23
    // The four layers, as retail's uber.bls case 23 reads them (from its disassembly): weights w = (v9.xyz, 1 - saturate(v9.x + v9.y + v9.z)) from MOC2 [C]; heights
    // hh = max(t17..t20 alpha at the four coordinate sets, 0.004) [C: the disassembly samples t17, t18, t19, t20 into the w, w, x, y
    // components through the swizzles .xyzw, .xyzw, .wxyz, .xwyz: each takes the alpha; an earlier reading of ".x" was wrong]; a = w * hh;
    // b = a * (1 - saturate(max(a) - a)) (transition 1.0), normalised [C]; the albedo the layers t1..t4 mixed by b [C]; then
    // lerp(albedo, cb2[5].xyz, v9.w) [C], cb2[5].xyz being the material's colour [guessed: the constant LayerTint]; the light MOCV * 2
    // as every material. The environment term is there [C: r2 = t0 at the sphere-map coordinates; r6 = r2 * (mixed.a * mixed.rgb)]. The slots here: layers Slot1..4 (MOMT
    // texture_2, texture_3, color_2, flags_2 = retail t1..t4), heights Slot5..8 (the four runTimeData fields = t17..t20;
    // 262 of 2014 exported materials name them, with a flat grey 128 x 128 each in the ones checked; the others read 0
    // there: all four heights equal, the plain weights).
    float4 l0 = tex2D(Slot1, UV0), l1 = tex2D(Slot2, UV1), l2 = tex2D(Slot3, UV2), l3 = tex2D(Slot4, UV3);
    float4 heights = max(float4(tex2D(Slot5, UV0).a, tex2D(Slot6, UV1).a, tex2D(Slot7, UV2).a, tex2D(Slot8, UV3).a), 0.004);
    float4 weights = float4(second.rgb, 1.0 - saturate(dot(second.rgb, 1.0)));
    float4 shares = weights * heights;
    float top = max(max(shares.x, shares.y), max(shares.z, shares.w));
    shares = shares * (1.0 - saturate(top - shares));
    shares = shares / dot(shares, 1.0);
    float4 mixed = l0 * shares.x + l1 * shares.y + l2 * shares.z + l3 * shares.w;
    emissive = mixed.a * tex2D(Slot0, ENV).rgb * mixed.rgb;
    diffuse = lerp(mixed.rgb, LayerTint.xyz, second.a);
#endif

    float3 light = i.diffuse.rgb + bake;
#if MODE
    light *= ShadowLight(i);
#endif
    float4 color = float4(diffuse * light * 2.0 + emissive, opacity * i.diffuse.a);
#if ALPHATEST
    clip(color.a - FogColor.w);
#endif
    color.rgb = i.fog * (color.rgb - FogColor.rgb) + FogColor.rgb;
    return color;
}
