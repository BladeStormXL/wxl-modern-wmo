// SPDX-License-Identifier: GPL-3.0-or-later
// The map object vertex programs (vs_3_0), after MapObjCommon.hlsl: the client's lighting, fog and shadow coordinates,
// and each kind's coordinates.
//
// The map's lights (the wxl.maplight service): c40.x their count, c40.y 1 when given (the
// client's point lights c17-c27 then left out: the same lights, all of them), from c41 four rows a light in the model's
// space (the group's world transform undone), as wxl-modern-adt's terrain program lights a vertex: colour * max(L.n, 0) *
// window * cone / (c + l d + q d^2), the window 1 - smoothstep from 3/4 of the reach to its end (row 0's w: 4 / end), the
// cone a spot's (row 3: direction, cos outer; row 1's w: cos inner; zero for a point). At most 44 (c41-c216, under the
// shadow rows c224).
//
// A transition batch drawn in one pass (c40.z 1): lit as retail's
// uber programs light it (uber.bls: ambient = lerp(interior, exterior, v5.w), sun = lerp(interior, exterior, v5.w)), by its
// vertices' alpha (the client's AttenTransVerts weight, 1 outside): the ambient from the interior's (c39, the root's colour, as
// CMapObjGroup::SetLighting's mode 3) to the exterior's (c10), the sun from none (mode 3's) to the exterior's (c11), one
// shadow and one fog (the exterior pass's); its alpha 1 (the weight is no opacity). Where the client draws it twice, outside
// lit then inside lit added by the alpha.
#define MAX_MAP_LIGHTS 44

float4 Projection[4] : register(c2);
float4 Ambient : register(c10);
float4 SunColor : register(c11);
float4 SunDirection : register(c12);
float4 LightColor[4] : register(c17);
float4 LightPosition[4] : register(c21);
float4 Attenuation0 : register(c25);
float4 Attenuation1 : register(c26);
float4 Attenuation2 : register(c27);
float4 Diffuse : register(c28);
float4 Emissive : register(c29);
float4 FogRow : register(c30);
float4 ModelView[3] : register(c31);
float4 InteriorAmbient : register(c39);
float4 MapLightCount : register(c40);
float4 MapLights[4 * MAX_MAP_LIGHTS] : register(c41);
float4 ShadowRows[12] : register(c224);

struct VertexIn
{
    float4 position : POSITION;
    float3 normal : NORMAL;
    float4 color : COLOR0;
    float4 color1 : COLOR1;
    float2 uv0 : TEXCOORD0;
    float2 uv1 : TEXCOORD1;
    float2 uv2 : TEXCOORD2;
    float2 uv3 : TEXCOORD3;
    float4 layers : TEXCOORD4;
};

struct VertexOut
{
    float4 position : POSITION;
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
#if SHADOW
#if COORDS == 1
    float4 view : TEXCOORD1;
    float4 normal : TEXCOORD2;
    float4 shadow0 : TEXCOORD3;
#if SHADOW == 2
    float4 shadow1 : TEXCOORD4;
    float4 shadow2 : TEXCOORD5;
#endif
#else
    float4 view : TEXCOORD2;
    float4 normal : TEXCOORD3;
    float4 shadow0 : TEXCOORD4;
#if SHADOW == 2
    float4 shadow1 : TEXCOORD5;
    float4 shadow2 : TEXCOORD6;
#endif
#endif
#endif
    float fog : FOG;
};

/// The client's reflection coordinates (its MapObjDiffuse_T1_Refl): the view direction reflected about the normal.
float2 Reflection(float3 view, float3 n)
{
    float3 d = normalize(view);
    return (d - n * (2.0 * dot(d, n))).xy;
}

/// A sphere map's coordinates of the reflected view direction (the newer clients' environment coordinates).
float2 Sphere(float3 view, float3 n)
{
    float3 d = normalize(view);
    float3 r = d - n * (2.0 * dot(d, n));
    return -normalize(float3(r.x, r.y, r.z + 1.0)).xy * 0.5 + 0.5;
}

VertexOut main(VertexIn i)
{
    VertexOut o;
    float4 p = float4(i.position.xyz, 1.0);
    float4 view = float4(dot(ModelView[0], p), dot(ModelView[1], p), dot(ModelView[2], p), 1.0);
    o.position = float4(dot(Projection[0], view), dot(Projection[1], view), dot(Projection[2], view), dot(Projection[3], view));
    o.fog = min(pow(max(view.z * FogRow.x + FogRow.y, 0.0), FogRow.z), 1.0);

    float3 n = float3(dot(ModelView[0].xyz, i.normal), dot(ModelView[1].xyz, i.normal), dot(ModelView[2].xyz, i.normal));
    n = normalize(n);
#if LIT
#if KIND == KIND_T1_LOD
    const bool transition = false;   // a level group has no vertex colours: no weight
#else
    const bool transition = MapLightCount.z > 0.0;
#endif
    float outside = transition ? saturate(i.color.w) : 1.0;
    float3 ambient = transition ? lerp(InteriorAmbient.xyz, Ambient.xyz, outside) : Ambient.xyz;
    float3 light = saturate(dot(-SunDirection.xyz, n)) * (SunColor.xyz * outside) + ambient;
    [branch] if (MapLightCount.y > 0.0) {
        [loop] for (int m = 0; m < MAX_MAP_LIGHTS; ++m) {
            if (m >= MapLightCount.x)
                break;
            float4 at = MapLights[4 * m];
            float4 colour = MapLights[4 * m + 1];
            float4 terms = MapLights[4 * m + 2];
            float4 spot = MapLights[4 * m + 3];
            float4 pm = float4(at.xyz, 1.0);
            float3 l = float3(dot(ModelView[0], pm), dot(ModelView[1], pm), dot(ModelView[2], pm)) - view.xyz;
            float d2 = dot(l, l);
            float r = rsqrt(d2);
            float d = d2 * r;
            float x = saturate(d * at.w - 3.0);
            float shade = (1.0 - x * x * (3.0 - 2.0 * x)) / (terms.x + terms.y * d + terms.z * d2);
            [branch] if (dot(spot.xyz, spot.xyz) > 0.0) {
                float3 dir = normalize(float3(dot(ModelView[0].xyz, spot.xyz), dot(ModelView[1].xyz, spot.xyz), dot(ModelView[2].xyz, spot.xyz)));
                shade *= smoothstep(spot.w, colour.w, dot(-l * r, dir));
            }
            light += colour.xyz * (shade * max(dot(l, n) * r, 0.0));
        }
    } else {
#if LIGHTS >= 1
        float4 a0 = Attenuation0, a1 = Attenuation1, a2 = Attenuation2;
        [unroll] for (int k = 0; k < LIGHTS; ++k) {
            float3 l = LightPosition[k].xyz - view.xyz;
            float d2 = dot(l, l);
            float r = rsqrt(d2);
            float att = 1.0 / (a0[k] + a1[k] * (d2 * r) + a2[k] * d2);
            light += LightColor[k].xyz * (att * max(dot(l, n) * r, 0.0));
        }
#endif
    }
#if KIND == KIND_T1_LOD
    // A level group has no vertex colours (the given neutral list is not read): its baked textures carry the lighting, so
    // the scene's light alone modulates the colour texture, where a base group adds its baked vertex colours to it.
    o.diffuse = float4(saturate(Diffuse.xyz * saturate(light) + Emissive.xyz), 1.0);
#else
    o.diffuse = float4(saturate(Diffuse.xyz * saturate(light) + i.color.xyz + Emissive.xyz), transition ? 1.0 : saturate(i.color.w));
#endif
#else
#if KIND == KIND_T1_LOD
    o.diffuse = float4(127.0 / 255.0, 127.0 / 255.0, 127.0 / 255.0, 1.0); // the client's neutral colour: the texture as it is
#else
    o.diffuse = i.color;
#endif
#endif
#if HAS_COLOR1
#if KIND == KIND_FOUR
    o.color1 = i.layers;
#else
    o.color1 = i.color1;
#endif
#endif

    o.t0 = float4(i.uv0, 0.0, 0.0);
#if KIND == KIND_T1_REFL
    o.t1 = float4(Reflection(view.xyz, n), 0.0, 0.0);
#elif KIND == KIND_COMP
    o.t1 = float4(i.uv1, 0.0, 0.0);
#elif KIND == KIND_T1_ENV_T2
    o.t0 = float4(i.uv0, i.uv1);
    o.t1 = float4(Sphere(view.xyz, n), 0.0, 0.0);
#elif KIND == KIND_COMP_REFL
    o.t0 = float4(i.uv0, i.uv1);
    o.t1 = float4(Reflection(view.xyz, n), 0.0, 0.0);
#elif KIND == KIND_COMP_TERRAIN
    o.t1 = float4(i.position.xy * 0.24, 0.0, 0.0);
#elif KIND == KIND_COMP_ALPHA
    o.t0 = float4(i.uv0, i.uv1);
    o.t1 = float4(i.uv2, 0.0, 0.0);
#elif KIND == KIND_FOUR
    o.t0 = float4(i.uv0, i.uv1);
    o.t1 = float4(i.uv2, i.uv3);
#endif
#if KIND == KIND_FOUR
    float2 env = Sphere(view.xyz, n);
#endif
#if ENV_REGISTER
    o.t2 = float4(env, 0.0, 0.0);
#endif

#if SHADOW
#if KIND == KIND_FOUR
    o.view = float4(view.xyz, env.x);
    o.normal = float4(n, env.y);
#else
    o.view = float4(view.xyz, 0.0);
    o.normal = float4(n, 0.0);
#endif
    o.shadow0 = float4(dot(view, ShadowRows[0]), dot(view, ShadowRows[1]), dot(view, ShadowRows[2]), 0.0);
#if SHADOW == 2
    o.shadow1 = float4(dot(view, ShadowRows[3]), dot(view, ShadowRows[4]), dot(view, ShadowRows[5]), 0.0);
    o.shadow2 = float4(dot(view, ShadowRows[6]), dot(view, ShadowRows[7]), dot(view, ShadowRows[8]), 0.0);
    o.shadow0.w = dot(view, ShadowRows[9]);
    o.shadow1.w = dot(view, ShadowRows[10]);
    o.shadow2.w = dot(view, ShadowRows[11]);
#endif
#endif
    return o;
}
