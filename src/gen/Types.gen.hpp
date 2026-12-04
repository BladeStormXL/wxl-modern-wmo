// SPDX-License-Identifier: GPL-3.0-or-later
// The client's types the generated functions name. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#pragma pack(push, 1)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
namespace wxl_modern_wmo::gen
{
    namespace Blizzard::File
    {
        struct StreamRecord;
    }

    struct BspQuery;

    struct BspQuery_Segment;

    struct BspQuery_SegmentLink;

    struct BspQuery_Volume_CAaBox;

    struct BspQuery_Volume_CWFrustum;

    struct C2Vector;

    struct C2iVector;

    struct C3Ray;

    struct C3Segment;

    struct C3Vector;

    struct C44Matrix;

    struct C4Plane;

    struct C4Quaternion;

    struct C4Vector;

    struct CAaBox;

    struct CAaBsp;

    struct CAaBspDigestCache;

    struct CAaBspNode;

    struct CAaBspNodeDigest;

    struct CAaSphere;

    struct CAsyncObject;

    struct CAsyncQueue;

    struct CBarrier;

    struct CBarrier_Contact;

    struct CBoundingBox;

    struct CChunkLiquid;

    struct CDetailDoodadInst;

    struct CFacet;

    struct CFrustum;

    struct CGxApiLight;

    struct CGxAppRenderState;

    struct CGxBatch;

    struct CGxBuf;

    struct CGxCaps;

    struct CGxDevice;

    struct CGxDevice_TextureTarget;

    struct CGxFormat;

    struct CGxGammaRamp;

    struct CGxMatrixStack;

    struct CGxPool;

    struct CGxPushedRenderState;

    struct CGxQuery;

    struct CGxShader;

    struct CGxStateBom;

    struct CGxTex;

    struct CGxTexFlags;

    struct CGxVertexAttrib;

    struct CGxVertexPCT0T1;

    struct CGxVertexPNC;

    struct CGxVertexPNC2T2;

    struct CGxVertexPNCT;

    struct CHandleObject;

    struct CImVector;

    struct CM2Light;

    struct CM2Lighting;

    struct CM2Model;

    struct CM2Scene;

    struct CMapAreaLow;

    struct CMapBaseObj;

    struct CMapBaseObjLink;

    struct CMapChunk;

    struct CMapDoodadDef;

    struct CMapEntity;

    struct CMapLight;

    struct CMapObj;

    struct CMapObjDef;

    struct CMapObjDefGroup;

    struct CMapObjGroup;

    struct CMapObjGroup_VertArray;

    struct CMapObjIndex;

    struct CMapObjOccluder;

    struct CMapRenderChunk;

    struct CMapStaticEntity;

    struct CRange;

    struct CRect;

    struct CShaderEffect;

    struct CSortEntry;

    struct CSortTable;

    struct CStatus;

    struct CStatus_STATUSENTRY;

    struct CTexture;

    struct CTextureAtlas;

    struct CWFrustum;

    struct CWorldAntiOccluder;

    struct CWorldOccluder;

    struct CiRect;

    struct DNFogInfo;

    struct DNLightState;

    namespace DayNight
    {
        struct CurrentLight;
    }

    namespace DayNight
    {
        struct CurrentLight_SkyboxBlend;
    }

    namespace DayNight
    {
        struct DNInfo;
    }

    namespace DayNight
    {
        struct DNOverrideSky;
    }

    struct EmergencyMem;

    struct FVBBList_Block;

    struct HASHKEY_DWORD;

    struct HASHKEY_NONE;

    struct HASHKEY_STR;

    struct HASHKEY_STRI;

    struct HASHKEY_TEXTUREFILE;

    struct HOBJECT__;

    struct IDatabase_LiquidMaterialRec;

    struct IDatabase_LiquidTypeRec;

    struct IOMpqUnit;

    struct LightRec;

    namespace Liquid
    {
        struct CInstance;
    }

    struct LiquidMaterialRec;

    struct LiquidTypeRec;

    struct SArchive;

    struct SE2SoundKitObject;

    struct SESound;

    struct SESoundInternal;

    struct SFileImpl;

    struct SFileLock;

    struct SIffChunk;

    struct SMOBatch;

    struct SMODoodadDef;

    struct SMODoodadSet;

    struct SMOFog;

    struct SMOFog_Fog;

    struct SMOGroupHeader;

    struct SMOGroupInfo;

    struct SMOHeader;

    struct SMOLTile;

    struct SMOLight;

    union SMOLiquidVert;

    struct SMOMVert;

    struct SMOMaterial;

    struct SMOPoly;

    struct SMOPortal;

    struct SMOPortalRef;

    struct SMOVisibleBlock;

    struct SMOWVert;

    struct TSBaseArray_C2Vector;

    struct TSBaseArray_C3Vector;

    struct TSBaseArray_CBarrier_Contact;

    struct TSBaseArray_CGxAppRenderState;

    struct TSBaseArray_CGxPushedRenderState;

    struct TSBaseArray_CGxStateBom;

    struct TSBaseArray_CGxVertexPCT0T1;

    struct TSBaseArray_CImVector;

    struct TSBaseArray_CMapChunk_ptr;

    struct TSBaseArray_CMapLight_ptr;

    struct TSBaseArray_CMapObjDefGroup_ptr;

    struct TSBaseArray_EGxRenderState;

    struct TSBaseArray_TSExplicitList_CGxShader;

    struct TSBaseArray_TSExplicitList_CMapObjDef;

    struct TSBaseArray_unsignedchar;

    struct TSBaseArray_unsignedint;

    struct TSBaseArray_unsignedshort;

    struct TSCGrowableArray_CMapObjDefGroup_ptr_4;

    struct TSExplicitList_CGxQuery_8;

    struct TSExplicitList_CGxShader_572662307;

    struct TSExplicitList_CGxTex_64;

    struct TSExplicitList_CMapBaseObjLink_12;

    struct TSExplicitList_CMapBaseObjLink_20;

    struct TSExplicitList_CMapObjDef_572662307;

    struct TSExplicitList_CMapObjGroup_436;

    struct TSExplicitList_CMapObjGroup_VertArray_0;

    struct TSExplicitList_CMapObjOccluder_28;

    struct TSExplicitList_CMapRenderChunk_0;

    struct TSExplicitList_CStatus_STATUSENTRY_8;

    struct TSExplicitList_CWFrustum_244;

    struct TSExplicitList_VBBList_Block_0;

    struct TSFixedArray_C2Vector;

    struct TSFixedArray_C3Vector;

    struct TSFixedArray_CBarrier_Contact;

    struct TSFixedArray_CGxAppRenderState;

    struct TSFixedArray_CGxPushedRenderState;

    struct TSFixedArray_CGxStateBom;

    struct TSFixedArray_CGxVertexPCT0T1;

    struct TSFixedArray_CImVector;

    struct TSFixedArray_CMapChunk_ptr;

    struct TSFixedArray_CMapLight_ptr;

    struct TSFixedArray_CMapObjDefGroup_ptr;

    struct TSFixedArray_EGxRenderState;

    struct TSFixedArray_TSExplicitList_CGxShader;

    struct TSFixedArray_TSExplicitList_CMapObjDef;

    struct TSFixedArray_unsignedchar;

    struct TSFixedArray_unsignedint;

    struct TSFixedArray_unsignedshort;

    struct TSGetExplicitLink_CMapAreaLow;

    struct TSGetExplicitLink_CMapBaseObjLink;

    struct TSGetExplicitLink_CMapObjDef;

    struct TSGetExplicitLink_CMapObjOccluder;

    struct TSGrowableArray_C2Vector;

    struct TSGrowableArray_C3Vector;

    struct TSGrowableArray_CBarrier_Contact;

    struct TSGrowableArray_CGxPushedRenderState;

    struct TSGrowableArray_CGxVertexPCT0T1;

    struct TSGrowableArray_CImVector;

    struct TSGrowableArray_CMapChunk_ptr;

    struct TSGrowableArray_CMapLight_ptr;

    struct TSGrowableArray_CMapObjDefGroup_ptr;

    struct TSGrowableArray_EGxRenderState;

    struct TSGrowableArray_TSExplicitList_CGxShader;

    struct TSGrowableArray_TSExplicitList_CMapObjDef;

    struct TSGrowableArray_unsignedchar;

    struct TSGrowableArray_unsignedint;

    struct TSGrowableArray_unsignedshort;

    struct TSHashObject_CMapDoodadDef_HASHKEY_DWORD;

    struct TSHashObject_CMapObj_HASHKEY_NONE;

    struct TSHashObject_CMapObjDef_HASHKEY_NONE;

    struct TSHashObject_CShaderEffect_HASHKEY_STRI;

    struct TSHashObject_CTexture_HASHKEY_TEXTUREFILE;

    struct TSHashTable_CGxShader_HASHKEY_STRI;

    struct TSHashTable_CMapObjDef_HASHKEY_NONE;

    struct TSLink_CAsyncObject;

    struct TSLink_CChunkLiquid;

    struct TSLink_CDetailDoodadInst;

    struct TSLink_CGxBuf;

    struct TSLink_CGxPool;

    struct TSLink_CGxQuery;

    struct TSLink_CGxShader;

    struct TSLink_CGxTex;

    struct TSLink_CMapAreaLow;

    struct TSLink_CMapBaseObj;

    struct TSLink_CMapBaseObjLink;

    struct TSLink_CMapChunk;

    struct TSLink_CMapDoodadDef;

    struct TSLink_CMapEntity;

    struct TSLink_CMapObj;

    struct TSLink_CMapObjDef;

    struct TSLink_CMapObjDefGroup;

    struct TSLink_CMapObjGroup_VertArray;

    struct TSLink_CMapObjGroup;

    struct TSLink_CMapObjOccluder;

    struct TSLink_CMapRenderChunk;

    struct TSLink_CShaderEffect;

    struct TSLink_CStatus_STATUSENTRY;

    struct TSLink_CTexture;

    struct TSLink_CWFrustum;

    struct TSLink_CWorldAntiOccluder;

    struct TSLink_CWorldOccluder;

    struct TSLink_SE2SoundKitObject;

    struct TSLink_VBBList_Block;

    struct TSLink_void;

    struct TSLinkedNode_CGxBuf;

    struct TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid;

    struct TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst;

    struct TSList_CGxBuf_TSGetLink_CGxBuf;

    struct TSList_CGxPool_TSGetLink_CGxPool;

    struct TSList_CGxQuery_TSGetExplicitLink_CGxQuery;

    struct TSList_CGxShader_TSGetExplicitLink_CGxShader;

    struct TSList_CGxTex_TSGetExplicitLink_CGxTex;

    struct TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow;

    struct TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink;

    struct TSList_CMapChunk_TSGetExplicitLink_CMapChunk;

    struct TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef;

    struct TSList_CMapEntity_TSGetExplicitLink_CMapEntity;

    struct TSList_CMapObj_TSGetExplicitLink_CMapObj;

    struct TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef;

    struct TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup;

    struct TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup;

    struct TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray;

    struct TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder;

    struct TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk;

    struct TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY;

    struct TSList_CWFrustum_TSGetExplicitLink_CWFrustum;

    struct TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder;

    struct TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder;

    struct TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block;

    struct TSList_void_TSGetLink_void;

    struct VBBList;

    struct VBBList_Block;

    struct WOWGUID;

    namespace World
    {
        struct TriData;
    }

    namespace World
    {
        struct TriData_Batch;
    }

    struct WowClientDB_LiquidMaterialRec;

    struct WowClientDB_LiquidTypeRec;

    struct WowClientDB_Base;

    struct WowClientDB_Common_LiquidMaterialRec;

    struct WowClientDB_Common_LiquidTypeRec;

    enum C3Vector_EAxis
    {
        AXIS_X = 0,
        AXIS_Y = 1,
        AXIS_Z = 2,
    };

    enum CGxFormat_Format
    {
        Fmt_Rgb565 = 0,
        Fmt_ArgbX888 = 1,
        Fmt_Argb8888 = 2,
        Fmt_Argb2101010 = 3,
        Fmt_Ds160 = 4,
        Fmt_Ds24X = 5,
        Fmt_Ds248 = 6,
        Fmt_Ds320 = 7,
        Formats_Last = 8,
    };

    enum CGxMatrixStack_EMatrixFlags
    {
        F_Identity = 1,
    };

    enum EGxApi
    {
        GxApi_OpenGl = 0,
        GxApi_D3d9 = 1,
        GxApi_D3d9Ex = 2,
        GxApi_D3d10 = 3,
        GxApi_D3d11 = 4,
        GxApi_GLL = 5,
        GxApis_Last = 6,
    };

    enum EGxColorFormat
    {
        GxCF_argb = 0,
        GxCF_rgba = 1,
        GxColorFormats_Last = 2,
    };

    enum EGxMasterEnables
    {
        GxMasterEnable_Lighting = 0,
        GxMasterEnable_Fog = 1,
        GxMasterEnable_DepthTest = 2,
        GxMasterEnable_DepthWrite = 3,
        GxMasterEnable_ColorWrite = 4,
        GxMasterEnable_Culling = 5,
        GxMasterEnable_DoubleBuffering = 6,
        GxMasterEnable_NormalProjection = 7,
        GxMasterEnable_PolygonFill = 8,
        GxMasterEnables_Last = 9,
    };

    enum EGxPoolTarget
    {
        GxPoolTarget_Vertex = 0,
        GxPoolTarget_Index = 1,
        GxPoolTargets_Last = 2,
    };

    enum EGxPoolUsage
    {
        GxPoolUsage_Static = 0,
        GxPoolUsage_Dynamic = 1,
        GxPoolUsage_Stream = 2,
        GxPoolUsages_Last = 3,
    };

    enum EGxPrim
    {
        GxPrim_Points = 0,
        GxPrim_Lines = 1,
        GxPrim_LineStrip = 2,
        GxPrim_Triangles = 3,
        GxPrim_TriangleStrip = 4,
        GxPrim_TriangleFan = 5,
        GxPrims_Last = 6,
    };

    enum EGxRenderState
    {
        GxRs_PolygonOffset = 0,
        GxRs_MatDiffuse = 1,
        GxRs_MatEmissive = 2,
        GxRs_MatSpecular = 3,
        GxRs_MatSpecularExp = 4,
        GxRs_NormalizeNormals = 5,
        GxRs_BlendingMode = 6,
        GxRs_AlphaRef = 7,
        GxRs_FogStart = 8,
        GxRs_FogEnd = 9,
        GxRs_FogColor = 10,
        GxRs_Lighting = 11,
        GxRs_Fog = 12,
        GxRs_DepthTest = 13,
        GxRs_DepthFunc = 14,
        GxRs_DepthWrite = 15,
        GxRs_ColorWrite = 16,
        GxRs_Culling = 17,
        GxRs_ClipPlaneMask = 18,
        GxRs_Multisample = 19,
        GxRs_ScissorTest = 20,
        GxRs_Texture0 = 21,
        GxRs_Texture1 = 22,
        GxRs_Texture2 = 23,
        GxRs_Texture3 = 24,
        GxRs_Texture4 = 25,
        GxRs_Texture5 = 26,
        GxRs_Texture6 = 27,
        GxRs_Texture7 = 28,
        GxRs_Texture8 = 29,
        GxRs_Texture9 = 30,
        GxRs_Texture10 = 31,
        GxRs_Texture11 = 32,
        GxRs_Texture12 = 33,
        GxRs_Texture13 = 34,
        GxRs_Texture14 = 35,
        GxRs_Texture15 = 36,
        GxRs_ColorOp0 = 37,
        GxRs_ColorOp1 = 38,
        GxRs_ColorOp2 = 39,
        GxRs_ColorOp3 = 40,
        GxRs_ColorOp4 = 41,
        GxRs_ColorOp5 = 42,
        GxRs_ColorOp6 = 43,
        GxRs_ColorOp7 = 44,
        GxRs_AlphaOp0 = 45,
        GxRs_AlphaOp1 = 46,
        GxRs_AlphaOp2 = 47,
        GxRs_AlphaOp3 = 48,
        GxRs_AlphaOp4 = 49,
        GxRs_AlphaOp5 = 50,
        GxRs_AlphaOp6 = 51,
        GxRs_AlphaOp7 = 52,
        GxRs_TexGen0 = 53,
        GxRs_TexGen1 = 54,
        GxRs_TexGen2 = 55,
        GxRs_TexGen3 = 56,
        GxRs_TexGen4 = 57,
        GxRs_TexGen5 = 58,
        GxRs_TexGen6 = 59,
        GxRs_TexGen7 = 60,
        GxRs_TextureShader0 = 61,
        GxRs_TextureShader1 = 62,
        GxRs_TextureShader2 = 63,
        GxRs_TextureShader3 = 64,
        GxRs_TextureShader4 = 65,
        GxRs_TextureShader5 = 66,
        GxRs_TextureShader6 = 67,
        GxRs_TextureShader7 = 68,
        GxRs_TextureCoord0 = 69,
        GxRs_TextureCoord1 = 70,
        GxRs_TextureCoord2 = 71,
        GxRs_TextureCoord3 = 72,
        GxRs_TextureCoord4 = 73,
        GxRs_TextureCoord5 = 74,
        GxRs_TextureCoord6 = 75,
        GxRs_TextureCoord7 = 76,
        GxRs_VertexShader = 77,
        GxRs_PixelShader = 78,
        GxRs_PointScale = 79,
        GxRs_PointScaleAttenuation = 80,
        GxRs_PointScaleMin = 81,
        GxRs_PointScaleMax = 82,
        GxRs_PointSprite = 83,
        Unk84 = 84,
        GxRs_ColorMaterial = 85,
        GxRenderStates_Last = 86,
    };

    enum EGxShTarget
    {
        GxSh_Vertex = 0,
        GxSh_Hull = 1,
        GxSh_Domain = 2,
        GxSh_Geometry = 3,
        GxSh_Pixel = 4,
        GxSh_Compute = 5,
        GxShTargets_Last = 6,
    };

    enum EGxTexFormat
    {
        GxTex_Unknown = 0,
        GxTex_Abgr8888 = 1,
        GxTex_Argb8888 = 2,
        GxTex_Argb4444 = 3,
        GxTex_Argb1555 = 4,
        GxTex_Rgb565 = 5,
        GxTex_Dxt1 = 6,
        GxTex_Dxt3 = 7,
        GxTex_Dxt5 = 8,
        GxTex_Uv88 = 9,
        GxTex_Gr1616F = 10,
        GxTex_R32F = 11,
        GxTex_D24X8 = 12,
        GxTexFormats_Last = 13,
    };

    enum EGxTexOp
    {
        GxTexOp_Mod = 0,
        GxTexOp_Mod2x = 1,
        GxTexOp_Add = 2,
        GxTexOp_PassThru = 3,
        GxTexOp_Decal = 4,
        GxTexOp_Fade = 5,
        GxTexOps_Last = 6,
    };

    enum EGxTexTarget
    {
        GxTex_2d = 0,
        GxTex_CubeMap = 1,
        GxTex_Rectangle = 2,
        GxTex_NonPow2 = 3,
        GxTexTargets_Last = 4,
    };

    enum EGxTexWrapMode
    {
        GxTex_Clamp = 0,
        GxTex_Wrap = 1,
    };

    enum EGxVertexAttrib
    {
        GxVA_Position = 0,
        GxVA_BlendWeight = 1,
        GxVA_BlendIndices = 2,
        GxVA_Normal = 3,
        GxVA_Color0 = 4,
        GxVA_Color1 = 5,
        GxVA_TexCoord0 = 6,
        GxVA_TexCoord1 = 7,
        GxVA_TexCoord2 = 8,
        GxVA_TexCoord3 = 9,
        GxVA_TexCoord4 = 10,
        GxVA_TexCoord5 = 11,
        GxVA_TexCoord6 = 12,
        GxVA_TexCoord7 = 13,
        GxVAs_Last = 14,
    };

    enum EGxVertexBufferFormat
    {
        GxVBF_P = 0,
        GxVBF_PN = 1,
        GxVBF_PNC = 2,
        GxVBF_PNT = 3,
        GxVBF_PNCT = 4,
        GxVBF_PNT2 = 5,
        GxVBF_PNCT2 = 6,
        GxVBF_PC = 7,
        GxVBF_PCT = 8,
        GxVBF_PCT2 = 9,
        GxVBF_PT = 10,
        GxVBF_PT2 = 11,
        GxVBF_PBNT2 = 12,
        GxVBF_PNC2T2 = 13,
        GxVertexBufferFormats_Last = 14,
    };

    enum EGxXform
    {
        GxXform_Tex0 = 0,
        GxXform_Tex1 = 1,
        GxXform_Tex2 = 2,
        GxXform_Tex3 = 3,
        GxXform_Tex4 = 4,
        GxXform_Tex5 = 5,
        GxXform_Tex6 = 6,
        GxXform_Tex7 = 7,
        GxXform_World = 8,
        GxXform_Projection = 9,
        GxXform_View = 10,
        GxXforms_Last = 11,
    };

    enum Enables : uint32_t
    {
        Enable_Doodads = 1,
        Enable_Chunks = 2,
        Enable_Lod = 4,
        Enable_Texture = 8,
        Enable_Sky = 16,
        Enable_Culling = 32,
        Enable_Shadow = 64,
        Enable_Collision = 128,
        Enable_MapObjs = 256,
        Enable_MapObjLight = 512,
        Enable_VertexLight = 1024,
        Enable_MapObjTex = 2048,
        Enable_Portals = 4096,
        Enable_PortalVis = 8192,
        Enable_NoFullAlpha = 16384,
        Enable_NoAnimation = 32768,
        Enable_DebugBSP = 65536,
        Enable_CrappyBatches = 131072,
        Enable_ZoneBounds = 262144,
        Enable_MapObjBSP = 524288,
        Enable_DetailDoodads = 1048576,
        Enable_ShowQuery = 2097152,
        Enable_AABoxes = 4194304,
        Enable_Trilinear = 8388608,
        Enable_Water = 16777216,
        Enable_Particulates = 33554432,
        Enable_LowDetail = 67108864,
        Enable_Specular = 134217728,
        Enable_PixelShaders = 268435456,
        Enable_ShowTris = 536870912,
        Enable_ShowNormals = 1073741824,
        Enable_Anisotropic = 2147483648,
    };

    enum M2LIGHTTYPE
    {
        M2LIGHT_DIRECT = 0,
        M2LIGHT_POINT = 1,
    };

    enum MapObjFlag
    {
        MAPOBJ_FLAG_UNPLACED = 1,
        MAPOBJ_FLAG_INTERIOR = 2,
        MAPOBJ_FLAG_EXTERIOR = 4,
        MAPOBJ_FLAG_REFS_CREATED = 8,
        MAPOBJ_FLAG_GROUP_INIT = 16,
        MAPOBJ_FLAG_DISABLED = 32,
        MAPOBJ_FLAG_IMPASSABLE = 64,
        MAPOBJ_FLAG_PREPARED = 128,
        MAPOBJ_FLAG_NO_HITTEST = 256,
        MAPOBJ_FLAG_IN_MAPOBJ = 512,
        MAPOBJ_FLAG_NO_DEPTH_SORT = 1024,
        MAPOBJ_FLAG_BIODOME = 2048,
        MAPOBJ_FLAG_PROJ_TEX = 4096,
        MAPOBJ_FLAG_NO_MAPOBJ_LINK = 8192,
        MAPOBJ_FLAG_INT_FOG = 32768,
        MAPOBJ_FLAG_MAPOBJDEF = 65536,
        MAPOBJ_FLAG_SHADOW_20000 = 131072,
    };

    enum STATUS_TYPE
    {
        STATUS_INFO = 0,
        STATUS_WARNING = 1,
        STATUS_ERROR = 2,
        STATUS_FATAL = 3,
        STATUS_NUMTYPES = 4,
    };

    struct BspQuery
    {
        int32_t * m_overflowFlags; // 0x000
        SMOPoly * m_faces; // 0x004
        C3Vector * m_vertexList; // 0x008
        uint16_t * m_indices; // 0x00C
    };

    struct C3Vector
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
    };

    struct C3Ray
    {
        C3Vector origin; // 0x000
        C3Vector dir; // 0x00C
    };

    struct C3Segment
    {
        C3Vector b; // 0x000
        C3Vector t; // 0x00C
    };

    struct BspQuery_Segment : BspQuery
    {
        float * m_hitT; // 0x010
        float m_origHitT; // 0x014
        C3Segment m_seg; // 0x018
        C3Ray m_ray; // 0x030
        float m_oosegMag; // 0x048
        float m_maxT; // 0x04C
        SMOMaterial * m_materials; // 0x050
        int32_t unused_0054; // 0x054
        uint16_t m_faceIgnoreFlags; // 0x058
        uint8_t unused_005A[2]; // 0x05A
    };

    struct BspQuery_SegmentLink : BspQuery
    {
        C3Ray m_ray; // 0x010
        C3Segment m_seg; // 0x028
        float m_oosegMag; // 0x040
        float m_interiorMaxT; // 0x044
        float m_groundMaxT; // 0x048
        float m_interiorT; // 0x04C
        float m_groundT; // 0x050
        int32_t m_interiorFace; // 0x054
        int32_t m_groundFace; // 0x058
        uint32_t m_faceIgnoreFlags; // 0x05C
    };

    struct BspQuery_Volume_CAaBox : BspQuery
    {
        const CAaBox * m_volume; // 0x010
        uint16_t m_faceIgnoreFlags; // 0x014
        uint8_t unused_0016[2]; // 0x016
    };

    struct BspQuery_Volume_CWFrustum : BspQuery
    {
        const CWFrustum * m_volume; // 0x010
        uint16_t m_faceIgnoreFlags; // 0x014
        uint8_t unused_0016[2]; // 0x016
    };

    struct C2Vector
    {
        float x; // 0x000
        float y; // 0x004
    };

    struct C2iVector
    {
        int32_t x; // 0x000
        int32_t y; // 0x004
    };

    struct C44Matrix
    {
        float a0; // 0x000
        float a1; // 0x004
        float a2; // 0x008
        float a3; // 0x00C
        float b0; // 0x010
        float b1; // 0x014
        float b2; // 0x018
        float b3; // 0x01C
        float c0; // 0x020
        float c1; // 0x024
        float c2; // 0x028
        float c3; // 0x02C
        float d0; // 0x030
        float d1; // 0x034
        float d2; // 0x038
        float d3; // 0x03C
    };

    struct C4Plane
    {
        C3Vector n; // 0x000
        float d; // 0x00C
    };

    struct C4Quaternion
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
        float w; // 0x00C
    };

    struct C4Vector
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
        float w; // 0x00C
    };

    struct CAaBox
    {
        C3Vector b; // 0x000
        C3Vector t; // 0x00C
    };

    struct CAaBsp
    {
        CAaBspNode * m_rootNode; // 0x000
        CAaBspNode * m_nodes; // 0x004
        uint16_t * m_nodeFaceIndices; // 0x008
        uint32_t m_nNodes; // 0x00C
        uint32_t m_nNodeFaceIndices; // 0x010
        uint16_t * m_faceVertexIndices; // 0x014
        uint32_t m_nFaceVertexIndices; // 0x018
        C3Vector * m_vertices; // 0x01C
        uint32_t m_nVertices; // 0x020
        uint32_t m_nodeSize; // 0x024
        uint32_t m_nodeNext; // 0x028
        uint32_t m_nodeFaceIndicesSize; // 0x02C
        uint32_t m_nodeFaceIndicesNext; // 0x030
        uint16_t * m_buildFaceIndices; // 0x034
        uint32_t m_buildFaceIndicesSize; // 0x038
        uint32_t m_buildFaceIndicesNext; // 0x03C
        uint32_t m_treeDepth; // 0x040
        uint32_t m_avgNodeFaces; // 0x044
        int32_t m_bFree; // 0x048
        CAaBox m_aaBox; // 0x04C
        int32_t unused_0064; // 0x064
    };

    struct CAaBspNodeDigest
    {
        const CAaBspNode * m_node; // 0x000
        uint8_t m_status; // 0x004
        uint8_t unused_0005[1]; // 0x005
        uint16_t m_nVertices; // 0x006
        C3Vector m_vertices[450]; // 0x008
        uint16_t m_vertexIndices[450]; // 0x1520
        uint16_t m_nFaces; // 0x18A4
        uint16_t m_faceVertexIndices[900]; // 0x18A6
        uint16_t m_faceFlags[300]; // 0x1FAE
        uint16_t m_faceIndices[300]; // 0x2206
        uint8_t unused_245E[2]; // 0x245E
    };

    struct CAaBspDigestCache
    {
        const CAaBspNode * m_nodes[1024]; // 0x000
        CAaBspNodeDigest m_digests[1024]; // 0x1000
    };

    struct CAaBspNode
    {
        uint16_t m_flags; // 0x000
        uint16_t m_negChild; // 0x002
        uint16_t m_posChild; // 0x004
        uint16_t m_nFaces; // 0x006
        uint32_t m_faceStart; // 0x008
        float m_planeDist; // 0x00C
    };

    struct CAaSphere
    {
        C3Vector c; // 0x000
        float r; // 0x00C
    };

    struct TSLink_CAsyncObject
    {
        TSLink_CAsyncObject * m_prevLink; // 0x000
        CAsyncObject * m_next; // 0x004
    };

    struct CAsyncObject
    {
        SFileImpl * m_file; // 0x000
        void * m_buffer; // 0x004
        uint32_t m_size; // 0x008
        void * m_userArg; // 0x00C
        void * m_userPostloadCallback; // 0x010
        void * m_userPostUnloadCallback; // 0x014
        CAsyncQueue * m_queue; // 0x018
        uint32_t m_queuedFrame; // 0x01C
        uint8_t m_priority; // 0x020
        int8_t m_isProcessed; // 0x021
        int8_t m_isRead; // 0x022
        int8_t m_isCurrent; // 0x023
        int8_t m_char24; // 0x024
        int8_t m_char25; // 0x025
        uint16_t m_padding; // 0x026
        TSLink_CAsyncObject m_link; // 0x028
    };

    struct TSBaseArray_CBarrier_Contact
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CBarrier_Contact * m_data; // 0x008
    };

    struct TSFixedArray_CBarrier_Contact : TSBaseArray_CBarrier_Contact
    {
    };

    struct TSGrowableArray_CBarrier_Contact : TSFixedArray_CBarrier_Contact
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CGxVertexPCT0T1
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxVertexPCT0T1 * m_data; // 0x008
    };

    struct TSFixedArray_CGxVertexPCT0T1 : TSBaseArray_CGxVertexPCT0T1
    {
    };

    struct TSGrowableArray_CGxVertexPCT0T1 : TSFixedArray_CGxVertexPCT0T1
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CMapChunk_ptr
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CMapChunk ** m_data; // 0x008
    };

    struct TSFixedArray_CMapChunk_ptr : TSBaseArray_CMapChunk_ptr
    {
    };

    struct TSGrowableArray_CMapChunk_ptr : TSFixedArray_CMapChunk_ptr
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CMapObjDefGroup_ptr
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CMapObjDefGroup ** m_data; // 0x008
    };

    struct TSFixedArray_CMapObjDefGroup_ptr : TSBaseArray_CMapObjDefGroup_ptr
    {
    };

    struct TSGrowableArray_CMapObjDefGroup_ptr : TSFixedArray_CMapObjDefGroup_ptr
    {
        uint32_t m_chunk; // 0x00C
    };

    struct CBarrier
    {
        int32_t m_mode; // 0x000
        TSGrowableArray_CGxVertexPCT0T1 m_verts; // 0x004
        TSGrowableArray_CBarrier_Contact m_contacts; // 0x014
        TSGrowableArray_CMapChunk_ptr m_chunks; // 0x024
        TSGrowableArray_CMapObjDefGroup_ptr m_groups; // 0x034
        C3Vector m_viewerPos; // 0x044
    };

    struct CRange
    {
        float m_l; // 0x000
        float m_h; // 0x004
    };

    struct CBoundingBox
    {
        CRange m_x; // 0x000
        CRange m_y; // 0x008
        CRange m_z; // 0x010
    };

    struct CFacet
    {
        C4Plane plane; // 0x000
        C3Vector v[3]; // 0x010
    };

    struct CFrustum
    {
        C4Plane planes[6]; // 0x000
        C3Vector corners[8]; // 0x060
        C3Vector lookPos; // 0x0C0
        C3Vector lookAt; // 0x0CC
        C3Vector lookUp; // 0x0D8
        float fovy; // 0x0E4
        float aspect; // 0x0E8
        float minz; // 0x0EC
        float maxz; // 0x0F0
    };

    struct CGxApiLight
    {
        C4Vector m_dir; // 0x000
        C3Vector m_ambColor; // 0x010
        C3Vector m_dirColor; // 0x01C
        C3Vector m_specColor; // 0x028
        float m_constantAttenuation; // 0x034
        float m_linearAttenuation; // 0x038
        float m_quadraticAttenuation; // 0x03C
        int32_t m_enable; // 0x040
        uint16_t m_flags; // 0x044
        uint16_t unk_0046; // 0x046
    };

    struct CGxStateBom
    {
        union { int32_t i[3]; uint32_t u[3]; float f[3]; void * p; } m_data; // 0x000
        int32_t m_filler; // 0x00C
    };

    struct CGxAppRenderState
    {
        CGxStateBom m_value; // 0x000
        uint32_t m_stackDepth; // 0x010
        int32_t m_dirty; // 0x014
    };

    struct CGxBatch
    {
        EGxPrim m_primType; // 0x000
        uint32_t m_start; // 0x004
        uint32_t m_count; // 0x008
        uint16_t m_minIndex; // 0x00C
        uint16_t m_maxIndex; // 0x00E
    };

    struct TSLink_CGxBuf
    {
        TSLink_CGxBuf * m_prevLink; // 0x000
        CGxBuf * m_next; // 0x004
    };

    struct TSLinkedNode_CGxBuf
    {
        TSLink_CGxBuf m_link; // 0x000
    };

    struct CGxBuf : TSLinkedNode_CGxBuf
    {
        CGxPool * m_pool; // 0x008
        uint32_t m_itemSize; // 0x00C
        uint32_t m_itemCount; // 0x010
        uint32_t m_size; // 0x014
        uint32_t m_index; // 0x018
        uint8_t m_hasData; // 0x01C
        uint8_t m_valid; // 0x01D
        uint8_t m_dirty; // 0x01E
        uint8_t unk_001F; // 0x01F
    };

    struct CGxCaps
    {
        int32_t m_numTmus; // 0x000
        int32_t m_pixelCenterOnEdge; // 0x004
        int32_t m_texelCenterOnEdge; // 0x008
        int32_t m_numStreams; // 0x00C
        int32_t m_streamOffset; // 0x010
        EGxColorFormat m_colorFormat; // 0x014
        int32_t unk_0018; // 0x018
        uint32_t m_maxIndex; // 0x01C
        int32_t m_generateMipMaps; // 0x020
        int32_t m_texFmt[13]; // 0x024
        int32_t m_texTarget[4]; // 0x058
        uint32_t m_texNonPow2; // 0x068
        uint32_t m_texMaxSize[4]; // 0x06C
        int32_t m_rttFormat[13]; // 0x07C
        uint32_t unk_00B0; // 0x0B0
        int32_t m_shaderTargets[6]; // 0x0B4
        uint32_t m_shaderConstants[6]; // 0x0CC
        int32_t m_texFilterTrilinear; // 0x0E4
        int32_t m_texFilterAnisotropic; // 0x0E8
        uint32_t m_maxTexAnisotropy; // 0x0EC
        int32_t m_depthBias; // 0x0F0
        int32_t m_colorWrite; // 0x0F4
        int32_t m_maxClipPlanes; // 0x0F8
        int32_t m_hwCursor; // 0x0FC
        int32_t m_occlusionQuery; // 0x100
        int32_t m_pointParameters; // 0x104
        float m_pointScaleMax; // 0x108
        int32_t m_pointSprite; // 0x10C
        uint32_t m_blendFactor; // 0x110
        uint32_t unused_0114[5]; // 0x114
        int32_t m_oglRtAlpha; // 0x128
        int32_t m_stereoAvailable; // 0x12C
        int32_t m_shaderAlphaRef; // 0x130
        int32_t unk_0134; // 0x134
        int32_t unk_0138; // 0x138
    };

    struct CGxDevice_TextureTarget
    {
        CGxTex * m_texture; // 0x000
        uint32_t m_plane; // 0x004
        void * m_apiSpecific; // 0x008
    };

    struct CGxFormat
    {
        uint32_t m_apiSpecificModeID; // 0x000
        bool m_hwTnL; // 0x004
        bool m_hwCursor; // 0x005
        int8_t m_fixLag; // 0x006
        int8_t m_window; // 0x007
        bool m_aspect; // 0x008
        uint8_t unused_0009[3]; // 0x009
        int32_t m_maximize; // 0x00C
        CGxFormat_Format m_depthFormat; // 0x010
        C2iVector m_size; // 0x014
        uint32_t m_backBufferCount; // 0x01C
        uint32_t m_multisampleCount; // 0x020
        float m_multisampleQuality; // 0x024
        CGxFormat_Format m_colorFormat; // 0x028
        uint32_t m_refreshRate; // 0x02C
        uint32_t m_vsync; // 0x030
        bool m_stereoEnabled; // 0x034
        uint8_t unused_0035[3]; // 0x035
        int32_t m_fixedFunction[6]; // 0x038
        C2iVector m_pos; // 0x050
    };

    struct CGxGammaRamp
    {
        uint16_t m_red[256]; // 0x000
        uint16_t m_green[256]; // 0x200
        uint16_t m_blue[256]; // 0x400
    };

    struct CGxMatrixStack
    {
        uint32_t m_level; // 0x000
        int8_t m_dirty; // 0x004
        uint8_t unused_0005[3]; // 0x005
        C44Matrix m_mtx[4]; // 0x008
        uint32_t m_flags[4]; // 0x108
    };

    struct CGxVertexAttrib
    {
        EGxVertexAttrib m_attrib; // 0x000
        uint32_t m_type; // 0x004
        uint32_t m_offset; // 0x008
        uint32_t m_bufSize; // 0x00C
    };

    struct CImVector
    {
        uint8_t b; // 0x000
        uint8_t g; // 0x001
        uint8_t r; // 0x002
        uint8_t a; // 0x003
    };

    struct CRect
    {
        float minY; // 0x000
        float minX; // 0x004
        float maxY; // 0x008
        float maxX; // 0x00C
    };

    struct TSBaseArray_unsignedchar
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned char * m_data; // 0x008
    };

    struct TSFixedArray_unsignedchar : TSBaseArray_unsignedchar
    {
    };

    struct TSGrowableArray_unsignedchar : TSFixedArray_unsignedchar
    {
        uint32_t m_chunk; // 0x00C
    };

    struct EmergencyMem
    {
        TSGrowableArray_unsignedchar m_data; // 0x000
        bool m_lock; // 0x010
        uint8_t unused_0011[3]; // 0x011
    };

    struct TSLink_CGxQuery
    {
        TSLink_CGxQuery * m_prevLink; // 0x000
        CGxQuery * m_next; // 0x004
    };

    struct TSList_CGxQuery_TSGetExplicitLink_CGxQuery
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxQuery m_terminator; // 0x004
    };

    struct TSExplicitList_CGxQuery_8 : TSList_CGxQuery_TSGetExplicitLink_CGxQuery
    {
    };

    struct TSLink_CGxTex
    {
        TSLink_CGxTex * m_prevLink; // 0x000
        CGxTex * m_next; // 0x004
    };

    struct TSList_CGxTex_TSGetExplicitLink_CGxTex
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxTex m_terminator; // 0x004
    };

    struct TSExplicitList_CGxTex_64 : TSList_CGxTex_TSGetExplicitLink_CGxTex
    {
    };

    struct TSBaseArray_CGxAppRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxAppRenderState * m_data; // 0x008
    };

    struct TSFixedArray_CGxAppRenderState : TSBaseArray_CGxAppRenderState
    {
    };

    struct TSBaseArray_CGxStateBom
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxStateBom * m_data; // 0x008
    };

    struct TSFixedArray_CGxStateBom : TSBaseArray_CGxStateBom
    {
    };

    struct TSBaseArray_C2Vector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        C2Vector * m_data; // 0x008
    };

    struct TSFixedArray_C2Vector : TSBaseArray_C2Vector
    {
    };

    struct TSGrowableArray_C2Vector : TSFixedArray_C2Vector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_C3Vector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        C3Vector * m_data; // 0x008
    };

    struct TSFixedArray_C3Vector : TSBaseArray_C3Vector
    {
    };

    struct TSGrowableArray_C3Vector : TSFixedArray_C3Vector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CGxPushedRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxPushedRenderState * m_data; // 0x008
    };

    struct TSFixedArray_CGxPushedRenderState : TSBaseArray_CGxPushedRenderState
    {
    };

    struct TSGrowableArray_CGxPushedRenderState : TSFixedArray_CGxPushedRenderState
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CImVector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CImVector * m_data; // 0x008
    };

    struct TSFixedArray_CImVector : TSBaseArray_CImVector
    {
    };

    struct TSGrowableArray_CImVector : TSFixedArray_CImVector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_EGxRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        EGxRenderState * m_data; // 0x008
    };

    struct TSFixedArray_EGxRenderState : TSBaseArray_EGxRenderState
    {
    };

    struct TSGrowableArray_EGxRenderState : TSFixedArray_EGxRenderState
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_unsignedint
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned int * m_data; // 0x008
    };

    struct TSFixedArray_unsignedint : TSBaseArray_unsignedint
    {
    };

    struct TSGrowableArray_unsignedint : TSFixedArray_unsignedint
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_unsignedshort
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned short * m_data; // 0x008
    };

    struct TSFixedArray_unsignedshort : TSBaseArray_unsignedshort
    {
    };

    struct TSGrowableArray_unsignedshort : TSFixedArray_unsignedshort
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSLink_CGxShader
    {
        TSLink_CGxShader * m_prevLink; // 0x000
        CGxShader * m_next; // 0x004
    };

    struct TSList_CGxShader_TSGetExplicitLink_CGxShader
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxShader m_terminator; // 0x004
    };

    struct TSExplicitList_CGxShader_572662307 : TSList_CGxShader_TSGetExplicitLink_CGxShader
    {
    };

    struct TSBaseArray_TSExplicitList_CGxShader
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        TSExplicitList_CGxShader_572662307 * m_data; // 0x008
    };

    struct TSFixedArray_TSExplicitList_CGxShader : TSBaseArray_TSExplicitList_CGxShader
    {
    };

    struct TSGrowableArray_TSExplicitList_CGxShader : TSFixedArray_TSExplicitList_CGxShader
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSHashTable_CGxShader_HASHKEY_STRI
    {
        void* const* vftable; // 0x000
        TSExplicitList_CGxShader_572662307 m_fulllist; // 0x004
        uint32_t m_fullnessIndicator; // 0x010
        TSGrowableArray_TSExplicitList_CGxShader m_slotlistarray; // 0x014
        uint32_t m_slotmask; // 0x024
    };

    struct TSList_CGxBuf_TSGetLink_CGxBuf
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxBuf m_terminator; // 0x004
    };

    struct TSLink_CGxPool
    {
        TSLink_CGxPool * m_prevLink; // 0x000
        CGxPool * m_next; // 0x004
    };

    struct TSList_CGxPool_TSGetLink_CGxPool
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxPool m_terminator; // 0x004
    };

    struct CGxDevice
    {
        void* const* vftable; // 0x000
        TSGrowableArray_CGxPushedRenderState m_pushedStates; // 0x004
        TSGrowableArray_unsignedint m_stackOffsets; // 0x014
        TSGrowableArray_EGxRenderState m_dirtyStates; // 0x024
        EGxPrim m_primType; // 0x034
        int32_t m_indexLocked; // 0x038
        int32_t m_vertexLocked; // 0x03C
        int32_t m_inBeginEnd; // 0x040
        C3Vector m_primVertex; // 0x044
        C2Vector m_primTexCoord[8]; // 0x050
        C3Vector m_primNormal; // 0x090
        CImVector m_primColor; // 0x09C
        TSGrowableArray_C3Vector m_primVertexArray; // 0x0A0
        TSGrowableArray_C2Vector m_primTexCoordArray[8]; // 0x0B0
        TSGrowableArray_C3Vector m_primNormalArray; // 0x130
        TSGrowableArray_CImVector m_primColorArray; // 0x140
        TSGrowableArray_unsignedshort m_primIndexArray; // 0x150
        uint32_t m_primMask; // 0x160
        CRect m_defWindowRect; // 0x164
        CRect m_curWindowRect; // 0x174
        uint8_t m_deviceRestoredCallbacks[0x10];
        uint8_t m_textureRecreationCallbacks[0x10];
        uint8_t m_stereoChangedCallbacks[0x10];
        EGxApi m_api; // 0x1B4
        uint32_t m_cpuFeatures; // 0x1B8
        CGxFormat m_format; // 0x1BC
        CGxCaps m_caps; // 0x214
        uint32_t m_baseMipLevel; // 0x350
        CGxGammaRamp m_gammaRamp; // 0x354
        CGxGammaRamp m_systemGammaRamp; // 0x954
        void* m_windowProc; // 0xF54
        int32_t m_context; // 0xF58
        int32_t m_intF5C; // 0xF5C
        int32_t m_windowVisible; // 0xF60
        int32_t m_windowFocus; // 0xF64
        int32_t m_frameCount; // 0xF68
        int32_t m_viewportDirty; // 0xF6C
        CBoundingBox m_viewport; // 0xF70
        C44Matrix m_projection; // 0xF88
        C44Matrix m_projNative; // 0xFC8
        CGxMatrixStack m_xforms[11]; // 0x1008
        CGxMatrixStack m_texGen[8]; // 0x1C10
        uint32_t m_clipPlaneMask; // 0x24D0
        C4Plane m_clipPlane[6]; // 0x24D4
        int32_t m_scissorRectDirty; // 0x2534
        CRect m_scissorRect; // 0x2538
        CGxApiLight m_lights[4]; // 0x2548
        TSHashTable_CGxShader_HASHKEY_STRI m_shaderList[6]; // 0x2668
        uint32_t m_appMasterEnables; // 0x2758
        uint32_t m_hwMasterEnables; // 0x275C
        TSList_CGxPool_TSGetLink_CGxPool m_poolList; // 0x2760
        TSList_CGxBuf_TSGetLink_CGxBuf m_bufList; // 0x276C
        CGxBuf * m_bufLocked[2]; // 0x2778
        CGxPool * m_vertexPool; // 0x2780
        CGxPool * m_indexPool; // 0x2784
        CGxBuf * m_streamBufs[2]; // 0x2788
        CGxVertexAttrib m_primVertexFormatAttrib[14]; // 0x2790
        CGxBuf * m_primVertexFormatBuf[14]; // 0x2870
        uint32_t m_primVertexMask; // 0x28A8
        uint32_t m_primVertexDirty; // 0x28AC
        EGxVertexBufferFormat m_primVertexFormat; // 0x28B0
        CGxBuf * m_primVertexBuf; // 0x28B4
        uint32_t m_primVertexSize; // 0x28B8
        CGxBuf * m_primIndexBuf; // 0x28BC
        int32_t m_primIndexDirty; // 0x28C0
        EmergencyMem m_emergencyMem[2]; // 0x28C4
        TSFixedArray_CGxAppRenderState m_appRenderStates; // 0x28EC
        TSFixedArray_CGxStateBom m_hwRenderStates; // 0x28F8
        TSExplicitList_CGxTex_64 m_textures; // 0x2904
        CGxDevice_TextureTarget m_textureTarget[2]; // 0x2910
        TSExplicitList_CGxQuery_8 m_queryList; // 0x2928
        int32_t m_scrShotClick; // 0x2934
        uint32_t m_scrShotWidth; // 0x2938
        uint32_t m_scrShotHeight; // 0x293C
        TSGrowableArray_CImVector m_scrShotPixels; // 0x2940
        int32_t m_cursorVisible; // 0x2950
        int32_t m_hwCursor; // 0x2954
        uint32_t m_cursorHotspotX; // 0x2958
        uint32_t m_cursorHotspotY; // 0x295C
        uint32_t m_cursor[1024]; // 0x2960
        CGxTex * m_cursorTexture; // 0x3960
        float m_cursorDepth; // 0x3964
    };

    struct CGxTexFlags
    {
        uint32_t m_filter : 3; // 0x000
        uint32_t m_wrapU : 1;
        uint32_t m_wrapV : 1;
        uint32_t m_forceMipTracking : 1;
        uint32_t m_generateMipMaps : 1;
        uint32_t m_renderTarget : 1;
        uint32_t m_bit8 : 1; // 0x001
        uint32_t m_maxAnisotropy : 5;
        uint32_t m_bit14 : 1;
        uint32_t m_bit15 : 1;
        uint32_t m_unk16 : 15; // 0x002
        uint32_t m_bit31 : 1; // 0x003
    };

    struct CiRect
    {
        int32_t minY; // 0x000
        int32_t minX; // 0x004
        int32_t maxY; // 0x008
        int32_t maxX; // 0x00C
    };

    struct CGxTex
    {
        CiRect m_updateRect; // 0x000
        int16_t m_updatePlaneMin; // 0x010
        int16_t m_updatePlaneMax; // 0x012
        uint32_t m_width; // 0x014
        uint32_t m_height; // 0x018
        uint32_t m_depth; // 0x01C
        EGxTexTarget m_target; // 0x020
        EGxTexFormat m_format; // 0x024
        EGxTexFormat m_dataFormat; // 0x028
        CGxTexFlags m_flags; // 0x02C
        void * m_userArg; // 0x030
        void* m_userFunc; // 0x034
        void * m_apiSpecificData; // 0x038
        void * m_apiSpecificData2; // 0x03C
        TSLink_CGxTex m_link; // 0x040
        TSLink_CGxTex m_link2; // 0x048
        uint32_t m_lastUsedFrame; // 0x050
        uint32_t unused_0054; // 0x054
        int8_t m_char58; // 0x058
        int8_t m_char59; // 0x059
        int8_t m_needsUpdate; // 0x05A
        int8_t m_needsCreation; // 0x05B
        int8_t m_needsFlagUpdate; // 0x05C
        int8_t m_char5D; // 0x05D
        uint16_t m_pad; // 0x05E
    };

    struct CGxVertexPNC
    {
        C3Vector m_position; // 0x000
        C3Vector m_normal; // 0x00C
        CImVector m_color; // 0x018
    };

    struct CGxVertexPNC2T2
    {
        C3Vector m_position; // 0x000
        C3Vector m_normal; // 0x00C
        CImVector m_color[2]; // 0x018
        C2Vector m_texture[2]; // 0x020
    };

    struct CGxVertexPNCT
    {
        C3Vector m_position; // 0x000
        C3Vector m_normal; // 0x00C
        CImVector m_color; // 0x018
        C2Vector m_texture; // 0x01C
    };

    struct CHandleObject
    {
        void* const* vftable; // 0x000
        int32_t m_refcount; // 0x004
    };

    struct CM2Light
    {
        CM2Scene * m_scene; // 0x000
        uint32_t m_stamp; // 0x004
        M2LIGHTTYPE m_type; // 0x008
        C3Vector m_pos; // 0x00C
        C3Vector m_viewPos; // 0x018
        C3Vector m_dir; // 0x024
        C3Vector m_ambColor; // 0x030
        C3Vector m_dirColor; // 0x03C
        C3Vector m_specColor; // 0x048
        float m_constantAttenuation; // 0x054
        float m_linearAttenuation; // 0x058
        float m_quadraticAttenuation; // 0x05C
        uint32_t m_visible; // 0x060
        CM2Light ** m_lightPrev; // 0x064
        CM2Light * m_lightNext; // 0x068
    };

    struct CM2Lighting
    {
        CM2Scene * m_scene; // 0x000
        CAaSphere m_sphere4; // 0x004
        uint32_t m_flags; // 0x014
        C3Vector m_vector18; // 0x018
        C3Vector m_vector24; // 0x024
        C3Vector m_vector30; // 0x030
        C3Vector m_vector3C; // 0x03C
        C3Vector m_vector48; // 0x048
        C3Vector m_sunAmbient; // 0x054
        C3Vector m_sunDiffuse; // 0x060
        C3Vector m_sunSpecular; // 0x06C
        C3Vector m_sunDir; // 0x078
        CM2Light * m_lights[4]; // 0x084
        float m_lightDist[4]; // 0x094
        uint32_t m_lightCount; // 0x0A4
        float m_fogStart; // 0x0A8
        float m_fogEnd; // 0x0AC
        float m_fogScale; // 0x0B0
        float m_fogDensity; // 0x0B4
        C3Vector m_fogColor; // 0x0B8
        C4Plane m_liquidPlane; // 0x0C4
    };

    struct TSLink_CMapAreaLow
    {
        TSLink_CMapAreaLow * m_prevLink; // 0x000
        CMapAreaLow * m_next; // 0x004
    };

    struct CMapAreaLow
    {
        uint32_t m_objectIndex; // 0x000
        CAaBox m_bbox; // 0x004
        CAaSphere m_sphere; // 0x01C
        C3Vector m_topLeft; // 0x02C
        C2iVector m_index; // 0x038
        uint32_t m_indexCount; // 0x040
        int16_t * m_heights; // 0x044
        uint16_t * m_holes; // 0x048
        TSLink_CMapAreaLow m_horizonLink; // 0x04C
        FVBBList_Block * m_block; // 0x054
        uint32_t m_flags; // 0x058
    };

    struct TSLink_CMapBaseObjLink
    {
        TSLink_CMapBaseObjLink * m_prevLink; // 0x000
        CMapBaseObjLink * m_next; // 0x004
    };

    struct TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapBaseObjLink m_terminator; // 0x004
    };

    struct TSExplicitList_CMapBaseObjLink_20 : TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink
    {
    };

    struct TSLink_CMapBaseObj
    {
        TSLink_CMapBaseObj * m_prevLink; // 0x000
        CMapBaseObj * m_next; // 0x004
    };

    struct CMapBaseObj
    {
        void* const* vftable; // 0x000
        int32_t m_objectIndex; // 0x004
        uint16_t m_type; // 0x008
        uint16_t m_refCount; // 0x00A
        MapObjFlag m_flags; // 0x00C
        TSLink_CMapBaseObj m_lameAssLink; // 0x010
        TSExplicitList_CMapBaseObjLink_20 m_parentLinkList; // 0x018
    };

    struct CMapBaseObjLink
    {
        uint32_t m_objectIndex; // 0x000
        CMapBaseObj * m_owner; // 0x004
        CMapBaseObj * m_ref; // 0x008
        TSLink_CMapBaseObjLink m_refLink; // 0x00C
        TSLink_CMapBaseObjLink m_ownerLink; // 0x014
    };

    struct CMapStaticEntity : CMapBaseObj
    {
        uint8_t m_fadeLevel; // 0x024
        uint8_t m_culled; // 0x025
        uint8_t unused_0026; // 0x026
        uint8_t unused_0027; // 0x027
        uint8_t m_shadowStamps[3]; // 0x028
        uint8_t unused_002B; // 0x02B
        int32_t m_unkCounter; // 0x02C
        float m_distanceToCamera; // 0x030
        CM2Model * m_model; // 0x034
        CAaSphere m_sphere; // 0x038
        CAaBox m_bbox; // 0x048
        C3Vector m_vec2; // 0x060
        C3Vector m_position; // 0x06C
        float m_scale; // 0x078
        uint32_t m_staticFlags; // 0x07C
        float m_liquidHeight; // 0x080
        CImVector m_m2AmbientColor; // 0x084
        CImVector m_m2DiffuseColor; // 0x088
        float m_diffuseLightScale; // 0x08C
    };

    struct SESound
    {
        SESoundInternal * m_internal; // 0x000
    };

    struct TSLink_SE2SoundKitObject
    {
        TSLink_SE2SoundKitObject * m_prevLink; // 0x000
        SE2SoundKitObject * m_next; // 0x004
    };

    struct SE2SoundKitObject
    {
        TSLink_SE2SoundKitObject m_link; // 0x000
        SESound m_sound; // 0x008
        uint32_t m_advancedId; // 0x00C
        uint32_t unused_0010; // 0x010
    };

    struct HASHKEY_DWORD
    {
        uint32_t m_key; // 0x000
    };

    struct TSLink_CMapDoodadDef
    {
        TSLink_CMapDoodadDef * m_prevLink; // 0x000
        CMapDoodadDef * m_next; // 0x004
    };

    struct TSHashObject_CMapDoodadDef_HASHKEY_DWORD
    {
        uint32_t m_hashval; // 0x000
        TSLink_CMapDoodadDef m_linktoslot; // 0x004
        TSLink_CMapDoodadDef m_linktofull; // 0x00C
        HASHKEY_DWORD m_key; // 0x014
    };

    struct WOWGUID
    {
        uint64_t m_guid; // 0x000
    };

    struct CMapDoodadDef : CMapStaticEntity, TSHashObject_CMapDoodadDef_HASHKEY_DWORD
    {
        TSLink_CMapDoodadDef m_doodadDefLink; // 0x0A8
        int32_t m_cullPassStamp; // 0x0B0
        int32_t unused_00B4; // 0x0B4
        WOWGUID m_collisionGuid; // 0x0B8
        CAaBox m_bboxDoodadDef; // 0x0C0
        C44Matrix m_mat; // 0x0D8
        C44Matrix m_identity; // 0x118
        SE2SoundKitObject m_soundKitObject; // 0x158
        uint16_t m_doodadSet; // 0x16C
        uint8_t unused_016E[2]; // 0x16E
    };

    struct CMapLight : CMapBaseObj
    {
        C3Vector m_position; // 0x024
        CAaBox m_bbox; // 0x030
        CAaSphere m_sphere; // 0x048
        CM2Light m_light; // 0x058
        float unused_00C4; // 0x0C4
        float m_radius; // 0x0C8
        float unk_00CC; // 0x0CC
        uint8_t unused_00D0; // 0x0D0
        uint8_t unk_00D1; // 0x0D1
        uint8_t unused_00D2; // 0x0D2
        uint8_t unused_00D3; // 0x0D3
    };

    struct CMapObjIndex
    {
        int32_t m_objectIndex; // 0x000
    };

    struct TSLink_CMapObjGroup
    {
        TSLink_CMapObjGroup * m_prevLink; // 0x000
        CMapObjGroup * m_next; // 0x004
    };

    struct TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObjGroup m_terminator; // 0x004
    };

    struct TSExplicitList_CMapObjGroup_436 : TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup
    {
    };

    struct HASHKEY_NONE
    {
        uint8_t _pad_0[0x1];
    };

    struct TSLink_CMapObj
    {
        TSLink_CMapObj * m_prevLink; // 0x000
        CMapObj * m_next; // 0x004
    };

    struct TSHashObject_CMapObj_HASHKEY_NONE
    {
        uint32_t m_hashval; // 0x000
        TSLink_CMapObj m_linktoslot; // 0x004
        TSLink_CMapObj m_linktofull; // 0x00C
        HASHKEY_NONE m_key; // 0x014
        uint8_t _pad_15[0x3];
    };

    struct CMapObj : CMapObjIndex, TSHashObject_CMapObj_HASHKEY_NONE
    {
        char m_wmoName[260]; // 0x01C
        SMOHeader * m_header; // 0x120
        char * m_textureNameList; // 0x124
        char * m_groupNameList; // 0x128
        char * m_skybox; // 0x12C
        SMOGroupInfo * m_groupInfo; // 0x130
        C3Vector * m_portalVertexList; // 0x134
        SMOPortal * m_portalList; // 0x138
        SMOPortalRef * m_portalRefList; // 0x13C
        C3Vector * m_visBlockVertList; // 0x140
        SMOVisibleBlock * m_visBlockList; // 0x144
        SMOLight * m_lightList; // 0x148
        SMODoodadSet * m_doodadSetList; // 0x14C
        char * m_doodadNameList; // 0x150
        SMODoodadDef * m_doodadDefList; // 0x154
        SMOFog * m_fogList; // 0x158
        C4Plane * m_convexVolumePlanes; // 0x15C
        SMOMaterial * m_materialList; // 0x160
        int32_t m_texturesSize; // 0x164
        int32_t m_groupNameSize; // 0x168
        int32_t m_groupInfoCount; // 0x16C
        int32_t m_planeVertCount; // 0x170
        int32_t m_portalsCount; // 0x174
        int32_t m_portalRefCount; // 0x178
        int32_t m_visBlockVertCount; // 0x17C
        int32_t m_visBlockCount; // 0x180
        int32_t m_ligtsCount; // 0x184
        uint32_t m_doodadSetCount; // 0x188
        int32_t m_doodadNameSize; // 0x18C
        int32_t m_doodadDefCount; // 0x190
        int32_t m_fogsCount; // 0x194
        int32_t m_convexVolumePlaneCount; // 0x198
        int32_t m_materialsCount; // 0x19C
        CImVector m_argbColor; // 0x1A0
        int32_t unused_01A4; // 0x1A4
        CAaBox m_bbox; // 0x1A8
        float m_distToCamera; // 0x1C0
        TSLink_CMapObj m_asyncLoadLink; // 0x1C4
        void * m_pWmoData; // 0x1CC
        int32_t m_wmoFileSize; // 0x1D0
        int32_t m_refCount; // 0x1D4
        float m_flushTimer; // 0x1D8
        CAsyncObject * m_asyncObject; // 0x1DC
        int32_t m_isGroupLoaded; // 0x1E0
        uint16_t m_interiorGroupCount; // 0x1E4
        uint8_t unused_01E6[2]; // 0x1E6
        TSExplicitList_CMapObjGroup_436 m_mapObjGroupList; // 0x1E8
        int32_t m_mapObjGroupCount; // 0x1F4
        CMapObjGroup * m_mapObjGroupArray[512]; // 0x1F8
    };

    struct TSCGrowableArray_CMapObjDefGroup_ptr_4
    {
        union { CMapObjDefGroup * m_inline[4]; TSGrowableArray_CMapObjDefGroup_ptr m_dynamic; } ; // 0x000
        uint32_t m_count; // 0x010
    };

    struct TSExplicitList_CMapBaseObjLink_12 : TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink
    {
    };

    struct TSBaseArray_CMapLight_ptr
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CMapLight ** m_data; // 0x008
    };

    struct TSFixedArray_CMapLight_ptr : TSBaseArray_CMapLight_ptr
    {
    };

    struct TSGrowableArray_CMapLight_ptr : TSFixedArray_CMapLight_ptr
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSLink_CMapObjDef
    {
        TSLink_CMapObjDef * m_prevLink; // 0x000
        CMapObjDef * m_next; // 0x004
    };

    struct TSHashObject_CMapObjDef_HASHKEY_NONE
    {
        uint32_t m_hashval; // 0x000
        TSLink_CMapObjDef m_linktoslot; // 0x004
        TSLink_CMapObjDef m_linktofull; // 0x00C
        uint8_t m_key[0x4];
    };

    struct CMapObjDef : CMapBaseObj, TSHashObject_CMapObjDef_HASHKEY_NONE
    {
        C3Vector m_position; // 0x03C
        CAaBox m_bbox; // 0x048
        CAaSphere m_sphere; // 0x060
        C44Matrix m_mat; // 0x070
        C44Matrix m_invMat; // 0x0B0
        int32_t m_nameId; // 0x0F0
        CMapObj * m_owner; // 0x0F4
        int32_t unused_00F8; // 0x0F8
        uint32_t m_unkFlags; // 0x0FC
        int32_t m_doodadSet; // 0x100
        int32_t m_nameSet; // 0x104
        int32_t unused_0108; // 0x108
        TSLink_CMapObjDef m_horizonLink; // 0x10C
        TSExplicitList_CMapBaseObjLink_12 m_mapObjDefGroupLinkList; // 0x114
        TSCGrowableArray_CMapObjDefGroup_ptr_4 m_defGroups; // 0x120
        TSGrowableArray_CMapLight_ptr m_lightsArray; // 0x134
        uint32_t m_argbColor; // 0x144
        WOWGUID m_objectGuid; // 0x148
        uint16_t m_doodadSetOverrides[3]; // 0x150
        uint8_t unused_0156[2]; // 0x156
    };

    struct TSLink_CWFrustum
    {
        TSLink_CWFrustum * m_prevLink; // 0x000
        CWFrustum * m_next; // 0x004
    };

    struct TSList_CWFrustum_TSGetExplicitLink_CWFrustum
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CWFrustum m_terminator; // 0x004
    };

    struct TSExplicitList_CWFrustum_244 : TSList_CWFrustum_TSGetExplicitLink_CWFrustum
    {
    };

    struct TSLink_CMapObjDefGroup
    {
        TSLink_CMapObjDefGroup * m_prevLink; // 0x000
        CMapObjDefGroup * m_next; // 0x004
    };

    struct CMapObjDefGroup : CMapBaseObj
    {
        CAaBox m_bbox; // 0x024
        CAaSphere m_sphere; // 0x03C
        float m_distanceToCamera; // 0x04C
        uint32_t m_groupNum; // 0x050
        uint32_t m_unkFlags; // 0x054
        int32_t unused_0058; // 0x058
        uint32_t m_ambientColor; // 0x05C
        const char * m_subzoneName; // 0x060
        int32_t unused_0064; // 0x064
        Liquid::CInstance * m_liquidInstance; // 0x068
        TSExplicitList_CWFrustum_244 m_frustumList; // 0x06C
        TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink m_doodadDefLinkList; // 0x078
        TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink m_entityLinkList; // 0x084
        TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink m_lightLinkList; // 0x090
        TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink m_unkLinkList; // 0x09C
        TSLink_CMapObjDefGroup m_sortEntryLink; // 0x0A8
        TSLink_CMapObjDefGroup m_sortTableLink; // 0x0B0
        TSLink_CMapObjDefGroup m_liquidLink; // 0x0B8
    };

    struct TSLink_CMapObjOccluder
    {
        TSLink_CMapObjOccluder * m_prevLink; // 0x000
        CMapObjOccluder * m_next; // 0x004
    };

    struct TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObjOccluder m_terminator; // 0x004
    };

    struct TSExplicitList_CMapObjOccluder_28 : TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder
    {
    };

    struct CMapObjGroup
    {
        int32_t m_objectIndex; // 0x000
        VBBList_Block * m_vertsBlock; // 0x004
        VBBList_Block * m_transparencyVertsBlock; // 0x008
        VBBList_Block * m_indicesBlock; // 0x00C
        VBBList_Block * m_liquidVertsBlock; // 0x010
        VBBList_Block * m_liquidIndicesBlock; // 0x014
        float m_timer; // 0x018
        CMapObjGroup_VertArray * m_liquidVertArray; // 0x01C
        CGxBatch m_liquidBatch; // 0x020
        int32_t m_flags; // 0x030
        CAaBox m_bbox; // 0x034
        float m_distToCamera; // 0x04C
        int32_t m_portalStart; // 0x050
        int32_t m_portalCount; // 0x054
        uint8_t m_fogs[4]; // 0x058
        uint16_t m_transparencyBatchesCount; // 0x05C
        uint16_t m_intBatchCount; // 0x05E
        uint16_t m_extBatchCount; // 0x060
        uint8_t unused_0062[2]; // 0x062
        CAaBsp m_cAaBspNodePtr1; // 0x064
        int32_t m_unkFlags; // 0x0CC
        int32_t unused_00D0; // 0x0D0
        int32_t m_minimapTag; // 0x0D4
        char * m_groupName; // 0x0D8
        SMOPoly * m_polyList; // 0x0DC
        uint16_t * m_indices; // 0x0E0
        uint16_t * m_stripIndices; // 0x0E4
        C3Vector * m_vertexList; // 0x0E8
        C3Vector * m_normalList; // 0x0EC
        C2Vector * m_textureVertexList; // 0x0F0
        C2Vector * m_textureVertexList2; // 0x0F4
        SMOBatch * m_batchList; // 0x0F8
        uint8_t * m_stripBatches; // 0x0FC
        uint16_t * m_lightRefList; // 0x100
        uint16_t * m_doodadRefList; // 0x104
        CImVector * m_colorVertexList; // 0x108
        CImVector * m_colorVertexListExtra; // 0x10C
        int32_t m_liquidVBRefCount; // 0x110
        C2iVector m_liquidVerts; // 0x114
        C2iVector m_liquidTiles; // 0x11C
        C3Vector m_liquidCorner; // 0x124
        uint16_t m_liquidMaterialId; // 0x130
        uint8_t unused_0132[2]; // 0x132
        SMOLiquidVert * m_liquidVertexList; // 0x134
        SMOLTile * m_liquidTileList; // 0x138
        float m_liquidHeight; // 0x13C
        float m_liquidMaxHeight; // 0x140
        int32_t m_liquidType; // 0x144
        int32_t m_numSharedTiles; // 0x148
        int32_t unused_014C; // 0x14C
        int32_t m_polyListSize; // 0x150
        int32_t m_indicesCount; // 0x154
        int32_t m_stripIndexCount; // 0x158
        int32_t m_vertexListCount; // 0x15C
        int32_t m_normalListCount; // 0x160
        int32_t m_textureVertexListCount; // 0x164
        int32_t m_textureVertexList2Count; // 0x168
        int32_t m_batchListCount; // 0x16C
        int32_t m_lightRefListCount; // 0x170
        int32_t m_doodadRefListCount; // 0x174
        int32_t m_colorVertexListSize; // 0x178
        int32_t m_colorVertexListExtraSize; // 0x17C
        int32_t m_wmoGroupId; // 0x180
        void * m_filePtr; // 0x184
        int32_t m_fileSize; // 0x188
        CMapObj * m_parent; // 0x18C
        float unused_0190; // 0x190
        CAsyncObject * m_asyncObjPtr; // 0x194
        uint32_t m_unkLoadedFlag; // 0x198
        uint32_t m_indexMin; // 0x19C
        uint32_t m_indexMax; // 0x1A0
        uint16_t m_vertexMin; // 0x1A4
        uint16_t m_vertexMax; // 0x1A6
        TSExplicitList_CMapObjOccluder_28 m_occluderList; // 0x1A8
        TSLink_CMapObjGroup m_asyncLoadLink; // 0x1B4
    };

    struct TSLink_CMapObjGroup_VertArray
    {
        TSLink_CMapObjGroup_VertArray * m_prevLink; // 0x000
        CMapObjGroup_VertArray * m_next; // 0x004
    };

    struct CMapObjGroup_VertArray
    {
        TSLink_CMapObjGroup_VertArray m_link; // 0x000
        TSFixedArray_C3Vector m_verts; // 0x008
    };

    struct CMapObjOccluder
    {
        uint32_t m_memHandle; // 0x000
        C3Vector m_start; // 0x004
        C3Vector m_end; // 0x010
        TSLink_CMapObjOccluder m_link; // 0x01C
    };

    struct HASHKEY_STR
    {
        char * m_str; // 0x000
    };

    struct HASHKEY_STRI : HASHKEY_STR
    {
    };

    struct TSLink_CShaderEffect
    {
        TSLink_CShaderEffect * m_prevLink; // 0x000
        CShaderEffect * m_next; // 0x004
    };

    struct TSHashObject_CShaderEffect_HASHKEY_STRI
    {
        uint32_t m_hashval; // 0x000
        TSLink_CShaderEffect m_linktoslot; // 0x004
        TSLink_CShaderEffect m_linktofull; // 0x00C
        HASHKEY_STRI m_key; // 0x014
    };

    struct CShaderEffect : TSHashObject_CShaderEffect_HASHKEY_STRI
    {
        uint32_t m_fixedFuncPassCount; // 0x018
        EGxTexOp m_colorOps[2]; // 0x01C
        EGxTexOp m_alphaOps[2]; // 0x024
        CGxShader * m_vertexShaders[90]; // 0x02C
        CGxShader * m_pixelShaders[16]; // 0x194
    };

    struct TSLink_CChunkLiquid
    {
        TSLink_CChunkLiquid * m_prevLink; // 0x000
        CChunkLiquid * m_next; // 0x004
    };

    struct TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CChunkLiquid m_terminator; // 0x004
    };

    struct TSLink_CMapChunk
    {
        TSLink_CMapChunk * m_prevLink; // 0x000
        CMapChunk * m_next; // 0x004
    };

    struct TSList_CMapChunk_TSGetExplicitLink_CMapChunk
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapChunk m_terminator; // 0x004
    };

    struct TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapDoodadDef m_terminator; // 0x004
    };

    struct TSLink_CMapEntity
    {
        TSLink_CMapEntity * m_prevLink; // 0x000
        CMapEntity * m_next; // 0x004
    };

    struct TSList_CMapEntity_TSGetExplicitLink_CMapEntity
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapEntity m_terminator; // 0x004
    };

    struct TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObjDefGroup m_terminator; // 0x004
    };

    struct TSLink_CWorldAntiOccluder
    {
        TSLink_CWorldAntiOccluder * m_prevLink; // 0x000
        CWorldAntiOccluder * m_next; // 0x004
    };

    struct TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CWorldAntiOccluder m_terminator; // 0x004
    };

    struct TSLink_CWorldOccluder
    {
        TSLink_CWorldOccluder * m_prevLink; // 0x000
        CWorldOccluder * m_next; // 0x004
    };

    struct TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CWorldOccluder m_terminator; // 0x004
    };

    struct TSLink_void
    {
        TSLink_void * m_prevLink; // 0x000
        void * m_next; // 0x004
    };

    struct TSList_void_TSGetLink_void
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_void m_terminator; // 0x004
    };

    struct CSortEntry
    {
        TSList_CMapChunk_TSGetExplicitLink_CMapChunk m_mapChunkList; // 0x000
        TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup m_exteriorGroupList; // 0x00C
        TSList_CMapEntity_TSGetExplicitLink_CMapEntity m_entityList; // 0x018
        TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef m_doodadDefList; // 0x024
        TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid m_liquidList; // 0x030
        TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder m_occluderList; // 0x03C
        TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder m_antiOccluderList; // 0x048
        TSList_CMapChunk_TSGetExplicitLink_CMapChunk m_holedChunkList; // 0x054
        TSList_void_TSGetLink_void m_unkList9; // 0x060
    };

    struct TSLink_CMapRenderChunk
    {
        TSLink_CMapRenderChunk * m_prevLink; // 0x000
        CMapRenderChunk * m_next; // 0x004
    };

    struct TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapRenderChunk m_terminator; // 0x004
    };

    struct TSExplicitList_CMapRenderChunk_0 : TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk
    {
    };

    struct TSLink_CDetailDoodadInst
    {
        TSLink_CDetailDoodadInst * m_prevLink; // 0x000
        CDetailDoodadInst * m_next; // 0x004
    };

    struct TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CDetailDoodadInst m_terminator; // 0x004
    };

    struct TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapAreaLow m_terminator; // 0x004
    };

    struct TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObjDef m_terminator; // 0x004
    };

    struct CSortTable
    {
        CSortEntry m_table[64]; // 0x000
        C4Vector m_bucketPlanes[64]; // 0x1B00
        TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup m_pendingExteriorGroupList; // 0x1F00
        TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst m_detailDoodadInstList; // 0x1F0C
        TSExplicitList_CMapRenderChunk_0 m_renderChunkList[24]; // 0x1F18
        TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup m_mapObjDefGroup; // 0x2038
        TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup m_interiorLiquidGroupList; // 0x2044
        TSList_CMapEntity_TSGetExplicitLink_CMapEntity m_visibleEntityList; // 0x2050
        TSList_CMapEntity_TSGetExplicitLink_CMapEntity m_culledEntityList; // 0x205C
        TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder m_visibleOccluderList; // 0x2068
        TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow m_horizonChunkList; // 0x2074
        TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef m_horizonMapObjList; // 0x2080
    };

    struct TSLink_CStatus_STATUSENTRY
    {
        TSLink_CStatus_STATUSENTRY * m_prevLink; // 0x000
        CStatus_STATUSENTRY * m_next; // 0x004
    };

    struct TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CStatus_STATUSENTRY m_terminator; // 0x004
    };

    struct TSExplicitList_CStatus_STATUSENTRY_8 : TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY
    {
    };

    struct CStatus
    {
        void* const* vftable; // 0x000
        TSExplicitList_CStatus_STATUSENTRY_8 m_statusList; // 0x004
        STATUS_TYPE m_highestSeverity; // 0x010
    };

    struct HASHKEY_TEXTUREFILE
    {
        char * m_filename; // 0x000
        CGxTexFlags m_texFlags; // 0x004
        uint32_t m_anyTexFlags : 1; // 0x008
    };

    struct TSLink_CTexture
    {
        TSLink_CTexture * m_prevLink; // 0x000
        CTexture * m_next; // 0x004
    };

    struct TSHashObject_CTexture_HASHKEY_TEXTUREFILE
    {
        uint32_t m_hashval; // 0x000
        TSLink_CTexture m_linktoslot; // 0x004
        TSLink_CTexture m_linktofull; // 0x00C
        HASHKEY_TEXTUREFILE m_key; // 0x014
    };

    struct CTexture : CHandleObject, TSHashObject_CTexture_HASHKEY_TEXTUREFILE
    {
        uint16_t m_flags; // 0x028
        uint8_t m_bestMip; // 0x02A
        uint8_t m_alphaBits; // 0x02B
        CStatus m_status; // 0x02C
        CAsyncObject * m_asyncObject; // 0x040
        CGxTex * m_gxTex; // 0x044
        EGxTexTarget m_gxTexTarget; // 0x048
        uint16_t m_gxWidth; // 0x04C
        uint16_t m_gxHeight; // 0x04E
        EGxTexFormat m_gxTexFormat; // 0x050
        EGxTexFormat m_dataFormat; // 0x054
        CGxTexFlags m_gxTexFlags; // 0x058
        CTextureAtlas * m_atlas; // 0x05C
        int32_t m_atlasBlockIndex; // 0x060
        TSLink_CTexture m_link; // 0x064
        char m_filename[260]; // 0x06C
    };

    struct CWFrustum : CFrustum
    {
        TSLink_CWFrustum m_link; // 0x0F4
    };

    struct DNFogInfo
    {
        CImVector m_color; // 0x000
        float m_start; // 0x004
        float m_end; // 0x008
        float m_density; // 0x00C
    };

    struct DNLightState
    {
        C3Vector m_dir; // 0x000
        CImVector m_diffuse; // 0x00C
        CImVector m_ambient; // 0x010
        CImVector m_mid0; // 0x014
        CImVector m_mid1; // 0x018
        float m_desatR; // 0x01C
        float m_desatG; // 0x020
        float m_desatB; // 0x024
        float m_desatA; // 0x028
    };

    namespace DayNight
    {
        struct CurrentLight_SkyboxBlend
        {
            uint32_t m_id; // 0x000
            float m_weight; // 0x004
        };
    }

    namespace DayNight
    {
        struct CurrentLight
        {
            CImVector m_ambient; // 0x000
            CImVector m_diffuse; // 0x004
            CImVector m_shadowOpacity; // 0x008
            CImVector m_skyColors[6]; // 0x00C
            CImVector m_sunCloudColors[5]; // 0x024
            CImVector m_waterColors[4]; // 0x038
            float m_fogEnd; // 0x048
            float m_fogStartMul; // 0x04C
            float m_fogRate; // 0x050
            float m_highlightSky; // 0x054
            float m_glow; // 0x058
            float m_floatBand2; // 0x05C
            float m_cloudDensity; // 0x060
            float m_floatBand4; // 0x064
            float m_floatBand5; // 0x068
            float m_waterShallowAlpha; // 0x06C
            float m_waterDeepAlpha; // 0x070
            float m_oceanShallowAlpha; // 0x074
            float m_oceanDeepAlpha; // 0x078
            DayNight::CurrentLight_SkyboxBlend m_skyboxes[3]; // 0x07C
            uint32_t m_cloudTypeId; // 0x094
            float m_cloudWeight; // 0x098
        };
    }

    namespace DayNight
    {
        struct DNInfo
        {
            uint32_t m_timeOfDay; // 0x000
            float m_dayProgression; // 0x004
            float m_day; // 0x008
            C3Vector m_playerPos; // 0x00C
            C3Vector m_cameraPos; // 0x018
            C3Vector m_lightRefPos; // 0x024
            C3Vector m_cameraDir; // 0x030
            float m_faceAngle; // 0x03C
            float m_farClip; // 0x040
            float m_timeSec; // 0x044
            float m_deltaSec; // 0x048
            float m_weatherIntensity; // 0x04C
            uint8_t m_flashBlend; // 0x050
            CImVector m_flashColor; // 0x051
            uint8_t unused_0055[3]; // 0x055
            uint32_t m_overrideLightParamsId; // 0x058
            DayNight::DNOverrideSky * m_skybox; // 0x05C
            float m_skyboxWeight; // 0x060
            DayNight::DNOverrideSky * m_blendSkybox[3]; // 0x064
            float m_blendSkyboxWeight[3]; // 0x070
            uint32_t m_blendSkyboxFlags[3]; // 0x07C
            float m_stormBlend; // 0x088
            DNFogInfo m_fog; // 0x08C
            float m_interiorFogBlend; // 0x09C
            DNFogInfo m_fogInterior; // 0x0A0
            DNFogInfo m_fogGroup; // 0x0B0
            CMapObjDef * m_interiorMapObjDef; // 0x0C0
            TSGrowableArray_unsignedint m_interiorGroups; // 0x0C4
            DayNight::CurrentLight m_bands; // 0x0D4
            DNLightState m_light0; // 0x170
            DNLightState m_light1; // 0x19C
            CImVector m_shadowColor; // 0x1C8
            uint32_t m_showSky; // 0x1CC
            C2Vector m_cloudSun; // 0x1D0
            float m_sunMoonPath; // 0x1D8
            float m_curve0; // 0x1DC
            float m_curve1; // 0x1E0
            uint32_t m_nearLightCount; // 0x1E4
            uint32_t unused_01E8; // 0x1E8
            LightRec * m_nearLight[5]; // 0x1EC
            float m_nearLightBlend[5]; // 0x200
        };
    }

    struct HOBJECT__
    {
        int32_t m_unused; // 0x000
    };

    struct IDatabase_LiquidMaterialRec
    {
        void* const* vftable; // 0x000
    };

    struct IDatabase_LiquidTypeRec
    {
        void* const* vftable; // 0x000
    };

    struct LiquidMaterialRec
    {
        int32_t m_id; // 0x000
        int32_t m_lvf; // 0x004
        int32_t m_flags; // 0x008
    };

    struct LiquidTypeRec
    {
        int32_t m_id; // 0x000
        const char * m_name; // 0x004
        int32_t m_flags; // 0x008
        int32_t m_soundBank; // 0x00C
        int32_t m_soundID; // 0x010
        int32_t m_spellID; // 0x014
        float m_maxDarkenDepth; // 0x018
        float m_fogDarkenIntensity; // 0x01C
        float m_ambDarkenIntensity; // 0x020
        float m_dirDarkenIntensity; // 0x024
        int32_t m_lightID; // 0x028
        float m_particleScale; // 0x02C
        int32_t m_particleMovement; // 0x030
        int32_t m_particleTexSlots; // 0x034
        int32_t m_materialID; // 0x038
        const char * m_texture[6]; // 0x03C
        int32_t m_color[2]; // 0x054
        float m_float[18]; // 0x05C
        int32_t m_int[4]; // 0x0A4
    };

    struct SFileImpl
    {
        uint32_t m_type; // 0x000
        Blizzard::File::StreamRecord * m_stream; // 0x004
        SArchive * m_archive; // 0x008
        char * m_name; // 0x00C
        void * m_actualName; // 0x010
        uint32_t m_size; // 0x014
        uint8_t * m_data; // 0x018
        uint32_t m_position; // 0x01C
        IOMpqUnit * m_file; // 0x020
        uint32_t unused_0024; // 0x024
        uint32_t unused_0028; // 0x028
        SFileLock * m_lock; // 0x02C
    };

    struct SIffChunk
    {
        uint32_t m_token; // 0x000
        uint32_t m_size; // 0x004
        void * m_data; // 0x008
    };

    struct SMOBatch
    {
        int16_t m_bx; // 0x000
        int16_t m_by; // 0x002
        int16_t m_bz; // 0x004
        int16_t m_tx; // 0x006
        int16_t m_ty; // 0x008
        int16_t m_tz; // 0x00A
        uint32_t m_indexStart; // 0x00C
        uint16_t m_indexCount; // 0x010
        uint16_t m_vertexStart; // 0x012
        uint16_t m_vertexEnd; // 0x014
        uint8_t m_flags; // 0x016
        uint8_t m_texture; // 0x017
    };

    struct SMODoodadDef
    {
        uint32_t m_flags; // 0x000
        C3Vector m_position; // 0x004
        C4Quaternion m_orientation; // 0x010
        float m_scale; // 0x020
        CImVector m_color; // 0x024
    };

    struct SMODoodadSet
    {
        char m_name[20]; // 0x000
        uint32_t m_startIdx; // 0x014
        uint32_t m_count; // 0x018
        uint32_t m_pad; // 0x01C
    };

    struct SMOFog_Fog
    {
        float m_end; // 0x000
        float m_startScalar; // 0x004
        CImVector m_color; // 0x008
    };

    struct SMOFog
    {
        uint32_t m_flags; // 0x000
        C3Vector m_position; // 0x004
        float m_smallerRadius; // 0x010
        float m_largerRadius; // 0x014
        SMOFog_Fog m_fog; // 0x018
        SMOFog_Fog m_underwaterFog; // 0x024
    };

    struct SMOGroupHeader
    {
        uint32_t m_groupName; // 0x000
        uint32_t m_descriptiveGroupName; // 0x004
        uint32_t m_flags; // 0x008
        CAaBox m_boundingBox; // 0x00C
        uint16_t m_portalStart; // 0x024
        uint16_t m_portalCount; // 0x026
        uint16_t m_transBatchCount; // 0x028
        uint16_t m_intBatchCount; // 0x02A
        uint16_t m_extBatchCount; // 0x02C
        uint16_t m_paddingOrBatchTypeD; // 0x02E
        uint8_t m_fogIds[4]; // 0x030
        uint32_t m_groupLiquid; // 0x034
        uint32_t m_uniqueID; // 0x038
        uint32_t unused_003C; // 0x03C
        uint32_t unused_0040; // 0x040
    };

    struct SMOGroupInfo
    {
        uint32_t m_flags; // 0x000
        CAaBox m_boundingBox; // 0x004
        uint32_t m_nameoffset; // 0x01C
    };

    struct SMOHeader
    {
        uint32_t m_nTextures; // 0x000
        uint32_t m_nGroups; // 0x004
        uint32_t m_nPortals; // 0x008
        uint32_t m_nLights; // 0x00C
        uint32_t m_nDoodadNames; // 0x010
        uint32_t m_nDoodadDefs; // 0x014
        uint32_t m_nDoodadSets; // 0x018
        uint32_t m_ambColor; // 0x01C
        uint32_t m_wmoID; // 0x020
        CAaBox m_boundingBox; // 0x024
        uint16_t m_flags; // 0x03C
        uint16_t m_numLod; // 0x03E
    };

    struct SMOLTile
    {
        uint8_t m_flags; // 0x000
    };

    struct SMOLight
    {
        uint8_t m_type; // 0x000
        uint8_t m_atten; // 0x001
        uint8_t m_pad[2]; // 0x002
        CImVector m_color; // 0x004
        C3Vector m_position; // 0x008
        float m_intensity; // 0x014
        C4Quaternion m_rotation; // 0x018
        float m_attenStart; // 0x028
        float m_attenEnd; // 0x02C
    };

    struct SMOMVert
    {
        int16_t m_s; // 0x000
        int16_t m_t; // 0x002
        float m_height; // 0x004
    };

    struct SMOWVert
    {
        uint8_t m_flow1; // 0x000
        uint8_t m_flow2; // 0x001
        uint8_t m_flow1Pct; // 0x002
        uint8_t m_filler; // 0x003
        float m_height; // 0x004
    };

    union SMOLiquidVert
    {
        SMOWVert m_waterVert; // 0x000
        SMOMVert m_magmaVert; // 0x000
        uint8_t _size[0x8];
    };

    struct SMOMaterial
    {
        uint32_t m_flags; // 0x000
        uint32_t m_shader; // 0x004
        uint32_t m_blendMode; // 0x008
        uint32_t m_texture1; // 0x00C
        CImVector m_sidnColor; // 0x010
        CImVector m_frameSidnColor; // 0x014
        uint32_t m_texture2; // 0x018
        CImVector m_diffColor; // 0x01C
        uint32_t m_groundType; // 0x020
        uint32_t m_texture3; // 0x024
        uint32_t m_color2; // 0x028
        uint32_t m_flags2; // 0x02C
        uint32_t m_runTimeData[4]; // 0x030
    };

    struct SMOPoly
    {
        uint8_t m_flags; // 0x000
        uint8_t m_materialId; // 0x001
    };

    struct SMOPortal
    {
        uint16_t m_startVertex; // 0x000
        uint16_t m_count; // 0x002
        C4Plane m_plane; // 0x004
    };

    struct SMOPortalRef
    {
        uint16_t m_portalIndex; // 0x000
        uint16_t m_groupIndex; // 0x002
        int16_t m_side; // 0x004
        uint16_t m_filler; // 0x006
    };

    struct SMOVisibleBlock
    {
        uint16_t m_firstVertex; // 0x000
        uint16_t m_count; // 0x002
    };

    struct TSBaseArray_TSExplicitList_CMapObjDef
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        TSExplicitList_CMapObjDef_572662307 * m_data; // 0x008
    };

    struct TSExplicitList_CMapObjDef_572662307 : TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef
    {
    };

    struct TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObjGroup_VertArray m_terminator; // 0x004
    };

    struct TSExplicitList_CMapObjGroup_VertArray_0 : TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray
    {
    };

    struct TSLink_VBBList_Block
    {
        TSLink_VBBList_Block * m_prevLink; // 0x000
        VBBList_Block * m_next; // 0x004
    };

    struct TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_VBBList_Block m_terminator; // 0x004
    };

    struct TSExplicitList_VBBList_Block_0 : TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block
    {
    };

    struct TSFixedArray_TSExplicitList_CMapObjDef : TSBaseArray_TSExplicitList_CMapObjDef
    {
    };

    struct TSGetExplicitLink_CMapAreaLow
    {
        uint8_t _pad_0[0x1];
    };

    struct TSGetExplicitLink_CMapBaseObjLink
    {
        uint8_t _pad_0[0x1];
    };

    struct TSGetExplicitLink_CMapObjDef
    {
        uint8_t _pad_0[0x1];
    };

    struct TSGetExplicitLink_CMapObjOccluder
    {
        uint8_t _pad_0[0x1];
    };

    struct TSGrowableArray_TSExplicitList_CMapObjDef : TSFixedArray_TSExplicitList_CMapObjDef
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSHashTable_CMapObjDef_HASHKEY_NONE
    {
        void* const* vftable; // 0x000
        TSExplicitList_CMapObjDef_572662307 m_fulllist; // 0x004
        uint32_t m_fullnessIndicator; // 0x010
        TSGrowableArray_TSExplicitList_CMapObjDef m_slotlistarray; // 0x014
        uint32_t m_slotmask; // 0x024
    };

    struct TSList_CMapObj_TSGetExplicitLink_CMapObj
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CMapObj m_terminator; // 0x004
    };

    struct VBBList
    {
        int32_t m_singlePool; // 0x000
        EGxPoolTarget m_target; // 0x004
        EGxPoolUsage m_usage; // 0x008
        CGxPool * m_pool; // 0x00C
        TSExplicitList_VBBList_Block_0 unk_0010; // 0x010
        TSExplicitList_VBBList_Block_0 unk_001C; // 0x01C
    };

    struct VBBList_Block
    {
        TSLink_VBBList_Block m_link; // 0x000
        float unused_0008; // 0x008
        uint32_t m_offset; // 0x00C
        uint32_t m_capacity; // 0x010
        CGxPool * m_pool; // 0x014
        CGxBuf * m_buffer; // 0x018
        VBBList_Block ** m_listHead; // 0x01C
    };

    namespace World
    {
        struct TriData_Batch
        {
            C44Matrix * m_matrix; // 0x000
            C3Vector * m_vertexList; // 0x004
            C3Vector * m_normalList; // 0x008
            float * m_heightList; // 0x00C
            uint16_t * m_indices; // 0x010
            uint16_t * m_faceIndices; // 0x014
            uint16_t m_indexCount; // 0x018
            uint16_t m_faceCount; // 0x01A
            uint16_t m_minVertexIndex; // 0x01C
            uint16_t m_maxVertexIndex; // 0x01E
            CMapObjDef * m_def; // 0x020
        };
    }

    struct WowClientDB_Base
    {
        void* const* vftable; // 0x000
        int32_t m_loaded; // 0x004
        int32_t m_numRecords; // 0x008
        int32_t m_maxID; // 0x00C
        int32_t m_minID; // 0x010
        const char * m_strings; // 0x014
    };

    struct WowClientDB_Common_LiquidMaterialRec : WowClientDB_Base
    {
    };

    struct WowClientDB_LiquidMaterialRec : WowClientDB_Common_LiquidMaterialRec, IDatabase_LiquidMaterialRec
    {
        LiquidMaterialRec * m_records; // 0x01C
        LiquidMaterialRec ** m_recordsById; // 0x020
    };

    struct WowClientDB_Common_LiquidTypeRec : WowClientDB_Base
    {
    };

    struct WowClientDB_LiquidTypeRec : WowClientDB_Common_LiquidTypeRec, IDatabase_LiquidTypeRec
    {
        LiquidTypeRec * m_records; // 0x01C
        LiquidTypeRec ** m_recordsById; // 0x020
    };

    static_assert(offsetof(BspQuery, m_overflowFlags) == 0x0);
    static_assert(offsetof(BspQuery, m_faces) == 0x4);
    static_assert(offsetof(BspQuery, m_vertexList) == 0x8);
    static_assert(offsetof(BspQuery, m_indices) == 0xC);
    static_assert(sizeof(BspQuery) == 0x10);
    static_assert(offsetof(C3Vector, x) == 0x0);
    static_assert(offsetof(C3Vector, y) == 0x4);
    static_assert(offsetof(C3Vector, z) == 0x8);
    static_assert(sizeof(C3Vector) == 0xC);
    static_assert(offsetof(C3Ray, origin) == 0x0);
    static_assert(offsetof(C3Ray, dir) == 0xC);
    static_assert(sizeof(C3Ray) == 0x18);
    static_assert(offsetof(C3Segment, b) == 0x0);
    static_assert(offsetof(C3Segment, t) == 0xC);
    static_assert(sizeof(C3Segment) == 0x18);
    static_assert(offsetof(BspQuery_Segment, m_hitT) == 0x10);
    static_assert(offsetof(BspQuery_Segment, m_origHitT) == 0x14);
    static_assert(offsetof(BspQuery_Segment, m_seg) == 0x18);
    static_assert(offsetof(BspQuery_Segment, m_ray) == 0x30);
    static_assert(offsetof(BspQuery_Segment, m_oosegMag) == 0x48);
    static_assert(offsetof(BspQuery_Segment, m_maxT) == 0x4C);
    static_assert(offsetof(BspQuery_Segment, m_materials) == 0x50);
    static_assert(offsetof(BspQuery_Segment, unused_0054) == 0x54);
    static_assert(offsetof(BspQuery_Segment, m_faceIgnoreFlags) == 0x58);
    static_assert(offsetof(BspQuery_Segment, unused_005A) == 0x5A);
    static_assert(sizeof(BspQuery_Segment) == 0x5C);
    static_assert(offsetof(BspQuery_SegmentLink, m_ray) == 0x10);
    static_assert(offsetof(BspQuery_SegmentLink, m_seg) == 0x28);
    static_assert(offsetof(BspQuery_SegmentLink, m_oosegMag) == 0x40);
    static_assert(offsetof(BspQuery_SegmentLink, m_interiorMaxT) == 0x44);
    static_assert(offsetof(BspQuery_SegmentLink, m_groundMaxT) == 0x48);
    static_assert(offsetof(BspQuery_SegmentLink, m_interiorT) == 0x4C);
    static_assert(offsetof(BspQuery_SegmentLink, m_groundT) == 0x50);
    static_assert(offsetof(BspQuery_SegmentLink, m_interiorFace) == 0x54);
    static_assert(offsetof(BspQuery_SegmentLink, m_groundFace) == 0x58);
    static_assert(offsetof(BspQuery_SegmentLink, m_faceIgnoreFlags) == 0x5C);
    static_assert(sizeof(BspQuery_SegmentLink) == 0x60);
    static_assert(offsetof(BspQuery_Volume_CAaBox, m_volume) == 0x10);
    static_assert(offsetof(BspQuery_Volume_CAaBox, m_faceIgnoreFlags) == 0x14);
    static_assert(offsetof(BspQuery_Volume_CAaBox, unused_0016) == 0x16);
    static_assert(sizeof(BspQuery_Volume_CAaBox) == 0x18);
    static_assert(offsetof(BspQuery_Volume_CWFrustum, m_volume) == 0x10);
    static_assert(offsetof(BspQuery_Volume_CWFrustum, m_faceIgnoreFlags) == 0x14);
    static_assert(offsetof(BspQuery_Volume_CWFrustum, unused_0016) == 0x16);
    static_assert(sizeof(BspQuery_Volume_CWFrustum) == 0x18);
    static_assert(offsetof(C2Vector, x) == 0x0);
    static_assert(offsetof(C2Vector, y) == 0x4);
    static_assert(sizeof(C2Vector) == 0x8);
    static_assert(offsetof(C2iVector, x) == 0x0);
    static_assert(offsetof(C2iVector, y) == 0x4);
    static_assert(sizeof(C2iVector) == 0x8);
    static_assert(offsetof(C44Matrix, a0) == 0x0);
    static_assert(offsetof(C44Matrix, a1) == 0x4);
    static_assert(offsetof(C44Matrix, a2) == 0x8);
    static_assert(offsetof(C44Matrix, a3) == 0xC);
    static_assert(offsetof(C44Matrix, b0) == 0x10);
    static_assert(offsetof(C44Matrix, b1) == 0x14);
    static_assert(offsetof(C44Matrix, b2) == 0x18);
    static_assert(offsetof(C44Matrix, b3) == 0x1C);
    static_assert(offsetof(C44Matrix, c0) == 0x20);
    static_assert(offsetof(C44Matrix, c1) == 0x24);
    static_assert(offsetof(C44Matrix, c2) == 0x28);
    static_assert(offsetof(C44Matrix, c3) == 0x2C);
    static_assert(offsetof(C44Matrix, d0) == 0x30);
    static_assert(offsetof(C44Matrix, d1) == 0x34);
    static_assert(offsetof(C44Matrix, d2) == 0x38);
    static_assert(offsetof(C44Matrix, d3) == 0x3C);
    static_assert(sizeof(C44Matrix) == 0x40);
    static_assert(offsetof(C4Plane, n) == 0x0);
    static_assert(offsetof(C4Plane, d) == 0xC);
    static_assert(sizeof(C4Plane) == 0x10);
    static_assert(offsetof(C4Quaternion, x) == 0x0);
    static_assert(offsetof(C4Quaternion, y) == 0x4);
    static_assert(offsetof(C4Quaternion, z) == 0x8);
    static_assert(offsetof(C4Quaternion, w) == 0xC);
    static_assert(sizeof(C4Quaternion) == 0x10);
    static_assert(offsetof(C4Vector, x) == 0x0);
    static_assert(offsetof(C4Vector, y) == 0x4);
    static_assert(offsetof(C4Vector, z) == 0x8);
    static_assert(offsetof(C4Vector, w) == 0xC);
    static_assert(sizeof(C4Vector) == 0x10);
    static_assert(offsetof(CAaBox, b) == 0x0);
    static_assert(offsetof(CAaBox, t) == 0xC);
    static_assert(sizeof(CAaBox) == 0x18);
    static_assert(offsetof(CAaBsp, m_rootNode) == 0x0);
    static_assert(offsetof(CAaBsp, m_nodes) == 0x4);
    static_assert(offsetof(CAaBsp, m_nodeFaceIndices) == 0x8);
    static_assert(offsetof(CAaBsp, m_nNodes) == 0xC);
    static_assert(offsetof(CAaBsp, m_nNodeFaceIndices) == 0x10);
    static_assert(offsetof(CAaBsp, m_faceVertexIndices) == 0x14);
    static_assert(offsetof(CAaBsp, m_nFaceVertexIndices) == 0x18);
    static_assert(offsetof(CAaBsp, m_vertices) == 0x1C);
    static_assert(offsetof(CAaBsp, m_nVertices) == 0x20);
    static_assert(offsetof(CAaBsp, m_nodeSize) == 0x24);
    static_assert(offsetof(CAaBsp, m_nodeNext) == 0x28);
    static_assert(offsetof(CAaBsp, m_nodeFaceIndicesSize) == 0x2C);
    static_assert(offsetof(CAaBsp, m_nodeFaceIndicesNext) == 0x30);
    static_assert(offsetof(CAaBsp, m_buildFaceIndices) == 0x34);
    static_assert(offsetof(CAaBsp, m_buildFaceIndicesSize) == 0x38);
    static_assert(offsetof(CAaBsp, m_buildFaceIndicesNext) == 0x3C);
    static_assert(offsetof(CAaBsp, m_treeDepth) == 0x40);
    static_assert(offsetof(CAaBsp, m_avgNodeFaces) == 0x44);
    static_assert(offsetof(CAaBsp, m_bFree) == 0x48);
    static_assert(offsetof(CAaBsp, m_aaBox) == 0x4C);
    static_assert(offsetof(CAaBsp, unused_0064) == 0x64);
    static_assert(sizeof(CAaBsp) == 0x68);
    static_assert(offsetof(CAaBspNodeDigest, m_node) == 0x0);
    static_assert(offsetof(CAaBspNodeDigest, m_status) == 0x4);
    static_assert(offsetof(CAaBspNodeDigest, unused_0005) == 0x5);
    static_assert(offsetof(CAaBspNodeDigest, m_nVertices) == 0x6);
    static_assert(offsetof(CAaBspNodeDigest, m_vertices) == 0x8);
    static_assert(offsetof(CAaBspNodeDigest, m_vertexIndices) == 0x1520);
    static_assert(offsetof(CAaBspNodeDigest, m_nFaces) == 0x18A4);
    static_assert(offsetof(CAaBspNodeDigest, m_faceVertexIndices) == 0x18A6);
    static_assert(offsetof(CAaBspNodeDigest, m_faceFlags) == 0x1FAE);
    static_assert(offsetof(CAaBspNodeDigest, m_faceIndices) == 0x2206);
    static_assert(offsetof(CAaBspNodeDigest, unused_245E) == 0x245E);
    static_assert(sizeof(CAaBspNodeDigest) == 0x2460);
    static_assert(offsetof(CAaBspDigestCache, m_nodes) == 0x0);
    static_assert(offsetof(CAaBspDigestCache, m_digests) == 0x1000);
    static_assert(sizeof(CAaBspDigestCache) == 0x919000);
    static_assert(offsetof(CAaBspNode, m_flags) == 0x0);
    static_assert(offsetof(CAaBspNode, m_negChild) == 0x2);
    static_assert(offsetof(CAaBspNode, m_posChild) == 0x4);
    static_assert(offsetof(CAaBspNode, m_nFaces) == 0x6);
    static_assert(offsetof(CAaBspNode, m_faceStart) == 0x8);
    static_assert(offsetof(CAaBspNode, m_planeDist) == 0xC);
    static_assert(sizeof(CAaBspNode) == 0x10);
    static_assert(offsetof(CAaSphere, c) == 0x0);
    static_assert(offsetof(CAaSphere, r) == 0xC);
    static_assert(sizeof(CAaSphere) == 0x10);
    static_assert(offsetof(TSLink_CAsyncObject, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CAsyncObject, m_next) == 0x4);
    static_assert(sizeof(TSLink_CAsyncObject) == 0x8);
    static_assert(offsetof(CAsyncObject, m_file) == 0x0);
    static_assert(offsetof(CAsyncObject, m_buffer) == 0x4);
    static_assert(offsetof(CAsyncObject, m_size) == 0x8);
    static_assert(offsetof(CAsyncObject, m_userArg) == 0xC);
    static_assert(offsetof(CAsyncObject, m_userPostloadCallback) == 0x10);
    static_assert(offsetof(CAsyncObject, m_userPostUnloadCallback) == 0x14);
    static_assert(offsetof(CAsyncObject, m_queue) == 0x18);
    static_assert(offsetof(CAsyncObject, m_queuedFrame) == 0x1C);
    static_assert(offsetof(CAsyncObject, m_priority) == 0x20);
    static_assert(offsetof(CAsyncObject, m_isProcessed) == 0x21);
    static_assert(offsetof(CAsyncObject, m_isRead) == 0x22);
    static_assert(offsetof(CAsyncObject, m_isCurrent) == 0x23);
    static_assert(offsetof(CAsyncObject, m_char24) == 0x24);
    static_assert(offsetof(CAsyncObject, m_char25) == 0x25);
    static_assert(offsetof(CAsyncObject, m_padding) == 0x26);
    static_assert(offsetof(CAsyncObject, m_link) == 0x28);
    static_assert(sizeof(CAsyncObject) == 0x30);
    static_assert(offsetof(TSBaseArray_CBarrier_Contact, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CBarrier_Contact, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CBarrier_Contact, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CBarrier_Contact) == 0xC);
    static_assert(sizeof(TSFixedArray_CBarrier_Contact) == 0xC);
    static_assert(offsetof(TSGrowableArray_CBarrier_Contact, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CBarrier_Contact) == 0x10);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT0T1, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT0T1, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT0T1, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxVertexPCT0T1) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxVertexPCT0T1) == 0xC);
    static_assert(offsetof(TSGrowableArray_CGxVertexPCT0T1, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CGxVertexPCT0T1) == 0x10);
    static_assert(offsetof(TSBaseArray_CMapChunk_ptr, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CMapChunk_ptr, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CMapChunk_ptr, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CMapChunk_ptr) == 0xC);
    static_assert(sizeof(TSFixedArray_CMapChunk_ptr) == 0xC);
    static_assert(offsetof(TSGrowableArray_CMapChunk_ptr, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CMapChunk_ptr) == 0x10);
    static_assert(offsetof(TSBaseArray_CMapObjDefGroup_ptr, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CMapObjDefGroup_ptr, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CMapObjDefGroup_ptr, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CMapObjDefGroup_ptr) == 0xC);
    static_assert(sizeof(TSFixedArray_CMapObjDefGroup_ptr) == 0xC);
    static_assert(offsetof(TSGrowableArray_CMapObjDefGroup_ptr, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CMapObjDefGroup_ptr) == 0x10);
    static_assert(offsetof(CBarrier, m_mode) == 0x0);
    static_assert(offsetof(CBarrier, m_verts) == 0x4);
    static_assert(offsetof(CBarrier, m_contacts) == 0x14);
    static_assert(offsetof(CBarrier, m_chunks) == 0x24);
    static_assert(offsetof(CBarrier, m_groups) == 0x34);
    static_assert(offsetof(CBarrier, m_viewerPos) == 0x44);
    static_assert(sizeof(CBarrier) == 0x50);
    static_assert(offsetof(CRange, m_l) == 0x0);
    static_assert(offsetof(CRange, m_h) == 0x4);
    static_assert(sizeof(CRange) == 0x8);
    static_assert(offsetof(CBoundingBox, m_x) == 0x0);
    static_assert(offsetof(CBoundingBox, m_y) == 0x8);
    static_assert(offsetof(CBoundingBox, m_z) == 0x10);
    static_assert(sizeof(CBoundingBox) == 0x18);
    static_assert(offsetof(CFacet, plane) == 0x0);
    static_assert(offsetof(CFacet, v) == 0x10);
    static_assert(sizeof(CFacet) == 0x34);
    static_assert(offsetof(CFrustum, planes) == 0x0);
    static_assert(offsetof(CFrustum, corners) == 0x60);
    static_assert(offsetof(CFrustum, lookPos) == 0xC0);
    static_assert(offsetof(CFrustum, lookAt) == 0xCC);
    static_assert(offsetof(CFrustum, lookUp) == 0xD8);
    static_assert(offsetof(CFrustum, fovy) == 0xE4);
    static_assert(offsetof(CFrustum, aspect) == 0xE8);
    static_assert(offsetof(CFrustum, minz) == 0xEC);
    static_assert(offsetof(CFrustum, maxz) == 0xF0);
    static_assert(sizeof(CFrustum) == 0xF4);
    static_assert(offsetof(CGxApiLight, m_dir) == 0x0);
    static_assert(offsetof(CGxApiLight, m_ambColor) == 0x10);
    static_assert(offsetof(CGxApiLight, m_dirColor) == 0x1C);
    static_assert(offsetof(CGxApiLight, m_specColor) == 0x28);
    static_assert(offsetof(CGxApiLight, m_constantAttenuation) == 0x34);
    static_assert(offsetof(CGxApiLight, m_linearAttenuation) == 0x38);
    static_assert(offsetof(CGxApiLight, m_quadraticAttenuation) == 0x3C);
    static_assert(offsetof(CGxApiLight, m_enable) == 0x40);
    static_assert(offsetof(CGxApiLight, m_flags) == 0x44);
    static_assert(offsetof(CGxApiLight, unk_0046) == 0x46);
    static_assert(sizeof(CGxApiLight) == 0x48);
    static_assert(offsetof(CGxStateBom, m_data) == 0x0);
    static_assert(offsetof(CGxStateBom, m_filler) == 0xC);
    static_assert(sizeof(CGxStateBom) == 0x10);
    static_assert(offsetof(CGxAppRenderState, m_value) == 0x0);
    static_assert(offsetof(CGxAppRenderState, m_stackDepth) == 0x10);
    static_assert(offsetof(CGxAppRenderState, m_dirty) == 0x14);
    static_assert(sizeof(CGxAppRenderState) == 0x18);
    static_assert(offsetof(CGxBatch, m_primType) == 0x0);
    static_assert(offsetof(CGxBatch, m_start) == 0x4);
    static_assert(offsetof(CGxBatch, m_count) == 0x8);
    static_assert(offsetof(CGxBatch, m_minIndex) == 0xC);
    static_assert(offsetof(CGxBatch, m_maxIndex) == 0xE);
    static_assert(sizeof(CGxBatch) == 0x10);
    static_assert(offsetof(TSLink_CGxBuf, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxBuf, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxBuf) == 0x8);
    static_assert(offsetof(TSLinkedNode_CGxBuf, m_link) == 0x0);
    static_assert(sizeof(TSLinkedNode_CGxBuf) == 0x8);
    static_assert(offsetof(CGxBuf, m_pool) == 0x8);
    static_assert(offsetof(CGxBuf, m_itemSize) == 0xC);
    static_assert(offsetof(CGxBuf, m_itemCount) == 0x10);
    static_assert(offsetof(CGxBuf, m_size) == 0x14);
    static_assert(offsetof(CGxBuf, m_index) == 0x18);
    static_assert(offsetof(CGxBuf, m_hasData) == 0x1C);
    static_assert(offsetof(CGxBuf, m_valid) == 0x1D);
    static_assert(offsetof(CGxBuf, m_dirty) == 0x1E);
    static_assert(offsetof(CGxBuf, unk_001F) == 0x1F);
    static_assert(sizeof(CGxBuf) == 0x20);
    static_assert(offsetof(CGxCaps, m_numTmus) == 0x0);
    static_assert(offsetof(CGxCaps, m_pixelCenterOnEdge) == 0x4);
    static_assert(offsetof(CGxCaps, m_texelCenterOnEdge) == 0x8);
    static_assert(offsetof(CGxCaps, m_numStreams) == 0xC);
    static_assert(offsetof(CGxCaps, m_streamOffset) == 0x10);
    static_assert(offsetof(CGxCaps, m_colorFormat) == 0x14);
    static_assert(offsetof(CGxCaps, unk_0018) == 0x18);
    static_assert(offsetof(CGxCaps, m_maxIndex) == 0x1C);
    static_assert(offsetof(CGxCaps, m_generateMipMaps) == 0x20);
    static_assert(offsetof(CGxCaps, m_texFmt) == 0x24);
    static_assert(offsetof(CGxCaps, m_texTarget) == 0x58);
    static_assert(offsetof(CGxCaps, m_texNonPow2) == 0x68);
    static_assert(offsetof(CGxCaps, m_texMaxSize) == 0x6C);
    static_assert(offsetof(CGxCaps, m_rttFormat) == 0x7C);
    static_assert(offsetof(CGxCaps, unk_00B0) == 0xB0);
    static_assert(offsetof(CGxCaps, m_shaderTargets) == 0xB4);
    static_assert(offsetof(CGxCaps, m_shaderConstants) == 0xCC);
    static_assert(offsetof(CGxCaps, m_texFilterTrilinear) == 0xE4);
    static_assert(offsetof(CGxCaps, m_texFilterAnisotropic) == 0xE8);
    static_assert(offsetof(CGxCaps, m_maxTexAnisotropy) == 0xEC);
    static_assert(offsetof(CGxCaps, m_depthBias) == 0xF0);
    static_assert(offsetof(CGxCaps, m_colorWrite) == 0xF4);
    static_assert(offsetof(CGxCaps, m_maxClipPlanes) == 0xF8);
    static_assert(offsetof(CGxCaps, m_hwCursor) == 0xFC);
    static_assert(offsetof(CGxCaps, m_occlusionQuery) == 0x100);
    static_assert(offsetof(CGxCaps, m_pointParameters) == 0x104);
    static_assert(offsetof(CGxCaps, m_pointScaleMax) == 0x108);
    static_assert(offsetof(CGxCaps, m_pointSprite) == 0x10C);
    static_assert(offsetof(CGxCaps, m_blendFactor) == 0x110);
    static_assert(offsetof(CGxCaps, unused_0114) == 0x114);
    static_assert(offsetof(CGxCaps, m_oglRtAlpha) == 0x128);
    static_assert(offsetof(CGxCaps, m_stereoAvailable) == 0x12C);
    static_assert(offsetof(CGxCaps, m_shaderAlphaRef) == 0x130);
    static_assert(offsetof(CGxCaps, unk_0134) == 0x134);
    static_assert(offsetof(CGxCaps, unk_0138) == 0x138);
    static_assert(sizeof(CGxCaps) == 0x13C);
    static_assert(offsetof(CGxDevice_TextureTarget, m_texture) == 0x0);
    static_assert(offsetof(CGxDevice_TextureTarget, m_plane) == 0x4);
    static_assert(offsetof(CGxDevice_TextureTarget, m_apiSpecific) == 0x8);
    static_assert(sizeof(CGxDevice_TextureTarget) == 0xC);
    static_assert(offsetof(CGxFormat, m_apiSpecificModeID) == 0x0);
    static_assert(offsetof(CGxFormat, m_hwTnL) == 0x4);
    static_assert(offsetof(CGxFormat, m_hwCursor) == 0x5);
    static_assert(offsetof(CGxFormat, m_fixLag) == 0x6);
    static_assert(offsetof(CGxFormat, m_window) == 0x7);
    static_assert(offsetof(CGxFormat, m_aspect) == 0x8);
    static_assert(offsetof(CGxFormat, unused_0009) == 0x9);
    static_assert(offsetof(CGxFormat, m_maximize) == 0xC);
    static_assert(offsetof(CGxFormat, m_depthFormat) == 0x10);
    static_assert(offsetof(CGxFormat, m_size) == 0x14);
    static_assert(offsetof(CGxFormat, m_backBufferCount) == 0x1C);
    static_assert(offsetof(CGxFormat, m_multisampleCount) == 0x20);
    static_assert(offsetof(CGxFormat, m_multisampleQuality) == 0x24);
    static_assert(offsetof(CGxFormat, m_colorFormat) == 0x28);
    static_assert(offsetof(CGxFormat, m_refreshRate) == 0x2C);
    static_assert(offsetof(CGxFormat, m_vsync) == 0x30);
    static_assert(offsetof(CGxFormat, m_stereoEnabled) == 0x34);
    static_assert(offsetof(CGxFormat, unused_0035) == 0x35);
    static_assert(offsetof(CGxFormat, m_fixedFunction) == 0x38);
    static_assert(offsetof(CGxFormat, m_pos) == 0x50);
    static_assert(sizeof(CGxFormat) == 0x58);
    static_assert(offsetof(CGxGammaRamp, m_red) == 0x0);
    static_assert(offsetof(CGxGammaRamp, m_green) == 0x200);
    static_assert(offsetof(CGxGammaRamp, m_blue) == 0x400);
    static_assert(sizeof(CGxGammaRamp) == 0x600);
    static_assert(offsetof(CGxMatrixStack, m_level) == 0x0);
    static_assert(offsetof(CGxMatrixStack, m_dirty) == 0x4);
    static_assert(offsetof(CGxMatrixStack, unused_0005) == 0x5);
    static_assert(offsetof(CGxMatrixStack, m_mtx) == 0x8);
    static_assert(offsetof(CGxMatrixStack, m_flags) == 0x108);
    static_assert(sizeof(CGxMatrixStack) == 0x118);
    static_assert(offsetof(CGxVertexAttrib, m_attrib) == 0x0);
    static_assert(offsetof(CGxVertexAttrib, m_type) == 0x4);
    static_assert(offsetof(CGxVertexAttrib, m_offset) == 0x8);
    static_assert(offsetof(CGxVertexAttrib, m_bufSize) == 0xC);
    static_assert(sizeof(CGxVertexAttrib) == 0x10);
    static_assert(offsetof(CImVector, b) == 0x0);
    static_assert(offsetof(CImVector, g) == 0x1);
    static_assert(offsetof(CImVector, r) == 0x2);
    static_assert(offsetof(CImVector, a) == 0x3);
    static_assert(sizeof(CImVector) == 0x4);
    static_assert(offsetof(CRect, minY) == 0x0);
    static_assert(offsetof(CRect, minX) == 0x4);
    static_assert(offsetof(CRect, maxY) == 0x8);
    static_assert(offsetof(CRect, maxX) == 0xC);
    static_assert(sizeof(CRect) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedchar) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedchar) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedchar, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedchar) == 0x10);
    static_assert(offsetof(EmergencyMem, m_data) == 0x0);
    static_assert(offsetof(EmergencyMem, m_lock) == 0x10);
    static_assert(offsetof(EmergencyMem, unused_0011) == 0x11);
    static_assert(sizeof(EmergencyMem) == 0x14);
    static_assert(offsetof(TSLink_CGxQuery, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxQuery, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxQuery) == 0x8);
    static_assert(offsetof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxQuery_8) == 0xC);
    static_assert(offsetof(TSLink_CGxTex, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxTex, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxTex) == 0x8);
    static_assert(offsetof(TSList_CGxTex_TSGetExplicitLink_CGxTex, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxTex_TSGetExplicitLink_CGxTex, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxTex_TSGetExplicitLink_CGxTex) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxTex_64) == 0xC);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxAppRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxAppRenderState) == 0xC);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxStateBom) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxStateBom) == 0xC);
    static_assert(offsetof(TSBaseArray_C2Vector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_C2Vector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_C2Vector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_C2Vector) == 0xC);
    static_assert(sizeof(TSFixedArray_C2Vector) == 0xC);
    static_assert(offsetof(TSGrowableArray_C2Vector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_C2Vector) == 0x10);
    static_assert(offsetof(TSBaseArray_C3Vector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_C3Vector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_C3Vector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_C3Vector) == 0xC);
    static_assert(sizeof(TSFixedArray_C3Vector) == 0xC);
    static_assert(offsetof(TSGrowableArray_C3Vector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_C3Vector) == 0x10);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxPushedRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxPushedRenderState) == 0xC);
    static_assert(offsetof(TSGrowableArray_CGxPushedRenderState, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CGxPushedRenderState) == 0x10);
    static_assert(offsetof(TSBaseArray_CImVector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CImVector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CImVector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CImVector) == 0xC);
    static_assert(sizeof(TSFixedArray_CImVector) == 0xC);
    static_assert(offsetof(TSGrowableArray_CImVector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CImVector) == 0x10);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_EGxRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_EGxRenderState) == 0xC);
    static_assert(offsetof(TSGrowableArray_EGxRenderState, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_EGxRenderState) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedint, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedint, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedint, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedint) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedint) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedint, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedint) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedshort) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedshort) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedshort, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedshort) == 0x10);
    static_assert(offsetof(TSLink_CGxShader, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxShader, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxShader) == 0x8);
    static_assert(offsetof(TSList_CGxShader_TSGetExplicitLink_CGxShader, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxShader_TSGetExplicitLink_CGxShader, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxShader_TSGetExplicitLink_CGxShader) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxShader_572662307) == 0xC);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_TSExplicitList_CGxShader) == 0xC);
    static_assert(sizeof(TSFixedArray_TSExplicitList_CGxShader) == 0xC);
    static_assert(offsetof(TSGrowableArray_TSExplicitList_CGxShader, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_TSExplicitList_CGxShader) == 0x10);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, vftable) == 0x0);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_fulllist) == 0x4);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_fullnessIndicator) == 0x10);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_slotlistarray) == 0x14);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_slotmask) == 0x24);
    static_assert(sizeof(TSHashTable_CGxShader_HASHKEY_STRI) == 0x28);
    static_assert(offsetof(TSList_CGxBuf_TSGetLink_CGxBuf, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxBuf_TSGetLink_CGxBuf, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxBuf_TSGetLink_CGxBuf) == 0xC);
    static_assert(offsetof(TSLink_CGxPool, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxPool, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxPool) == 0x8);
    static_assert(offsetof(TSList_CGxPool_TSGetLink_CGxPool, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxPool_TSGetLink_CGxPool, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxPool_TSGetLink_CGxPool) == 0xC);
    static_assert(offsetof(CGxDevice, vftable) == 0x0);
    static_assert(offsetof(CGxDevice, m_pushedStates) == 0x4);
    static_assert(offsetof(CGxDevice, m_stackOffsets) == 0x14);
    static_assert(offsetof(CGxDevice, m_dirtyStates) == 0x24);
    static_assert(offsetof(CGxDevice, m_primType) == 0x34);
    static_assert(offsetof(CGxDevice, m_indexLocked) == 0x38);
    static_assert(offsetof(CGxDevice, m_vertexLocked) == 0x3C);
    static_assert(offsetof(CGxDevice, m_inBeginEnd) == 0x40);
    static_assert(offsetof(CGxDevice, m_primVertex) == 0x44);
    static_assert(offsetof(CGxDevice, m_primTexCoord) == 0x50);
    static_assert(offsetof(CGxDevice, m_primNormal) == 0x90);
    static_assert(offsetof(CGxDevice, m_primColor) == 0x9C);
    static_assert(offsetof(CGxDevice, m_primVertexArray) == 0xA0);
    static_assert(offsetof(CGxDevice, m_primTexCoordArray) == 0xB0);
    static_assert(offsetof(CGxDevice, m_primNormalArray) == 0x130);
    static_assert(offsetof(CGxDevice, m_primColorArray) == 0x140);
    static_assert(offsetof(CGxDevice, m_primIndexArray) == 0x150);
    static_assert(offsetof(CGxDevice, m_primMask) == 0x160);
    static_assert(offsetof(CGxDevice, m_defWindowRect) == 0x164);
    static_assert(offsetof(CGxDevice, m_curWindowRect) == 0x174);
    static_assert(offsetof(CGxDevice, m_api) == 0x1B4);
    static_assert(offsetof(CGxDevice, m_cpuFeatures) == 0x1B8);
    static_assert(offsetof(CGxDevice, m_format) == 0x1BC);
    static_assert(offsetof(CGxDevice, m_caps) == 0x214);
    static_assert(offsetof(CGxDevice, m_baseMipLevel) == 0x350);
    static_assert(offsetof(CGxDevice, m_gammaRamp) == 0x354);
    static_assert(offsetof(CGxDevice, m_systemGammaRamp) == 0x954);
    static_assert(offsetof(CGxDevice, m_windowProc) == 0xF54);
    static_assert(offsetof(CGxDevice, m_context) == 0xF58);
    static_assert(offsetof(CGxDevice, m_intF5C) == 0xF5C);
    static_assert(offsetof(CGxDevice, m_windowVisible) == 0xF60);
    static_assert(offsetof(CGxDevice, m_windowFocus) == 0xF64);
    static_assert(offsetof(CGxDevice, m_frameCount) == 0xF68);
    static_assert(offsetof(CGxDevice, m_viewportDirty) == 0xF6C);
    static_assert(offsetof(CGxDevice, m_viewport) == 0xF70);
    static_assert(offsetof(CGxDevice, m_projection) == 0xF88);
    static_assert(offsetof(CGxDevice, m_projNative) == 0xFC8);
    static_assert(offsetof(CGxDevice, m_xforms) == 0x1008);
    static_assert(offsetof(CGxDevice, m_texGen) == 0x1C10);
    static_assert(offsetof(CGxDevice, m_clipPlaneMask) == 0x24D0);
    static_assert(offsetof(CGxDevice, m_clipPlane) == 0x24D4);
    static_assert(offsetof(CGxDevice, m_scissorRectDirty) == 0x2534);
    static_assert(offsetof(CGxDevice, m_scissorRect) == 0x2538);
    static_assert(offsetof(CGxDevice, m_lights) == 0x2548);
    static_assert(offsetof(CGxDevice, m_shaderList) == 0x2668);
    static_assert(offsetof(CGxDevice, m_appMasterEnables) == 0x2758);
    static_assert(offsetof(CGxDevice, m_hwMasterEnables) == 0x275C);
    static_assert(offsetof(CGxDevice, m_poolList) == 0x2760);
    static_assert(offsetof(CGxDevice, m_bufList) == 0x276C);
    static_assert(offsetof(CGxDevice, m_bufLocked) == 0x2778);
    static_assert(offsetof(CGxDevice, m_vertexPool) == 0x2780);
    static_assert(offsetof(CGxDevice, m_indexPool) == 0x2784);
    static_assert(offsetof(CGxDevice, m_streamBufs) == 0x2788);
    static_assert(offsetof(CGxDevice, m_primVertexFormatAttrib) == 0x2790);
    static_assert(offsetof(CGxDevice, m_primVertexFormatBuf) == 0x2870);
    static_assert(offsetof(CGxDevice, m_primVertexMask) == 0x28A8);
    static_assert(offsetof(CGxDevice, m_primVertexDirty) == 0x28AC);
    static_assert(offsetof(CGxDevice, m_primVertexFormat) == 0x28B0);
    static_assert(offsetof(CGxDevice, m_primVertexBuf) == 0x28B4);
    static_assert(offsetof(CGxDevice, m_primVertexSize) == 0x28B8);
    static_assert(offsetof(CGxDevice, m_primIndexBuf) == 0x28BC);
    static_assert(offsetof(CGxDevice, m_primIndexDirty) == 0x28C0);
    static_assert(offsetof(CGxDevice, m_emergencyMem) == 0x28C4);
    static_assert(offsetof(CGxDevice, m_appRenderStates) == 0x28EC);
    static_assert(offsetof(CGxDevice, m_hwRenderStates) == 0x28F8);
    static_assert(offsetof(CGxDevice, m_textures) == 0x2904);
    static_assert(offsetof(CGxDevice, m_textureTarget) == 0x2910);
    static_assert(offsetof(CGxDevice, m_queryList) == 0x2928);
    static_assert(offsetof(CGxDevice, m_scrShotClick) == 0x2934);
    static_assert(offsetof(CGxDevice, m_scrShotWidth) == 0x2938);
    static_assert(offsetof(CGxDevice, m_scrShotHeight) == 0x293C);
    static_assert(offsetof(CGxDevice, m_scrShotPixels) == 0x2940);
    static_assert(offsetof(CGxDevice, m_cursorVisible) == 0x2950);
    static_assert(offsetof(CGxDevice, m_hwCursor) == 0x2954);
    static_assert(offsetof(CGxDevice, m_cursorHotspotX) == 0x2958);
    static_assert(offsetof(CGxDevice, m_cursorHotspotY) == 0x295C);
    static_assert(offsetof(CGxDevice, m_cursor) == 0x2960);
    static_assert(offsetof(CGxDevice, m_cursorTexture) == 0x3960);
    static_assert(offsetof(CGxDevice, m_cursorDepth) == 0x3964);
    static_assert(sizeof(CGxDevice) == 0x3968);
    static_assert(sizeof(CGxTexFlags) == 0x4);
    static_assert(offsetof(CiRect, minY) == 0x0);
    static_assert(offsetof(CiRect, minX) == 0x4);
    static_assert(offsetof(CiRect, maxY) == 0x8);
    static_assert(offsetof(CiRect, maxX) == 0xC);
    static_assert(sizeof(CiRect) == 0x10);
    static_assert(offsetof(CGxTex, m_updateRect) == 0x0);
    static_assert(offsetof(CGxTex, m_updatePlaneMin) == 0x10);
    static_assert(offsetof(CGxTex, m_updatePlaneMax) == 0x12);
    static_assert(offsetof(CGxTex, m_width) == 0x14);
    static_assert(offsetof(CGxTex, m_height) == 0x18);
    static_assert(offsetof(CGxTex, m_depth) == 0x1C);
    static_assert(offsetof(CGxTex, m_target) == 0x20);
    static_assert(offsetof(CGxTex, m_format) == 0x24);
    static_assert(offsetof(CGxTex, m_dataFormat) == 0x28);
    static_assert(offsetof(CGxTex, m_flags) == 0x2C);
    static_assert(offsetof(CGxTex, m_userArg) == 0x30);
    static_assert(offsetof(CGxTex, m_userFunc) == 0x34);
    static_assert(offsetof(CGxTex, m_apiSpecificData) == 0x38);
    static_assert(offsetof(CGxTex, m_apiSpecificData2) == 0x3C);
    static_assert(offsetof(CGxTex, m_link) == 0x40);
    static_assert(offsetof(CGxTex, m_link2) == 0x48);
    static_assert(offsetof(CGxTex, m_lastUsedFrame) == 0x50);
    static_assert(offsetof(CGxTex, unused_0054) == 0x54);
    static_assert(offsetof(CGxTex, m_char58) == 0x58);
    static_assert(offsetof(CGxTex, m_char59) == 0x59);
    static_assert(offsetof(CGxTex, m_needsUpdate) == 0x5A);
    static_assert(offsetof(CGxTex, m_needsCreation) == 0x5B);
    static_assert(offsetof(CGxTex, m_needsFlagUpdate) == 0x5C);
    static_assert(offsetof(CGxTex, m_char5D) == 0x5D);
    static_assert(offsetof(CGxTex, m_pad) == 0x5E);
    static_assert(sizeof(CGxTex) == 0x60);
    static_assert(offsetof(CGxVertexPNC, m_position) == 0x0);
    static_assert(offsetof(CGxVertexPNC, m_normal) == 0xC);
    static_assert(offsetof(CGxVertexPNC, m_color) == 0x18);
    static_assert(sizeof(CGxVertexPNC) == 0x1C);
    static_assert(offsetof(CGxVertexPNC2T2, m_position) == 0x0);
    static_assert(offsetof(CGxVertexPNC2T2, m_normal) == 0xC);
    static_assert(offsetof(CGxVertexPNC2T2, m_color) == 0x18);
    static_assert(offsetof(CGxVertexPNC2T2, m_texture) == 0x20);
    static_assert(sizeof(CGxVertexPNC2T2) == 0x30);
    static_assert(offsetof(CGxVertexPNCT, m_position) == 0x0);
    static_assert(offsetof(CGxVertexPNCT, m_normal) == 0xC);
    static_assert(offsetof(CGxVertexPNCT, m_color) == 0x18);
    static_assert(offsetof(CGxVertexPNCT, m_texture) == 0x1C);
    static_assert(sizeof(CGxVertexPNCT) == 0x24);
    static_assert(offsetof(CHandleObject, vftable) == 0x0);
    static_assert(offsetof(CHandleObject, m_refcount) == 0x4);
    static_assert(sizeof(CHandleObject) == 0x8);
    static_assert(offsetof(CM2Light, m_scene) == 0x0);
    static_assert(offsetof(CM2Light, m_stamp) == 0x4);
    static_assert(offsetof(CM2Light, m_type) == 0x8);
    static_assert(offsetof(CM2Light, m_pos) == 0xC);
    static_assert(offsetof(CM2Light, m_viewPos) == 0x18);
    static_assert(offsetof(CM2Light, m_dir) == 0x24);
    static_assert(offsetof(CM2Light, m_ambColor) == 0x30);
    static_assert(offsetof(CM2Light, m_dirColor) == 0x3C);
    static_assert(offsetof(CM2Light, m_specColor) == 0x48);
    static_assert(offsetof(CM2Light, m_constantAttenuation) == 0x54);
    static_assert(offsetof(CM2Light, m_linearAttenuation) == 0x58);
    static_assert(offsetof(CM2Light, m_quadraticAttenuation) == 0x5C);
    static_assert(offsetof(CM2Light, m_visible) == 0x60);
    static_assert(offsetof(CM2Light, m_lightPrev) == 0x64);
    static_assert(offsetof(CM2Light, m_lightNext) == 0x68);
    static_assert(sizeof(CM2Light) == 0x6C);
    static_assert(offsetof(CM2Lighting, m_scene) == 0x0);
    static_assert(offsetof(CM2Lighting, m_sphere4) == 0x4);
    static_assert(offsetof(CM2Lighting, m_flags) == 0x14);
    static_assert(offsetof(CM2Lighting, m_vector18) == 0x18);
    static_assert(offsetof(CM2Lighting, m_vector24) == 0x24);
    static_assert(offsetof(CM2Lighting, m_vector30) == 0x30);
    static_assert(offsetof(CM2Lighting, m_vector3C) == 0x3C);
    static_assert(offsetof(CM2Lighting, m_vector48) == 0x48);
    static_assert(offsetof(CM2Lighting, m_sunAmbient) == 0x54);
    static_assert(offsetof(CM2Lighting, m_sunDiffuse) == 0x60);
    static_assert(offsetof(CM2Lighting, m_sunSpecular) == 0x6C);
    static_assert(offsetof(CM2Lighting, m_sunDir) == 0x78);
    static_assert(offsetof(CM2Lighting, m_lights) == 0x84);
    static_assert(offsetof(CM2Lighting, m_lightDist) == 0x94);
    static_assert(offsetof(CM2Lighting, m_lightCount) == 0xA4);
    static_assert(offsetof(CM2Lighting, m_fogStart) == 0xA8);
    static_assert(offsetof(CM2Lighting, m_fogEnd) == 0xAC);
    static_assert(offsetof(CM2Lighting, m_fogScale) == 0xB0);
    static_assert(offsetof(CM2Lighting, m_fogDensity) == 0xB4);
    static_assert(offsetof(CM2Lighting, m_fogColor) == 0xB8);
    static_assert(offsetof(CM2Lighting, m_liquidPlane) == 0xC4);
    static_assert(sizeof(CM2Lighting) == 0xD4);
    static_assert(offsetof(TSLink_CMapAreaLow, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapAreaLow, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapAreaLow) == 0x8);
    static_assert(offsetof(CMapAreaLow, m_objectIndex) == 0x0);
    static_assert(offsetof(CMapAreaLow, m_bbox) == 0x4);
    static_assert(offsetof(CMapAreaLow, m_sphere) == 0x1C);
    static_assert(offsetof(CMapAreaLow, m_topLeft) == 0x2C);
    static_assert(offsetof(CMapAreaLow, m_index) == 0x38);
    static_assert(offsetof(CMapAreaLow, m_indexCount) == 0x40);
    static_assert(offsetof(CMapAreaLow, m_heights) == 0x44);
    static_assert(offsetof(CMapAreaLow, m_holes) == 0x48);
    static_assert(offsetof(CMapAreaLow, m_horizonLink) == 0x4C);
    static_assert(offsetof(CMapAreaLow, m_block) == 0x54);
    static_assert(offsetof(CMapAreaLow, m_flags) == 0x58);
    static_assert(sizeof(CMapAreaLow) == 0x5C);
    static_assert(offsetof(TSLink_CMapBaseObjLink, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapBaseObjLink, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapBaseObjLink) == 0x8);
    static_assert(offsetof(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapBaseObjLink_TSGetExplicitLink_CMapBaseObjLink) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapBaseObjLink_20) == 0xC);
    static_assert(offsetof(TSLink_CMapBaseObj, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapBaseObj, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapBaseObj) == 0x8);
    static_assert(offsetof(CMapBaseObj, vftable) == 0x0);
    static_assert(offsetof(CMapBaseObj, m_objectIndex) == 0x4);
    static_assert(offsetof(CMapBaseObj, m_type) == 0x8);
    static_assert(offsetof(CMapBaseObj, m_refCount) == 0xA);
    static_assert(offsetof(CMapBaseObj, m_flags) == 0xC);
    static_assert(offsetof(CMapBaseObj, m_lameAssLink) == 0x10);
    static_assert(offsetof(CMapBaseObj, m_parentLinkList) == 0x18);
    static_assert(sizeof(CMapBaseObj) == 0x24);
    static_assert(offsetof(CMapBaseObjLink, m_objectIndex) == 0x0);
    static_assert(offsetof(CMapBaseObjLink, m_owner) == 0x4);
    static_assert(offsetof(CMapBaseObjLink, m_ref) == 0x8);
    static_assert(offsetof(CMapBaseObjLink, m_refLink) == 0xC);
    static_assert(offsetof(CMapBaseObjLink, m_ownerLink) == 0x14);
    static_assert(sizeof(CMapBaseObjLink) == 0x1C);
    static_assert(offsetof(CMapStaticEntity, m_fadeLevel) == 0x24);
    static_assert(offsetof(CMapStaticEntity, m_culled) == 0x25);
    static_assert(offsetof(CMapStaticEntity, unused_0026) == 0x26);
    static_assert(offsetof(CMapStaticEntity, unused_0027) == 0x27);
    static_assert(offsetof(CMapStaticEntity, m_shadowStamps) == 0x28);
    static_assert(offsetof(CMapStaticEntity, unused_002B) == 0x2B);
    static_assert(offsetof(CMapStaticEntity, m_unkCounter) == 0x2C);
    static_assert(offsetof(CMapStaticEntity, m_distanceToCamera) == 0x30);
    static_assert(offsetof(CMapStaticEntity, m_model) == 0x34);
    static_assert(offsetof(CMapStaticEntity, m_sphere) == 0x38);
    static_assert(offsetof(CMapStaticEntity, m_bbox) == 0x48);
    static_assert(offsetof(CMapStaticEntity, m_vec2) == 0x60);
    static_assert(offsetof(CMapStaticEntity, m_position) == 0x6C);
    static_assert(offsetof(CMapStaticEntity, m_scale) == 0x78);
    static_assert(offsetof(CMapStaticEntity, m_staticFlags) == 0x7C);
    static_assert(offsetof(CMapStaticEntity, m_liquidHeight) == 0x80);
    static_assert(offsetof(CMapStaticEntity, m_m2AmbientColor) == 0x84);
    static_assert(offsetof(CMapStaticEntity, m_m2DiffuseColor) == 0x88);
    static_assert(offsetof(CMapStaticEntity, m_diffuseLightScale) == 0x8C);
    static_assert(sizeof(CMapStaticEntity) == 0x90);
    static_assert(offsetof(SESound, m_internal) == 0x0);
    static_assert(sizeof(SESound) == 0x4);
    static_assert(offsetof(TSLink_SE2SoundKitObject, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_SE2SoundKitObject, m_next) == 0x4);
    static_assert(sizeof(TSLink_SE2SoundKitObject) == 0x8);
    static_assert(offsetof(SE2SoundKitObject, m_link) == 0x0);
    static_assert(offsetof(SE2SoundKitObject, m_sound) == 0x8);
    static_assert(offsetof(SE2SoundKitObject, m_advancedId) == 0xC);
    static_assert(offsetof(SE2SoundKitObject, unused_0010) == 0x10);
    static_assert(sizeof(SE2SoundKitObject) == 0x14);
    static_assert(offsetof(HASHKEY_DWORD, m_key) == 0x0);
    static_assert(sizeof(HASHKEY_DWORD) == 0x4);
    static_assert(offsetof(TSLink_CMapDoodadDef, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapDoodadDef, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapDoodadDef) == 0x8);
    static_assert(offsetof(TSHashObject_CMapDoodadDef_HASHKEY_DWORD, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CMapDoodadDef_HASHKEY_DWORD, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CMapDoodadDef_HASHKEY_DWORD, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CMapDoodadDef_HASHKEY_DWORD, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CMapDoodadDef_HASHKEY_DWORD) == 0x18);
    static_assert(offsetof(WOWGUID, m_guid) == 0x0);
    static_assert(sizeof(WOWGUID) == 0x8);
    static_assert(offsetof(CMapDoodadDef, m_doodadDefLink) == 0xA8);
    static_assert(offsetof(CMapDoodadDef, m_cullPassStamp) == 0xB0);
    static_assert(offsetof(CMapDoodadDef, unused_00B4) == 0xB4);
    static_assert(offsetof(CMapDoodadDef, m_collisionGuid) == 0xB8);
    static_assert(offsetof(CMapDoodadDef, m_bboxDoodadDef) == 0xC0);
    static_assert(offsetof(CMapDoodadDef, m_mat) == 0xD8);
    static_assert(offsetof(CMapDoodadDef, m_identity) == 0x118);
    static_assert(offsetof(CMapDoodadDef, m_soundKitObject) == 0x158);
    static_assert(offsetof(CMapDoodadDef, m_doodadSet) == 0x16C);
    static_assert(offsetof(CMapDoodadDef, unused_016E) == 0x16E);
    static_assert(sizeof(CMapDoodadDef) == 0x170);
    static_assert(offsetof(CMapLight, m_position) == 0x24);
    static_assert(offsetof(CMapLight, m_bbox) == 0x30);
    static_assert(offsetof(CMapLight, m_sphere) == 0x48);
    static_assert(offsetof(CMapLight, m_light) == 0x58);
    static_assert(offsetof(CMapLight, unused_00C4) == 0xC4);
    static_assert(offsetof(CMapLight, m_radius) == 0xC8);
    static_assert(offsetof(CMapLight, unk_00CC) == 0xCC);
    static_assert(offsetof(CMapLight, unused_00D0) == 0xD0);
    static_assert(offsetof(CMapLight, unk_00D1) == 0xD1);
    static_assert(offsetof(CMapLight, unused_00D2) == 0xD2);
    static_assert(offsetof(CMapLight, unused_00D3) == 0xD3);
    static_assert(sizeof(CMapLight) == 0xD4);
    static_assert(offsetof(CMapObjIndex, m_objectIndex) == 0x0);
    static_assert(sizeof(CMapObjIndex) == 0x4);
    static_assert(offsetof(TSLink_CMapObjGroup, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObjGroup, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObjGroup) == 0x8);
    static_assert(offsetof(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapObjGroup_436) == 0xC);
    static_assert(sizeof(HASHKEY_NONE) == 0x1);
    static_assert(offsetof(TSLink_CMapObj, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObj, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObj) == 0x8);
    static_assert(offsetof(TSHashObject_CMapObj_HASHKEY_NONE, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CMapObj_HASHKEY_NONE, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CMapObj_HASHKEY_NONE, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CMapObj_HASHKEY_NONE, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CMapObj_HASHKEY_NONE) == 0x18);
    static_assert(offsetof(CMapObj, m_wmoName) == 0x1C);
    static_assert(offsetof(CMapObj, m_header) == 0x120);
    static_assert(offsetof(CMapObj, m_textureNameList) == 0x124);
    static_assert(offsetof(CMapObj, m_groupNameList) == 0x128);
    static_assert(offsetof(CMapObj, m_skybox) == 0x12C);
    static_assert(offsetof(CMapObj, m_groupInfo) == 0x130);
    static_assert(offsetof(CMapObj, m_portalVertexList) == 0x134);
    static_assert(offsetof(CMapObj, m_portalList) == 0x138);
    static_assert(offsetof(CMapObj, m_portalRefList) == 0x13C);
    static_assert(offsetof(CMapObj, m_visBlockVertList) == 0x140);
    static_assert(offsetof(CMapObj, m_visBlockList) == 0x144);
    static_assert(offsetof(CMapObj, m_lightList) == 0x148);
    static_assert(offsetof(CMapObj, m_doodadSetList) == 0x14C);
    static_assert(offsetof(CMapObj, m_doodadNameList) == 0x150);
    static_assert(offsetof(CMapObj, m_doodadDefList) == 0x154);
    static_assert(offsetof(CMapObj, m_fogList) == 0x158);
    static_assert(offsetof(CMapObj, m_convexVolumePlanes) == 0x15C);
    static_assert(offsetof(CMapObj, m_materialList) == 0x160);
    static_assert(offsetof(CMapObj, m_texturesSize) == 0x164);
    static_assert(offsetof(CMapObj, m_groupNameSize) == 0x168);
    static_assert(offsetof(CMapObj, m_groupInfoCount) == 0x16C);
    static_assert(offsetof(CMapObj, m_planeVertCount) == 0x170);
    static_assert(offsetof(CMapObj, m_portalsCount) == 0x174);
    static_assert(offsetof(CMapObj, m_portalRefCount) == 0x178);
    static_assert(offsetof(CMapObj, m_visBlockVertCount) == 0x17C);
    static_assert(offsetof(CMapObj, m_visBlockCount) == 0x180);
    static_assert(offsetof(CMapObj, m_ligtsCount) == 0x184);
    static_assert(offsetof(CMapObj, m_doodadSetCount) == 0x188);
    static_assert(offsetof(CMapObj, m_doodadNameSize) == 0x18C);
    static_assert(offsetof(CMapObj, m_doodadDefCount) == 0x190);
    static_assert(offsetof(CMapObj, m_fogsCount) == 0x194);
    static_assert(offsetof(CMapObj, m_convexVolumePlaneCount) == 0x198);
    static_assert(offsetof(CMapObj, m_materialsCount) == 0x19C);
    static_assert(offsetof(CMapObj, m_argbColor) == 0x1A0);
    static_assert(offsetof(CMapObj, unused_01A4) == 0x1A4);
    static_assert(offsetof(CMapObj, m_bbox) == 0x1A8);
    static_assert(offsetof(CMapObj, m_distToCamera) == 0x1C0);
    static_assert(offsetof(CMapObj, m_asyncLoadLink) == 0x1C4);
    static_assert(offsetof(CMapObj, m_pWmoData) == 0x1CC);
    static_assert(offsetof(CMapObj, m_wmoFileSize) == 0x1D0);
    static_assert(offsetof(CMapObj, m_refCount) == 0x1D4);
    static_assert(offsetof(CMapObj, m_flushTimer) == 0x1D8);
    static_assert(offsetof(CMapObj, m_asyncObject) == 0x1DC);
    static_assert(offsetof(CMapObj, m_isGroupLoaded) == 0x1E0);
    static_assert(offsetof(CMapObj, m_interiorGroupCount) == 0x1E4);
    static_assert(offsetof(CMapObj, unused_01E6) == 0x1E6);
    static_assert(offsetof(CMapObj, m_mapObjGroupList) == 0x1E8);
    static_assert(offsetof(CMapObj, m_mapObjGroupCount) == 0x1F4);
    static_assert(offsetof(CMapObj, m_mapObjGroupArray) == 0x1F8);
    static_assert(sizeof(CMapObj) == 0x9F8);
    static_assert(offsetof(TSCGrowableArray_CMapObjDefGroup_ptr_4, m_inline) == 0x0);
    static_assert(offsetof(TSCGrowableArray_CMapObjDefGroup_ptr_4, m_dynamic) == 0x0);
    static_assert(offsetof(TSCGrowableArray_CMapObjDefGroup_ptr_4, m_count) == 0x10);
    static_assert(sizeof(TSCGrowableArray_CMapObjDefGroup_ptr_4) == 0x14);
    static_assert(sizeof(TSExplicitList_CMapBaseObjLink_12) == 0xC);
    static_assert(offsetof(TSBaseArray_CMapLight_ptr, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CMapLight_ptr, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CMapLight_ptr, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CMapLight_ptr) == 0xC);
    static_assert(sizeof(TSFixedArray_CMapLight_ptr) == 0xC);
    static_assert(offsetof(TSGrowableArray_CMapLight_ptr, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CMapLight_ptr) == 0x10);
    static_assert(offsetof(TSLink_CMapObjDef, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObjDef, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObjDef) == 0x8);
    static_assert(offsetof(TSHashObject_CMapObjDef_HASHKEY_NONE, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CMapObjDef_HASHKEY_NONE, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CMapObjDef_HASHKEY_NONE, m_linktofull) == 0xC);
    static_assert(sizeof(TSHashObject_CMapObjDef_HASHKEY_NONE) == 0x18);
    static_assert(offsetof(CMapObjDef, m_position) == 0x3C);
    static_assert(offsetof(CMapObjDef, m_bbox) == 0x48);
    static_assert(offsetof(CMapObjDef, m_sphere) == 0x60);
    static_assert(offsetof(CMapObjDef, m_mat) == 0x70);
    static_assert(offsetof(CMapObjDef, m_invMat) == 0xB0);
    static_assert(offsetof(CMapObjDef, m_nameId) == 0xF0);
    static_assert(offsetof(CMapObjDef, m_owner) == 0xF4);
    static_assert(offsetof(CMapObjDef, unused_00F8) == 0xF8);
    static_assert(offsetof(CMapObjDef, m_unkFlags) == 0xFC);
    static_assert(offsetof(CMapObjDef, m_doodadSet) == 0x100);
    static_assert(offsetof(CMapObjDef, m_nameSet) == 0x104);
    static_assert(offsetof(CMapObjDef, unused_0108) == 0x108);
    static_assert(offsetof(CMapObjDef, m_horizonLink) == 0x10C);
    static_assert(offsetof(CMapObjDef, m_mapObjDefGroupLinkList) == 0x114);
    static_assert(offsetof(CMapObjDef, m_defGroups) == 0x120);
    static_assert(offsetof(CMapObjDef, m_lightsArray) == 0x134);
    static_assert(offsetof(CMapObjDef, m_argbColor) == 0x144);
    static_assert(offsetof(CMapObjDef, m_objectGuid) == 0x148);
    static_assert(offsetof(CMapObjDef, m_doodadSetOverrides) == 0x150);
    static_assert(offsetof(CMapObjDef, unused_0156) == 0x156);
    static_assert(sizeof(CMapObjDef) == 0x158);
    static_assert(offsetof(TSLink_CWFrustum, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CWFrustum, m_next) == 0x4);
    static_assert(sizeof(TSLink_CWFrustum) == 0x8);
    static_assert(offsetof(TSList_CWFrustum_TSGetExplicitLink_CWFrustum, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CWFrustum_TSGetExplicitLink_CWFrustum, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CWFrustum_TSGetExplicitLink_CWFrustum) == 0xC);
    static_assert(sizeof(TSExplicitList_CWFrustum_244) == 0xC);
    static_assert(offsetof(TSLink_CMapObjDefGroup, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObjDefGroup, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObjDefGroup) == 0x8);
    static_assert(offsetof(CMapObjDefGroup, m_bbox) == 0x24);
    static_assert(offsetof(CMapObjDefGroup, m_sphere) == 0x3C);
    static_assert(offsetof(CMapObjDefGroup, m_distanceToCamera) == 0x4C);
    static_assert(offsetof(CMapObjDefGroup, m_groupNum) == 0x50);
    static_assert(offsetof(CMapObjDefGroup, m_unkFlags) == 0x54);
    static_assert(offsetof(CMapObjDefGroup, unused_0058) == 0x58);
    static_assert(offsetof(CMapObjDefGroup, m_ambientColor) == 0x5C);
    static_assert(offsetof(CMapObjDefGroup, m_subzoneName) == 0x60);
    static_assert(offsetof(CMapObjDefGroup, unused_0064) == 0x64);
    static_assert(offsetof(CMapObjDefGroup, m_liquidInstance) == 0x68);
    static_assert(offsetof(CMapObjDefGroup, m_frustumList) == 0x6C);
    static_assert(offsetof(CMapObjDefGroup, m_doodadDefLinkList) == 0x78);
    static_assert(offsetof(CMapObjDefGroup, m_entityLinkList) == 0x84);
    static_assert(offsetof(CMapObjDefGroup, m_lightLinkList) == 0x90);
    static_assert(offsetof(CMapObjDefGroup, m_unkLinkList) == 0x9C);
    static_assert(offsetof(CMapObjDefGroup, m_sortEntryLink) == 0xA8);
    static_assert(offsetof(CMapObjDefGroup, m_sortTableLink) == 0xB0);
    static_assert(offsetof(CMapObjDefGroup, m_liquidLink) == 0xB8);
    static_assert(sizeof(CMapObjDefGroup) == 0xC0);
    static_assert(offsetof(TSLink_CMapObjOccluder, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObjOccluder, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObjOccluder) == 0x8);
    static_assert(offsetof(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObjOccluder_TSGetExplicitLink_CMapObjOccluder) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapObjOccluder_28) == 0xC);
    static_assert(offsetof(CMapObjGroup, m_objectIndex) == 0x0);
    static_assert(offsetof(CMapObjGroup, m_vertsBlock) == 0x4);
    static_assert(offsetof(CMapObjGroup, m_transparencyVertsBlock) == 0x8);
    static_assert(offsetof(CMapObjGroup, m_indicesBlock) == 0xC);
    static_assert(offsetof(CMapObjGroup, m_liquidVertsBlock) == 0x10);
    static_assert(offsetof(CMapObjGroup, m_liquidIndicesBlock) == 0x14);
    static_assert(offsetof(CMapObjGroup, m_timer) == 0x18);
    static_assert(offsetof(CMapObjGroup, m_liquidVertArray) == 0x1C);
    static_assert(offsetof(CMapObjGroup, m_liquidBatch) == 0x20);
    static_assert(offsetof(CMapObjGroup, m_flags) == 0x30);
    static_assert(offsetof(CMapObjGroup, m_bbox) == 0x34);
    static_assert(offsetof(CMapObjGroup, m_distToCamera) == 0x4C);
    static_assert(offsetof(CMapObjGroup, m_portalStart) == 0x50);
    static_assert(offsetof(CMapObjGroup, m_portalCount) == 0x54);
    static_assert(offsetof(CMapObjGroup, m_fogs) == 0x58);
    static_assert(offsetof(CMapObjGroup, m_transparencyBatchesCount) == 0x5C);
    static_assert(offsetof(CMapObjGroup, m_intBatchCount) == 0x5E);
    static_assert(offsetof(CMapObjGroup, m_extBatchCount) == 0x60);
    static_assert(offsetof(CMapObjGroup, unused_0062) == 0x62);
    static_assert(offsetof(CMapObjGroup, m_cAaBspNodePtr1) == 0x64);
    static_assert(offsetof(CMapObjGroup, m_unkFlags) == 0xCC);
    static_assert(offsetof(CMapObjGroup, unused_00D0) == 0xD0);
    static_assert(offsetof(CMapObjGroup, m_minimapTag) == 0xD4);
    static_assert(offsetof(CMapObjGroup, m_groupName) == 0xD8);
    static_assert(offsetof(CMapObjGroup, m_polyList) == 0xDC);
    static_assert(offsetof(CMapObjGroup, m_indices) == 0xE0);
    static_assert(offsetof(CMapObjGroup, m_stripIndices) == 0xE4);
    static_assert(offsetof(CMapObjGroup, m_vertexList) == 0xE8);
    static_assert(offsetof(CMapObjGroup, m_normalList) == 0xEC);
    static_assert(offsetof(CMapObjGroup, m_textureVertexList) == 0xF0);
    static_assert(offsetof(CMapObjGroup, m_textureVertexList2) == 0xF4);
    static_assert(offsetof(CMapObjGroup, m_batchList) == 0xF8);
    static_assert(offsetof(CMapObjGroup, m_stripBatches) == 0xFC);
    static_assert(offsetof(CMapObjGroup, m_lightRefList) == 0x100);
    static_assert(offsetof(CMapObjGroup, m_doodadRefList) == 0x104);
    static_assert(offsetof(CMapObjGroup, m_colorVertexList) == 0x108);
    static_assert(offsetof(CMapObjGroup, m_colorVertexListExtra) == 0x10C);
    static_assert(offsetof(CMapObjGroup, m_liquidVBRefCount) == 0x110);
    static_assert(offsetof(CMapObjGroup, m_liquidVerts) == 0x114);
    static_assert(offsetof(CMapObjGroup, m_liquidTiles) == 0x11C);
    static_assert(offsetof(CMapObjGroup, m_liquidCorner) == 0x124);
    static_assert(offsetof(CMapObjGroup, m_liquidMaterialId) == 0x130);
    static_assert(offsetof(CMapObjGroup, unused_0132) == 0x132);
    static_assert(offsetof(CMapObjGroup, m_liquidVertexList) == 0x134);
    static_assert(offsetof(CMapObjGroup, m_liquidTileList) == 0x138);
    static_assert(offsetof(CMapObjGroup, m_liquidHeight) == 0x13C);
    static_assert(offsetof(CMapObjGroup, m_liquidMaxHeight) == 0x140);
    static_assert(offsetof(CMapObjGroup, m_liquidType) == 0x144);
    static_assert(offsetof(CMapObjGroup, m_numSharedTiles) == 0x148);
    static_assert(offsetof(CMapObjGroup, unused_014C) == 0x14C);
    static_assert(offsetof(CMapObjGroup, m_polyListSize) == 0x150);
    static_assert(offsetof(CMapObjGroup, m_indicesCount) == 0x154);
    static_assert(offsetof(CMapObjGroup, m_stripIndexCount) == 0x158);
    static_assert(offsetof(CMapObjGroup, m_vertexListCount) == 0x15C);
    static_assert(offsetof(CMapObjGroup, m_normalListCount) == 0x160);
    static_assert(offsetof(CMapObjGroup, m_textureVertexListCount) == 0x164);
    static_assert(offsetof(CMapObjGroup, m_textureVertexList2Count) == 0x168);
    static_assert(offsetof(CMapObjGroup, m_batchListCount) == 0x16C);
    static_assert(offsetof(CMapObjGroup, m_lightRefListCount) == 0x170);
    static_assert(offsetof(CMapObjGroup, m_doodadRefListCount) == 0x174);
    static_assert(offsetof(CMapObjGroup, m_colorVertexListSize) == 0x178);
    static_assert(offsetof(CMapObjGroup, m_colorVertexListExtraSize) == 0x17C);
    static_assert(offsetof(CMapObjGroup, m_wmoGroupId) == 0x180);
    static_assert(offsetof(CMapObjGroup, m_filePtr) == 0x184);
    static_assert(offsetof(CMapObjGroup, m_fileSize) == 0x188);
    static_assert(offsetof(CMapObjGroup, m_parent) == 0x18C);
    static_assert(offsetof(CMapObjGroup, unused_0190) == 0x190);
    static_assert(offsetof(CMapObjGroup, m_asyncObjPtr) == 0x194);
    static_assert(offsetof(CMapObjGroup, m_unkLoadedFlag) == 0x198);
    static_assert(offsetof(CMapObjGroup, m_indexMin) == 0x19C);
    static_assert(offsetof(CMapObjGroup, m_indexMax) == 0x1A0);
    static_assert(offsetof(CMapObjGroup, m_vertexMin) == 0x1A4);
    static_assert(offsetof(CMapObjGroup, m_vertexMax) == 0x1A6);
    static_assert(offsetof(CMapObjGroup, m_occluderList) == 0x1A8);
    static_assert(offsetof(CMapObjGroup, m_asyncLoadLink) == 0x1B4);
    static_assert(sizeof(CMapObjGroup) == 0x1BC);
    static_assert(offsetof(TSLink_CMapObjGroup_VertArray, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapObjGroup_VertArray, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapObjGroup_VertArray) == 0x8);
    static_assert(offsetof(CMapObjGroup_VertArray, m_link) == 0x0);
    static_assert(offsetof(CMapObjGroup_VertArray, m_verts) == 0x8);
    static_assert(sizeof(CMapObjGroup_VertArray) == 0x14);
    static_assert(offsetof(CMapObjOccluder, m_memHandle) == 0x0);
    static_assert(offsetof(CMapObjOccluder, m_start) == 0x4);
    static_assert(offsetof(CMapObjOccluder, m_end) == 0x10);
    static_assert(offsetof(CMapObjOccluder, m_link) == 0x1C);
    static_assert(sizeof(CMapObjOccluder) == 0x24);
    static_assert(offsetof(HASHKEY_STR, m_str) == 0x0);
    static_assert(sizeof(HASHKEY_STR) == 0x4);
    static_assert(sizeof(HASHKEY_STRI) == 0x4);
    static_assert(offsetof(TSLink_CShaderEffect, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CShaderEffect, m_next) == 0x4);
    static_assert(sizeof(TSLink_CShaderEffect) == 0x8);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CShaderEffect_HASHKEY_STRI) == 0x18);
    static_assert(offsetof(CShaderEffect, m_fixedFuncPassCount) == 0x18);
    static_assert(offsetof(CShaderEffect, m_colorOps) == 0x1C);
    static_assert(offsetof(CShaderEffect, m_alphaOps) == 0x24);
    static_assert(offsetof(CShaderEffect, m_vertexShaders) == 0x2C);
    static_assert(offsetof(CShaderEffect, m_pixelShaders) == 0x194);
    static_assert(sizeof(CShaderEffect) == 0x1D4);
    static_assert(offsetof(TSLink_CChunkLiquid, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CChunkLiquid, m_next) == 0x4);
    static_assert(sizeof(TSLink_CChunkLiquid) == 0x8);
    static_assert(offsetof(TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CChunkLiquid_TSGetExplicitLink_CChunkLiquid) == 0xC);
    static_assert(offsetof(TSLink_CMapChunk, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapChunk, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapChunk) == 0x8);
    static_assert(offsetof(TSList_CMapChunk_TSGetExplicitLink_CMapChunk, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapChunk_TSGetExplicitLink_CMapChunk, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapChunk_TSGetExplicitLink_CMapChunk) == 0xC);
    static_assert(offsetof(TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapDoodadDef_TSGetExplicitLink_CMapDoodadDef) == 0xC);
    static_assert(offsetof(TSLink_CMapEntity, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapEntity, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapEntity) == 0x8);
    static_assert(offsetof(TSList_CMapEntity_TSGetExplicitLink_CMapEntity, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapEntity_TSGetExplicitLink_CMapEntity, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapEntity_TSGetExplicitLink_CMapEntity) == 0xC);
    static_assert(offsetof(TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObjDefGroup_TSGetExplicitLink_CMapObjDefGroup) == 0xC);
    static_assert(offsetof(TSLink_CWorldAntiOccluder, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CWorldAntiOccluder, m_next) == 0x4);
    static_assert(sizeof(TSLink_CWorldAntiOccluder) == 0x8);
    static_assert(offsetof(TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CWorldAntiOccluder_TSGetExplicitLink_CWorldAntiOccluder) == 0xC);
    static_assert(offsetof(TSLink_CWorldOccluder, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CWorldOccluder, m_next) == 0x4);
    static_assert(sizeof(TSLink_CWorldOccluder) == 0x8);
    static_assert(offsetof(TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CWorldOccluder_TSGetExplicitLink_CWorldOccluder) == 0xC);
    static_assert(offsetof(TSLink_void, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_void, m_next) == 0x4);
    static_assert(sizeof(TSLink_void) == 0x8);
    static_assert(offsetof(TSList_void_TSGetLink_void, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_void_TSGetLink_void, m_terminator) == 0x4);
    static_assert(sizeof(TSList_void_TSGetLink_void) == 0xC);
    static_assert(offsetof(CSortEntry, m_mapChunkList) == 0x0);
    static_assert(offsetof(CSortEntry, m_exteriorGroupList) == 0xC);
    static_assert(offsetof(CSortEntry, m_entityList) == 0x18);
    static_assert(offsetof(CSortEntry, m_doodadDefList) == 0x24);
    static_assert(offsetof(CSortEntry, m_liquidList) == 0x30);
    static_assert(offsetof(CSortEntry, m_occluderList) == 0x3C);
    static_assert(offsetof(CSortEntry, m_antiOccluderList) == 0x48);
    static_assert(offsetof(CSortEntry, m_holedChunkList) == 0x54);
    static_assert(offsetof(CSortEntry, m_unkList9) == 0x60);
    static_assert(sizeof(CSortEntry) == 0x6C);
    static_assert(offsetof(TSLink_CMapRenderChunk, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CMapRenderChunk, m_next) == 0x4);
    static_assert(sizeof(TSLink_CMapRenderChunk) == 0x8);
    static_assert(offsetof(TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapRenderChunk_TSGetExplicitLink_CMapRenderChunk) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapRenderChunk_0) == 0xC);
    static_assert(offsetof(TSLink_CDetailDoodadInst, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CDetailDoodadInst, m_next) == 0x4);
    static_assert(sizeof(TSLink_CDetailDoodadInst) == 0x8);
    static_assert(offsetof(TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CDetailDoodadInst_TSGetExplicitLink_CDetailDoodadInst) == 0xC);
    static_assert(offsetof(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapAreaLow_TSGetExplicitLink_CMapAreaLow) == 0xC);
    static_assert(offsetof(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObjDef_TSGetExplicitLink_CMapObjDef) == 0xC);
    static_assert(offsetof(CSortTable, m_table) == 0x0);
    static_assert(offsetof(CSortTable, m_bucketPlanes) == 0x1B00);
    static_assert(offsetof(CSortTable, m_pendingExteriorGroupList) == 0x1F00);
    static_assert(offsetof(CSortTable, m_detailDoodadInstList) == 0x1F0C);
    static_assert(offsetof(CSortTable, m_renderChunkList) == 0x1F18);
    static_assert(offsetof(CSortTable, m_mapObjDefGroup) == 0x2038);
    static_assert(offsetof(CSortTable, m_interiorLiquidGroupList) == 0x2044);
    static_assert(offsetof(CSortTable, m_visibleEntityList) == 0x2050);
    static_assert(offsetof(CSortTable, m_culledEntityList) == 0x205C);
    static_assert(offsetof(CSortTable, m_visibleOccluderList) == 0x2068);
    static_assert(offsetof(CSortTable, m_horizonChunkList) == 0x2074);
    static_assert(offsetof(CSortTable, m_horizonMapObjList) == 0x2080);
    static_assert(sizeof(CSortTable) == 0x208C);
    static_assert(offsetof(TSLink_CStatus_STATUSENTRY, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CStatus_STATUSENTRY, m_next) == 0x4);
    static_assert(sizeof(TSLink_CStatus_STATUSENTRY) == 0x8);
    static_assert(offsetof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY) == 0xC);
    static_assert(sizeof(TSExplicitList_CStatus_STATUSENTRY_8) == 0xC);
    static_assert(offsetof(CStatus, vftable) == 0x0);
    static_assert(offsetof(CStatus, m_statusList) == 0x4);
    static_assert(offsetof(CStatus, m_highestSeverity) == 0x10);
    static_assert(sizeof(CStatus) == 0x14);
    static_assert(offsetof(HASHKEY_TEXTUREFILE, m_filename) == 0x0);
    static_assert(offsetof(HASHKEY_TEXTUREFILE, m_texFlags) == 0x4);
    static_assert(sizeof(HASHKEY_TEXTUREFILE) == 0xC);
    static_assert(offsetof(TSLink_CTexture, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CTexture, m_next) == 0x4);
    static_assert(sizeof(TSLink_CTexture) == 0x8);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE) == 0x20);
    static_assert(offsetof(CTexture, m_flags) == 0x28);
    static_assert(offsetof(CTexture, m_bestMip) == 0x2A);
    static_assert(offsetof(CTexture, m_alphaBits) == 0x2B);
    static_assert(offsetof(CTexture, m_status) == 0x2C);
    static_assert(offsetof(CTexture, m_asyncObject) == 0x40);
    static_assert(offsetof(CTexture, m_gxTex) == 0x44);
    static_assert(offsetof(CTexture, m_gxTexTarget) == 0x48);
    static_assert(offsetof(CTexture, m_gxWidth) == 0x4C);
    static_assert(offsetof(CTexture, m_gxHeight) == 0x4E);
    static_assert(offsetof(CTexture, m_gxTexFormat) == 0x50);
    static_assert(offsetof(CTexture, m_dataFormat) == 0x54);
    static_assert(offsetof(CTexture, m_gxTexFlags) == 0x58);
    static_assert(offsetof(CTexture, m_atlas) == 0x5C);
    static_assert(offsetof(CTexture, m_atlasBlockIndex) == 0x60);
    static_assert(offsetof(CTexture, m_link) == 0x64);
    static_assert(offsetof(CTexture, m_filename) == 0x6C);
    static_assert(sizeof(CTexture) == 0x170);
    static_assert(offsetof(CWFrustum, m_link) == 0xF4);
    static_assert(sizeof(CWFrustum) == 0xFC);
    static_assert(offsetof(DNFogInfo, m_color) == 0x0);
    static_assert(offsetof(DNFogInfo, m_start) == 0x4);
    static_assert(offsetof(DNFogInfo, m_end) == 0x8);
    static_assert(offsetof(DNFogInfo, m_density) == 0xC);
    static_assert(sizeof(DNFogInfo) == 0x10);
    static_assert(offsetof(DNLightState, m_dir) == 0x0);
    static_assert(offsetof(DNLightState, m_diffuse) == 0xC);
    static_assert(offsetof(DNLightState, m_ambient) == 0x10);
    static_assert(offsetof(DNLightState, m_mid0) == 0x14);
    static_assert(offsetof(DNLightState, m_mid1) == 0x18);
    static_assert(offsetof(DNLightState, m_desatR) == 0x1C);
    static_assert(offsetof(DNLightState, m_desatG) == 0x20);
    static_assert(offsetof(DNLightState, m_desatB) == 0x24);
    static_assert(offsetof(DNLightState, m_desatA) == 0x28);
    static_assert(sizeof(DNLightState) == 0x2C);
    static_assert(offsetof(DayNight::CurrentLight_SkyboxBlend, m_id) == 0x0);
    static_assert(offsetof(DayNight::CurrentLight_SkyboxBlend, m_weight) == 0x4);
    static_assert(sizeof(DayNight::CurrentLight_SkyboxBlend) == 0x8);
    static_assert(offsetof(DayNight::CurrentLight, m_ambient) == 0x0);
    static_assert(offsetof(DayNight::CurrentLight, m_diffuse) == 0x4);
    static_assert(offsetof(DayNight::CurrentLight, m_shadowOpacity) == 0x8);
    static_assert(offsetof(DayNight::CurrentLight, m_skyColors) == 0xC);
    static_assert(offsetof(DayNight::CurrentLight, m_sunCloudColors) == 0x24);
    static_assert(offsetof(DayNight::CurrentLight, m_waterColors) == 0x38);
    static_assert(offsetof(DayNight::CurrentLight, m_fogEnd) == 0x48);
    static_assert(offsetof(DayNight::CurrentLight, m_fogStartMul) == 0x4C);
    static_assert(offsetof(DayNight::CurrentLight, m_fogRate) == 0x50);
    static_assert(offsetof(DayNight::CurrentLight, m_highlightSky) == 0x54);
    static_assert(offsetof(DayNight::CurrentLight, m_glow) == 0x58);
    static_assert(offsetof(DayNight::CurrentLight, m_floatBand2) == 0x5C);
    static_assert(offsetof(DayNight::CurrentLight, m_cloudDensity) == 0x60);
    static_assert(offsetof(DayNight::CurrentLight, m_floatBand4) == 0x64);
    static_assert(offsetof(DayNight::CurrentLight, m_floatBand5) == 0x68);
    static_assert(offsetof(DayNight::CurrentLight, m_waterShallowAlpha) == 0x6C);
    static_assert(offsetof(DayNight::CurrentLight, m_waterDeepAlpha) == 0x70);
    static_assert(offsetof(DayNight::CurrentLight, m_oceanShallowAlpha) == 0x74);
    static_assert(offsetof(DayNight::CurrentLight, m_oceanDeepAlpha) == 0x78);
    static_assert(offsetof(DayNight::CurrentLight, m_skyboxes) == 0x7C);
    static_assert(offsetof(DayNight::CurrentLight, m_cloudTypeId) == 0x94);
    static_assert(offsetof(DayNight::CurrentLight, m_cloudWeight) == 0x98);
    static_assert(sizeof(DayNight::CurrentLight) == 0x9C);
    static_assert(offsetof(DayNight::DNInfo, m_timeOfDay) == 0x0);
    static_assert(offsetof(DayNight::DNInfo, m_dayProgression) == 0x4);
    static_assert(offsetof(DayNight::DNInfo, m_day) == 0x8);
    static_assert(offsetof(DayNight::DNInfo, m_playerPos) == 0xC);
    static_assert(offsetof(DayNight::DNInfo, m_cameraPos) == 0x18);
    static_assert(offsetof(DayNight::DNInfo, m_lightRefPos) == 0x24);
    static_assert(offsetof(DayNight::DNInfo, m_cameraDir) == 0x30);
    static_assert(offsetof(DayNight::DNInfo, m_faceAngle) == 0x3C);
    static_assert(offsetof(DayNight::DNInfo, m_farClip) == 0x40);
    static_assert(offsetof(DayNight::DNInfo, m_timeSec) == 0x44);
    static_assert(offsetof(DayNight::DNInfo, m_deltaSec) == 0x48);
    static_assert(offsetof(DayNight::DNInfo, m_weatherIntensity) == 0x4C);
    static_assert(offsetof(DayNight::DNInfo, m_flashBlend) == 0x50);
    static_assert(offsetof(DayNight::DNInfo, m_flashColor) == 0x51);
    static_assert(offsetof(DayNight::DNInfo, unused_0055) == 0x55);
    static_assert(offsetof(DayNight::DNInfo, m_overrideLightParamsId) == 0x58);
    static_assert(offsetof(DayNight::DNInfo, m_skybox) == 0x5C);
    static_assert(offsetof(DayNight::DNInfo, m_skyboxWeight) == 0x60);
    static_assert(offsetof(DayNight::DNInfo, m_blendSkybox) == 0x64);
    static_assert(offsetof(DayNight::DNInfo, m_blendSkyboxWeight) == 0x70);
    static_assert(offsetof(DayNight::DNInfo, m_blendSkyboxFlags) == 0x7C);
    static_assert(offsetof(DayNight::DNInfo, m_stormBlend) == 0x88);
    static_assert(offsetof(DayNight::DNInfo, m_fog) == 0x8C);
    static_assert(offsetof(DayNight::DNInfo, m_interiorFogBlend) == 0x9C);
    static_assert(offsetof(DayNight::DNInfo, m_fogInterior) == 0xA0);
    static_assert(offsetof(DayNight::DNInfo, m_fogGroup) == 0xB0);
    static_assert(offsetof(DayNight::DNInfo, m_interiorMapObjDef) == 0xC0);
    static_assert(offsetof(DayNight::DNInfo, m_interiorGroups) == 0xC4);
    static_assert(offsetof(DayNight::DNInfo, m_bands) == 0xD4);
    static_assert(offsetof(DayNight::DNInfo, m_light0) == 0x170);
    static_assert(offsetof(DayNight::DNInfo, m_light1) == 0x19C);
    static_assert(offsetof(DayNight::DNInfo, m_shadowColor) == 0x1C8);
    static_assert(offsetof(DayNight::DNInfo, m_showSky) == 0x1CC);
    static_assert(offsetof(DayNight::DNInfo, m_cloudSun) == 0x1D0);
    static_assert(offsetof(DayNight::DNInfo, m_sunMoonPath) == 0x1D8);
    static_assert(offsetof(DayNight::DNInfo, m_curve0) == 0x1DC);
    static_assert(offsetof(DayNight::DNInfo, m_curve1) == 0x1E0);
    static_assert(offsetof(DayNight::DNInfo, m_nearLightCount) == 0x1E4);
    static_assert(offsetof(DayNight::DNInfo, unused_01E8) == 0x1E8);
    static_assert(offsetof(DayNight::DNInfo, m_nearLight) == 0x1EC);
    static_assert(offsetof(DayNight::DNInfo, m_nearLightBlend) == 0x200);
    static_assert(sizeof(DayNight::DNInfo) == 0x214);
    static_assert(offsetof(HOBJECT__, m_unused) == 0x0);
    static_assert(sizeof(HOBJECT__) == 0x4);
    static_assert(offsetof(IDatabase_LiquidMaterialRec, vftable) == 0x0);
    static_assert(sizeof(IDatabase_LiquidMaterialRec) == 0x4);
    static_assert(offsetof(IDatabase_LiquidTypeRec, vftable) == 0x0);
    static_assert(sizeof(IDatabase_LiquidTypeRec) == 0x4);
    static_assert(offsetof(LiquidMaterialRec, m_id) == 0x0);
    static_assert(offsetof(LiquidMaterialRec, m_lvf) == 0x4);
    static_assert(offsetof(LiquidMaterialRec, m_flags) == 0x8);
    static_assert(sizeof(LiquidMaterialRec) == 0xC);
    static_assert(offsetof(LiquidTypeRec, m_id) == 0x0);
    static_assert(offsetof(LiquidTypeRec, m_name) == 0x4);
    static_assert(offsetof(LiquidTypeRec, m_flags) == 0x8);
    static_assert(offsetof(LiquidTypeRec, m_soundBank) == 0xC);
    static_assert(offsetof(LiquidTypeRec, m_soundID) == 0x10);
    static_assert(offsetof(LiquidTypeRec, m_spellID) == 0x14);
    static_assert(offsetof(LiquidTypeRec, m_maxDarkenDepth) == 0x18);
    static_assert(offsetof(LiquidTypeRec, m_fogDarkenIntensity) == 0x1C);
    static_assert(offsetof(LiquidTypeRec, m_ambDarkenIntensity) == 0x20);
    static_assert(offsetof(LiquidTypeRec, m_dirDarkenIntensity) == 0x24);
    static_assert(offsetof(LiquidTypeRec, m_lightID) == 0x28);
    static_assert(offsetof(LiquidTypeRec, m_particleScale) == 0x2C);
    static_assert(offsetof(LiquidTypeRec, m_particleMovement) == 0x30);
    static_assert(offsetof(LiquidTypeRec, m_particleTexSlots) == 0x34);
    static_assert(offsetof(LiquidTypeRec, m_materialID) == 0x38);
    static_assert(offsetof(LiquidTypeRec, m_texture) == 0x3C);
    static_assert(offsetof(LiquidTypeRec, m_color) == 0x54);
    static_assert(offsetof(LiquidTypeRec, m_float) == 0x5C);
    static_assert(offsetof(LiquidTypeRec, m_int) == 0xA4);
    static_assert(sizeof(LiquidTypeRec) == 0xB4);
    static_assert(offsetof(SFileImpl, m_type) == 0x0);
    static_assert(offsetof(SFileImpl, m_stream) == 0x4);
    static_assert(offsetof(SFileImpl, m_archive) == 0x8);
    static_assert(offsetof(SFileImpl, m_name) == 0xC);
    static_assert(offsetof(SFileImpl, m_actualName) == 0x10);
    static_assert(offsetof(SFileImpl, m_size) == 0x14);
    static_assert(offsetof(SFileImpl, m_data) == 0x18);
    static_assert(offsetof(SFileImpl, m_position) == 0x1C);
    static_assert(offsetof(SFileImpl, m_file) == 0x20);
    static_assert(offsetof(SFileImpl, unused_0024) == 0x24);
    static_assert(offsetof(SFileImpl, unused_0028) == 0x28);
    static_assert(offsetof(SFileImpl, m_lock) == 0x2C);
    static_assert(sizeof(SFileImpl) == 0x30);
    static_assert(offsetof(SIffChunk, m_token) == 0x0);
    static_assert(offsetof(SIffChunk, m_size) == 0x4);
    static_assert(offsetof(SIffChunk, m_data) == 0x8);
    static_assert(sizeof(SIffChunk) == 0xC);
    static_assert(offsetof(SMOBatch, m_bx) == 0x0);
    static_assert(offsetof(SMOBatch, m_by) == 0x2);
    static_assert(offsetof(SMOBatch, m_bz) == 0x4);
    static_assert(offsetof(SMOBatch, m_tx) == 0x6);
    static_assert(offsetof(SMOBatch, m_ty) == 0x8);
    static_assert(offsetof(SMOBatch, m_tz) == 0xA);
    static_assert(offsetof(SMOBatch, m_indexStart) == 0xC);
    static_assert(offsetof(SMOBatch, m_indexCount) == 0x10);
    static_assert(offsetof(SMOBatch, m_vertexStart) == 0x12);
    static_assert(offsetof(SMOBatch, m_vertexEnd) == 0x14);
    static_assert(offsetof(SMOBatch, m_flags) == 0x16);
    static_assert(offsetof(SMOBatch, m_texture) == 0x17);
    static_assert(sizeof(SMOBatch) == 0x18);
    static_assert(offsetof(SMODoodadDef, m_flags) == 0x0);
    static_assert(offsetof(SMODoodadDef, m_position) == 0x4);
    static_assert(offsetof(SMODoodadDef, m_orientation) == 0x10);
    static_assert(offsetof(SMODoodadDef, m_scale) == 0x20);
    static_assert(offsetof(SMODoodadDef, m_color) == 0x24);
    static_assert(sizeof(SMODoodadDef) == 0x28);
    static_assert(offsetof(SMODoodadSet, m_name) == 0x0);
    static_assert(offsetof(SMODoodadSet, m_startIdx) == 0x14);
    static_assert(offsetof(SMODoodadSet, m_count) == 0x18);
    static_assert(offsetof(SMODoodadSet, m_pad) == 0x1C);
    static_assert(sizeof(SMODoodadSet) == 0x20);
    static_assert(offsetof(SMOFog_Fog, m_end) == 0x0);
    static_assert(offsetof(SMOFog_Fog, m_startScalar) == 0x4);
    static_assert(offsetof(SMOFog_Fog, m_color) == 0x8);
    static_assert(sizeof(SMOFog_Fog) == 0xC);
    static_assert(offsetof(SMOFog, m_flags) == 0x0);
    static_assert(offsetof(SMOFog, m_position) == 0x4);
    static_assert(offsetof(SMOFog, m_smallerRadius) == 0x10);
    static_assert(offsetof(SMOFog, m_largerRadius) == 0x14);
    static_assert(offsetof(SMOFog, m_fog) == 0x18);
    static_assert(offsetof(SMOFog, m_underwaterFog) == 0x24);
    static_assert(sizeof(SMOFog) == 0x30);
    static_assert(offsetof(SMOGroupHeader, m_groupName) == 0x0);
    static_assert(offsetof(SMOGroupHeader, m_descriptiveGroupName) == 0x4);
    static_assert(offsetof(SMOGroupHeader, m_flags) == 0x8);
    static_assert(offsetof(SMOGroupHeader, m_boundingBox) == 0xC);
    static_assert(offsetof(SMOGroupHeader, m_portalStart) == 0x24);
    static_assert(offsetof(SMOGroupHeader, m_portalCount) == 0x26);
    static_assert(offsetof(SMOGroupHeader, m_transBatchCount) == 0x28);
    static_assert(offsetof(SMOGroupHeader, m_intBatchCount) == 0x2A);
    static_assert(offsetof(SMOGroupHeader, m_extBatchCount) == 0x2C);
    static_assert(offsetof(SMOGroupHeader, m_paddingOrBatchTypeD) == 0x2E);
    static_assert(offsetof(SMOGroupHeader, m_fogIds) == 0x30);
    static_assert(offsetof(SMOGroupHeader, m_groupLiquid) == 0x34);
    static_assert(offsetof(SMOGroupHeader, m_uniqueID) == 0x38);
    static_assert(offsetof(SMOGroupHeader, unused_003C) == 0x3C);
    static_assert(offsetof(SMOGroupHeader, unused_0040) == 0x40);
    static_assert(sizeof(SMOGroupHeader) == 0x44);
    static_assert(offsetof(SMOGroupInfo, m_flags) == 0x0);
    static_assert(offsetof(SMOGroupInfo, m_boundingBox) == 0x4);
    static_assert(offsetof(SMOGroupInfo, m_nameoffset) == 0x1C);
    static_assert(sizeof(SMOGroupInfo) == 0x20);
    static_assert(offsetof(SMOHeader, m_nTextures) == 0x0);
    static_assert(offsetof(SMOHeader, m_nGroups) == 0x4);
    static_assert(offsetof(SMOHeader, m_nPortals) == 0x8);
    static_assert(offsetof(SMOHeader, m_nLights) == 0xC);
    static_assert(offsetof(SMOHeader, m_nDoodadNames) == 0x10);
    static_assert(offsetof(SMOHeader, m_nDoodadDefs) == 0x14);
    static_assert(offsetof(SMOHeader, m_nDoodadSets) == 0x18);
    static_assert(offsetof(SMOHeader, m_ambColor) == 0x1C);
    static_assert(offsetof(SMOHeader, m_wmoID) == 0x20);
    static_assert(offsetof(SMOHeader, m_boundingBox) == 0x24);
    static_assert(offsetof(SMOHeader, m_flags) == 0x3C);
    static_assert(offsetof(SMOHeader, m_numLod) == 0x3E);
    static_assert(sizeof(SMOHeader) == 0x40);
    static_assert(offsetof(SMOLTile, m_flags) == 0x0);
    static_assert(sizeof(SMOLTile) == 0x1);
    static_assert(offsetof(SMOLight, m_type) == 0x0);
    static_assert(offsetof(SMOLight, m_atten) == 0x1);
    static_assert(offsetof(SMOLight, m_pad) == 0x2);
    static_assert(offsetof(SMOLight, m_color) == 0x4);
    static_assert(offsetof(SMOLight, m_position) == 0x8);
    static_assert(offsetof(SMOLight, m_intensity) == 0x14);
    static_assert(offsetof(SMOLight, m_rotation) == 0x18);
    static_assert(offsetof(SMOLight, m_attenStart) == 0x28);
    static_assert(offsetof(SMOLight, m_attenEnd) == 0x2C);
    static_assert(sizeof(SMOLight) == 0x30);
    static_assert(offsetof(SMOMVert, m_s) == 0x0);
    static_assert(offsetof(SMOMVert, m_t) == 0x2);
    static_assert(offsetof(SMOMVert, m_height) == 0x4);
    static_assert(sizeof(SMOMVert) == 0x8);
    static_assert(offsetof(SMOWVert, m_flow1) == 0x0);
    static_assert(offsetof(SMOWVert, m_flow2) == 0x1);
    static_assert(offsetof(SMOWVert, m_flow1Pct) == 0x2);
    static_assert(offsetof(SMOWVert, m_filler) == 0x3);
    static_assert(offsetof(SMOWVert, m_height) == 0x4);
    static_assert(sizeof(SMOWVert) == 0x8);
    static_assert(offsetof(SMOLiquidVert, m_waterVert) == 0x0);
    static_assert(offsetof(SMOLiquidVert, m_magmaVert) == 0x0);
    static_assert(sizeof(SMOLiquidVert) == 0x8);
    static_assert(offsetof(SMOMaterial, m_flags) == 0x0);
    static_assert(offsetof(SMOMaterial, m_shader) == 0x4);
    static_assert(offsetof(SMOMaterial, m_blendMode) == 0x8);
    static_assert(offsetof(SMOMaterial, m_texture1) == 0xC);
    static_assert(offsetof(SMOMaterial, m_sidnColor) == 0x10);
    static_assert(offsetof(SMOMaterial, m_frameSidnColor) == 0x14);
    static_assert(offsetof(SMOMaterial, m_texture2) == 0x18);
    static_assert(offsetof(SMOMaterial, m_diffColor) == 0x1C);
    static_assert(offsetof(SMOMaterial, m_groundType) == 0x20);
    static_assert(offsetof(SMOMaterial, m_texture3) == 0x24);
    static_assert(offsetof(SMOMaterial, m_color2) == 0x28);
    static_assert(offsetof(SMOMaterial, m_flags2) == 0x2C);
    static_assert(offsetof(SMOMaterial, m_runTimeData) == 0x30);
    static_assert(sizeof(SMOMaterial) == 0x40);
    static_assert(offsetof(SMOPoly, m_flags) == 0x0);
    static_assert(offsetof(SMOPoly, m_materialId) == 0x1);
    static_assert(sizeof(SMOPoly) == 0x2);
    static_assert(offsetof(SMOPortal, m_startVertex) == 0x0);
    static_assert(offsetof(SMOPortal, m_count) == 0x2);
    static_assert(offsetof(SMOPortal, m_plane) == 0x4);
    static_assert(sizeof(SMOPortal) == 0x14);
    static_assert(offsetof(SMOPortalRef, m_portalIndex) == 0x0);
    static_assert(offsetof(SMOPortalRef, m_groupIndex) == 0x2);
    static_assert(offsetof(SMOPortalRef, m_side) == 0x4);
    static_assert(offsetof(SMOPortalRef, m_filler) == 0x6);
    static_assert(sizeof(SMOPortalRef) == 0x8);
    static_assert(offsetof(SMOVisibleBlock, m_firstVertex) == 0x0);
    static_assert(offsetof(SMOVisibleBlock, m_count) == 0x2);
    static_assert(sizeof(SMOVisibleBlock) == 0x4);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CMapObjDef, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CMapObjDef, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CMapObjDef, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_TSExplicitList_CMapObjDef) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapObjDef_572662307) == 0xC);
    static_assert(offsetof(TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObjGroup_VertArray_TSGetExplicitLink_CMapObjGroup_VertArray) == 0xC);
    static_assert(sizeof(TSExplicitList_CMapObjGroup_VertArray_0) == 0xC);
    static_assert(offsetof(TSLink_VBBList_Block, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_VBBList_Block, m_next) == 0x4);
    static_assert(sizeof(TSLink_VBBList_Block) == 0x8);
    static_assert(offsetof(TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block, m_terminator) == 0x4);
    static_assert(sizeof(TSList_VBBList_Block_TSGetExplicitLink_VBBList_Block) == 0xC);
    static_assert(sizeof(TSExplicitList_VBBList_Block_0) == 0xC);
    static_assert(sizeof(TSFixedArray_TSExplicitList_CMapObjDef) == 0xC);
    static_assert(sizeof(TSGetExplicitLink_CMapAreaLow) == 0x1);
    static_assert(sizeof(TSGetExplicitLink_CMapBaseObjLink) == 0x1);
    static_assert(sizeof(TSGetExplicitLink_CMapObjDef) == 0x1);
    static_assert(sizeof(TSGetExplicitLink_CMapObjOccluder) == 0x1);
    static_assert(offsetof(TSGrowableArray_TSExplicitList_CMapObjDef, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_TSExplicitList_CMapObjDef) == 0x10);
    static_assert(offsetof(TSHashTable_CMapObjDef_HASHKEY_NONE, vftable) == 0x0);
    static_assert(offsetof(TSHashTable_CMapObjDef_HASHKEY_NONE, m_fulllist) == 0x4);
    static_assert(offsetof(TSHashTable_CMapObjDef_HASHKEY_NONE, m_fullnessIndicator) == 0x10);
    static_assert(offsetof(TSHashTable_CMapObjDef_HASHKEY_NONE, m_slotlistarray) == 0x14);
    static_assert(offsetof(TSHashTable_CMapObjDef_HASHKEY_NONE, m_slotmask) == 0x24);
    static_assert(sizeof(TSHashTable_CMapObjDef_HASHKEY_NONE) == 0x28);
    static_assert(offsetof(TSList_CMapObj_TSGetExplicitLink_CMapObj, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CMapObj_TSGetExplicitLink_CMapObj, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CMapObj_TSGetExplicitLink_CMapObj) == 0xC);
    static_assert(offsetof(VBBList, m_singlePool) == 0x0);
    static_assert(offsetof(VBBList, m_target) == 0x4);
    static_assert(offsetof(VBBList, m_usage) == 0x8);
    static_assert(offsetof(VBBList, m_pool) == 0xC);
    static_assert(offsetof(VBBList, unk_0010) == 0x10);
    static_assert(offsetof(VBBList, unk_001C) == 0x1C);
    static_assert(sizeof(VBBList) == 0x28);
    static_assert(offsetof(VBBList_Block, m_link) == 0x0);
    static_assert(offsetof(VBBList_Block, unused_0008) == 0x8);
    static_assert(offsetof(VBBList_Block, m_offset) == 0xC);
    static_assert(offsetof(VBBList_Block, m_capacity) == 0x10);
    static_assert(offsetof(VBBList_Block, m_pool) == 0x14);
    static_assert(offsetof(VBBList_Block, m_buffer) == 0x18);
    static_assert(offsetof(VBBList_Block, m_listHead) == 0x1C);
    static_assert(sizeof(VBBList_Block) == 0x20);
    static_assert(offsetof(World::TriData_Batch, m_matrix) == 0x0);
    static_assert(offsetof(World::TriData_Batch, m_vertexList) == 0x4);
    static_assert(offsetof(World::TriData_Batch, m_normalList) == 0x8);
    static_assert(offsetof(World::TriData_Batch, m_heightList) == 0xC);
    static_assert(offsetof(World::TriData_Batch, m_indices) == 0x10);
    static_assert(offsetof(World::TriData_Batch, m_faceIndices) == 0x14);
    static_assert(offsetof(World::TriData_Batch, m_indexCount) == 0x18);
    static_assert(offsetof(World::TriData_Batch, m_faceCount) == 0x1A);
    static_assert(offsetof(World::TriData_Batch, m_minVertexIndex) == 0x1C);
    static_assert(offsetof(World::TriData_Batch, m_maxVertexIndex) == 0x1E);
    static_assert(offsetof(World::TriData_Batch, m_def) == 0x20);
    static_assert(sizeof(World::TriData_Batch) == 0x24);
    static_assert(offsetof(WowClientDB_Base, vftable) == 0x0);
    static_assert(offsetof(WowClientDB_Base, m_loaded) == 0x4);
    static_assert(offsetof(WowClientDB_Base, m_numRecords) == 0x8);
    static_assert(offsetof(WowClientDB_Base, m_maxID) == 0xC);
    static_assert(offsetof(WowClientDB_Base, m_minID) == 0x10);
    static_assert(offsetof(WowClientDB_Base, m_strings) == 0x14);
    static_assert(sizeof(WowClientDB_Base) == 0x18);
    static_assert(sizeof(WowClientDB_Common_LiquidMaterialRec) == 0x18);
    static_assert(offsetof(WowClientDB_LiquidMaterialRec, m_records) == 0x1C);
    static_assert(offsetof(WowClientDB_LiquidMaterialRec, m_recordsById) == 0x20);
    static_assert(sizeof(WowClientDB_LiquidMaterialRec) == 0x24);
    static_assert(sizeof(WowClientDB_Common_LiquidTypeRec) == 0x18);
    static_assert(offsetof(WowClientDB_LiquidTypeRec, m_records) == 0x1C);
    static_assert(offsetof(WowClientDB_LiquidTypeRec, m_recordsById) == 0x20);
    static_assert(sizeof(WowClientDB_LiquidTypeRec) == 0x24);

    /// The address of a temporary, alive to the end of the full expression (a call on a value).
    template <class T>
    inline T* TemporaryAddress(T&& value) { return &value; }
}
#pragma clang diagnostic pop
#pragma pack(pop)
