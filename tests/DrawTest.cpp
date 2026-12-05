// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::UnifiedRender beside Wow.exe's own, and Wow.exe's CMapObj::InteriorRender corrected in place beside its
// own (made-up groups, and every classic interior and every unified group of $WXL_STOCK_WMO); Wow.exe's
// CMapObj::ExteriorRender, CMapObj::RenderGroupColorTex, CMapObj::RenderMapObjGroupsColor and two debug draws of faces
// corrected in place beside their own on a made-up MOPY group, and reading an MPY2 group's wide materials and faces:
// the same draw calls in the same order, the same render states and globals. A newer root's batches of newer shaders
// drawn through the client's stock families where our programs are not made (no program, stream or vertex format of
// ours reaches the device), and by our programs, compiled here, where they are (skipped without the shader compiler).
// And the outdoor gate's rule over every stock group, against the rule written from the group files. The cases of the
// unified pass and of the shadow pass written from their specifications (CleanroomUnifiedTest.inl).

#include "Check.hpp"
#include "PatchedImage.hpp"
#include "StockImage.hpp"
#include "WmoFixture.hpp"

#include "bind/Batches.hpp"
#include "bind/Counts.hpp"
#include "bind/Names.hpp"
#include "bind/OutdoorGate.hpp"
#include "bind/Placement.hpp"
#include "bind/RootSide.hpp"
#include "draw/Config.hpp"
#include "draw/DrawSettings.hpp"
#include "draw/ProgramBuild.hpp"
#include "draw/Programs.hpp"
#include "draw/Retail.hpp"
#include "draw/Streams.hpp"
#include "limits/Shaders.hpp"
#include "lod/Fade.hpp"
#include "native/ClientPatches.hpp"
#include "native/Natives.hpp"
#include "native/UnifiedRenderBatch.hpp"
#include "native/UnifiedRenderStock.hpp"

#include "wxl/offsets/CFrustum.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShadowCache.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include "wxl/corpus/Corpus.hpp"
#include "wxl/d3d9/Programs.hpp"
#include "wxl/offsets/CGxShader.hpp"
#include "wxl/offsets/VBBList.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    namespace native = wxl_modern_wmo::native;
    namespace bind = wxl_modern_wmo::bind;
    namespace limits = wxl_modern_wmo::limits;
    namespace draw = wxl_modern_wmo::draw;
    namespace lod = wxl_modern_wmo::lod;
    namespace patch = wxl_modern_wmo::patch;
    using namespace fixture;
    using test::Check;

    /// Every call the draw makes outside itself, with its arguments, in order.
    std::vector<std::vector<uintptr_t>> g_trace;
    void Rec(std::initializer_list<uintptr_t> call) { g_trace.emplace_back(call); }

    // The device: a vtable whose two slots the draw calls record them, every other slot faults.
    void __fastcall Draw(void*, void*, CGxBatch* batch, uint32_t count)
    {
        Rec({1, static_cast<uintptr_t>(batch->m_primType), batch->m_start, batch->m_count, batch->m_minIndex, batch->m_maxIndex, count});
    }
    void __fastcall ShaderConstantsSet(void*, void*, int32_t target, uint32_t index, const float* c, uint32_t count)
    {
        uint32_t bits[4];
        std::memcpy(bits, c, sizeof bits);
        Rec({2, static_cast<uintptr_t>(target), index, bits[0], bits[1], bits[2], bits[3], count});
    }
    void* g_vtable[512];
    alignas(16) uint8_t g_device[sizeof(CGxDevice)];
    CGxAppRenderState g_states[512];

    // The client functions the draw calls, recorded (GxRsSet runs as Wow.exe has it, on the device).
    void __fastcall IRsDirty(void*, void*, uint32_t which) { Rec({3, which}); }
    void __fastcall RsPush(void*, void*) { Rec({4}); }
    void __fastcall RsPop(void*, void*) { Rec({5}); }
    void __fastcall RsSet(void*, void*, uint32_t which, void* value) { Rec({6, which, reinterpret_cast<uintptr_t>(value)}); }
    void __fastcall UnifiedRender(void*, void*, void* group, uint32_t index) { Rec({7, reinterpret_cast<uintptr_t>(group), index}); }
    void __fastcall AllocVB(void*, void*) { Rec({8}); }
    void __fastcall SetIndexVB(void*, void*) { Rec({9}); }
    void __fastcall SetVertexVB(void*, void*) { Rec({10}); }
    void __fastcall SetTransparencyVB(void*, void*) { Rec({23}); }
    void* __cdecl GetGxTex(void* handle, int a, int b)
    {
        Rec({11, reinterpret_cast<uintptr_t>(handle), static_cast<uintptr_t>(a), static_cast<uintptr_t>(b)});
        return handle ? static_cast<uint8_t*>(handle) + 0x1000 : nullptr;
    }
    char __cdecl CullBatch(void* batch) { Rec({12, reinterpret_cast<uintptr_t>(batch)}); return 0; }
    int32_t __cdecl IsOpaque(void* t) { Rec({13, reinterpret_cast<uintptr_t>(t)}); return 1; }
    void __cdecl SetEmissive(uint32_t c) { Rec({14, c}); }
    void __cdecl TexWrap(void* t, uint32_t u, uint32_t v) { Rec({15, reinterpret_cast<uintptr_t>(t), u, v}); }
    void __fastcall SetCurrent(void* effect, void*) { Rec({16, reinterpret_cast<uintptr_t>(effect)}); }
    void __cdecl Fog(int32_t mode) { Rec({17, static_cast<uintptr_t>(mode)}); }
    // The group's lighting, recorded; with the client's shaders off, mode 0 (unlit) does what the function does for it,
    // unrecorded: Wow.exe's UnifiedRender inlines that branch at a transition batch's third pass (the mode noted, the
    // lighting state off), where a rewrite calls the function.
    void __cdecl SetLighting(void* group, uint32_t mode)
    {
        if (mode == 0 && !*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders))
        {
            auto& noted = *reinterpret_cast<uint32_t*>(off::CMapObj::s_lightingMode);
            if (noted != 0)
            {
                noted = 0;
                reinterpret_cast<off::GxRsSet_408BF0Fn>(off::GxRsSet_408BF0)(GxRs_Lighting, 0);
            }
            return;
        }
        Rec({18, reinterpret_cast<uintptr_t>(group), mode});
    }
    void __cdecl ShadowInterior(int32_t on) { Rec({19, static_cast<uintptr_t>(on)}); }
    int __cdecl ShadowValue() { Rec({20}); return 3; }
    void __cdecl AlphaRef() { Rec({21}); }
    void __cdecl SelectShaders() { Rec({22}); }

    // The client's heap (the group files' buffers), and the vertex format and mask calls, which a draw through the
    // client's stock families never makes.
    void* __stdcall ClientHeapAlloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(size ? size : 1, 1); }
    int32_t __stdcall ClientHeapFree(void* p, const char*, int32_t, uint32_t) { std::free(p); return 1; }
    void __fastcall PrimVertexFormat(void*, void*, void* buf, const CGxVertexAttrib* attribs, uint32_t count)
    {
        std::vector<uintptr_t> call = {31, reinterpret_cast<uintptr_t>(buf), count};
        for (uint32_t i = 0; i < count; ++i)
            call.insert(call.end(), {static_cast<uintptr_t>(attribs[i].m_attrib), attribs[i].m_type, attribs[i].m_offset, attribs[i].m_bufSize});
        g_trace.push_back(call);
    }
    void __fastcall PrimVertexMask(void*, void*, uint32_t mask) { Rec({32, mask}); }

    // Our programs' device side: ShaderCreate makes stand-in programs (recorded by "folder|name"), the client's list gives
    // stand-in blocks of its vertex buffers for our second stream, and the pixel permutation is the test's to choose.
    std::vector<std::string> g_families;
    std::vector<std::vector<std::array<uint8_t, 0x80>>> g_shaders;   // by family made, then permutation
    bool g_refusePrograms = false;
    uint32_t g_pixelPermutation = 0;
    uint8_t* FakeShader(size_t family, uint32_t permutation) { return g_shaders[family][permutation].data(); }
    void __fastcall ShaderCreate(void*, void*, void** out, int32_t, const char* folder, const char* name, uint32_t count)
    {
        g_families.push_back(std::string(folder) + "|" + name);
        g_shaders.emplace_back(count);
        for (uint32_t k = 0; k < count; ++k)
        {
            g_shaders.back()[k].fill(0);
            out[k] = g_refusePrograms ? nullptr : g_shaders.back()[k].data();
        }
        Rec({35, count});
    }
    int32_t __fastcall ShaderValid(void*, void*) { return 1; }
    uint32_t __cdecl SelectShadowShader() { return g_pixelPermutation; }
    /// The program of a family at a permutation, as the draw bound it (0: not made).
    uintptr_t Program(const char* family, uint32_t permutation)
    {
        const std::string tail = std::string("|") + family;
        for (size_t k = 0; k < g_families.size(); ++k)
            if (g_families[k].size() >= tail.size() && g_families[k].compare(g_families[k].size() - tail.size(), tail.size(), tail) == 0)
                return reinterpret_cast<uintptr_t>(FakeShader(k, permutation));
        return 0;
    }

    struct FakeBlock
    {
        VBBList_Block block{};
        CGxBuf buf{};
        std::vector<uint8_t> bytes;
    };
    std::vector<std::unique_ptr<FakeBlock>> g_blocks;
    void __fastcall AllocVBB(void*, void*, VBBList_Block** out, uint32_t itemSize, uint32_t count)
    {
        auto made = std::make_unique<FakeBlock>();
        made->bytes.assign(size_t{itemSize} * count, 0);
        made->block.m_buffer = &made->buf;
        *out = &made->block;
        Rec({33, itemSize, count});
        g_blocks.push_back(std::move(made));
    }
    void __fastcall FreeVBB(void*, void*, void* block) { Rec({34, reinterpret_cast<uintptr_t>(block)}); }
    char* __fastcall BufLock(void*, void*, CGxBuf* buf)
    {
        for (const auto& b : g_blocks)
            if (&b->buf == buf)
                return reinterpret_cast<char*>(b->bytes.data());
        return nullptr;
    }
    int32_t __fastcall BufUnlock(void*, void*, CGxBuf*, uint32_t) { return 1; }

    // Texture handles by name (each its own), the archives' files.
    std::vector<std::string> g_textureNames;
    void* __cdecl LoadTexture(const char* name)
    {
        g_textureNames.emplace_back(name);
        return reinterpret_cast<void*>(0x50000 + 0x100 * g_textureNames.size());
    }
    std::set<std::string> g_files;
    int32_t __stdcall Open(const char* name, void** file)
    {
        std::string n = name;
        for (char& c : n)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const bool there = g_files.count(n) != 0;
        *file = there ? reinterpret_cast<void*>(1) : nullptr;
        return there;
    }
    int32_t __stdcall Close(void*) { return 1; }
    /// The reference the green placeholder's watch takes on the texture (draw/GreenWatch.cpp, HandleDuplicate 0x0047BF70):
    /// the stand-in handles above are no objects of the client's, so Wow.exe's own would write past them.
    uint32_t __cdecl Duplicate(uint32_t handle) { return handle; }
    const char* FakeNames(uint32_t id)
    {
        static std::map<uint32_t, std::string> names = {
            {1001, "world\\a.blp"}, {1002, "world\\b.blp"}, {1003, "world\\c.blp"}, {1004, "world\\d.blp"}, {1006, "world\\e.blp"}};
        const auto it = names.find(id);
        return it == names.end() ? nullptr : it->second.c_str();
    }

    template <class T>
    T& Global(uintptr_t at) { return *reinterpret_cast<T*>(at); }

    /// The globals the draw reads and writes, set alike before each run.
    void ResetState(int32_t lighting, int32_t shaders)
    {
        Global<int32_t>(off::s_fogMode) = 7;
        Global<int32_t>(off::CMapObj::s_lightingMode) = lighting;
        Global<uint32_t>(off::s_lastSidnColor) = 0x12345678;
        Global<int32_t>(off::s_shadowInterior) = 5;
        Global<int32_t>(off::s_curGroupIsInterior) = 1;
        Global<int32_t>(off::CMap::s_isStreamingMode) = 0;
        Global<uint32_t>(off::s_emissiveAmbient) = 0x00101010;
        Global<int32_t>(off::CShaderEffect::s_enableShaders) = shaders;
        Global<uint32_t>(off::CWorldScene::s_fogPermute) = 2;
        Global<uint32_t>(off::CShaderEffect::s_shadowValue) = 1;
        auto* unified = reinterpret_cast<uintptr_t*>(off::CMapObj::s_unifiedShaders);
        for (int i = 0; i < 7; ++i)
            unified[i] = 0x7800 + 0x10 * i;
        Global<uint32_t>(off::CMapObjGroup::SetLighting::s_unlitGuard) = 0;
        std::memset(reinterpret_cast<void*>(off::CMapObjGroup::SetLighting::s_unlit), 0, 16);
        auto* effects = reinterpret_cast<uintptr_t*>(off::CMapObj::s_classicShaders);
        for (int i = 0; i < 7; ++i)
            effects[i] = 0x7000 + 0x10 * i;
        std::memset(g_states, 0, sizeof g_states);
        g_trace.clear();
    }

    /// The globals and states after a run, for the comparison.
    std::vector<uint32_t> Snapshot()
    {
        std::vector<uint32_t> s = {Global<uint32_t>(off::s_fogMode), Global<uint32_t>(off::CMapObj::s_lightingMode),
                                   Global<uint32_t>(off::s_lastSidnColor), Global<uint32_t>(off::s_shadowInterior),
                                   Global<uint32_t>(off::CShaderEffect::s_shadowValue),
                                   Global<uint32_t>(off::CMapObjGroup::SetLighting::s_unlitGuard)};
        const auto* unlit = reinterpret_cast<const uint32_t*>(off::CMapObjGroup::SetLighting::s_unlit);
        s.insert(s.end(), unlit, unlit + 4);
        const auto* states = reinterpret_cast<const uint32_t*>(g_states);
        s.insert(s.end(), states, states + sizeof g_states / 4);
        return s;
    }

    using Render = void(__fastcall*)(CMapObj*, void*, CMapObjGroup*, uint32_t);

    /// `run` with the client's code corrected in the image by `sites`; nothing run when the image's bytes there are not
    /// the ones expected.
    template <class Run>
    void Corrected(std::vector<patch::Site> sites, Run run)
    {
        const test::Patched patched(std::move(sites));
        if (patched)
            run();
    }

    /// One group drawn by Wow.exe's InteriorRender and by the same corrected in place, each from the same state: equal
    /// traces.
    bool DrawsAgree(CMapObj& root, CMapObjGroup& group, Bytes& file, uint32_t index, int32_t lighting, int32_t shaders)
    {
        const Bytes before = file;
        ResetState(lighting, shaders);
        reinterpret_cast<Render>(off::CMapObj::InteriorRender)(&root, nullptr, &group, index);
        const auto traceA = g_trace;
        const auto stateA = Snapshot();
        const Bytes fileA = file;
        file = before;
        ResetState(lighting, shaders);
        Corrected(patch::BatchMaterialSites(),
                  [&] { reinterpret_cast<Render>(off::CMapObj::InteriorRender)(&root, nullptr, &group, index); });
        const bool same = traceA == g_trace && stateA == Snapshot() && fileA == file && !traceA.empty();
        static int told = 0;
        if (!same && told++ < 3)
        {
            std::printf("  differs (index %u, lighting %d, shaders %d): trace %zu / %zu calls, states %d, file %d\n", index,
                        lighting, shaders, traceA.size(), g_trace.size(), stateA == Snapshot(), fileA == file);
            for (size_t i = 0; i < traceA.size() || i < g_trace.size(); ++i)
            {
                const auto& a = i < traceA.size() ? traceA[i] : std::vector<uintptr_t>{};
                const auto& b = i < g_trace.size() ? g_trace[i] : std::vector<uintptr_t>{};
                if (a == b)
                    continue;
                std::printf("    call %zu:", i);
                for (uintptr_t v : a) std::printf(" %zX", v);
                std::printf("  /");
                for (uintptr_t v : b) std::printf(" %zX", v);
                std::printf("\n");
                break;
            }
        }
        return same;
    }

    /// One group drawn by Wow.exe's UnifiedRender and by the native one, each from the same state (`setup` run on it
    /// before each draw): equal traces.
    bool UnifiedAgrees(CMapObj& root, CMapObjGroup& group, Bytes& file, uint32_t index, int32_t lighting, int32_t shaders,
                       const std::function<void()>& setup = {})
    {
        const Bytes before = file;
        // Wow.exe inlines the day-night fog at some of the sites where the copy calls it and calls it at others: the
        // function itself runs in both, so its effects are what is compared.
        stock::Unstub(off::CMapObj::UnifiedRender);
        stock::Unstub(off::SetShaderFogFromDayNight);
        ResetState(lighting, shaders);
        if (setup)
            setup();
        reinterpret_cast<Render>(off::CMapObj::UnifiedRender)(&root, nullptr, &group, index);
        auto traceA = g_trace;
        const auto stateA = Snapshot();
        const Bytes fileA = file;
        file = before;
        ResetState(lighting, shaders);
        if (setup)
            setup();
        native::CMapObj_UnifiedRender(&root, nullptr, &group, index);
        stock::Stub(off::CMapObj::UnifiedRender, reinterpret_cast<const void*>(&UnifiedRender));
        stock::Stub(off::SetShaderFogFromDayNight, reinterpret_cast<const void*>(&Fog));
        const bool same = traceA == g_trace && stateA == Snapshot() && fileA == file && !traceA.empty();
        static int told = 0;
        if (!same && told++ < 3)
        {
            std::printf("  unified differs (index %u, lighting %d, shaders %d): trace %zu / %zu calls, states %d, file %d\n", index,
                        lighting, shaders, traceA.size(), g_trace.size(), stateA == Snapshot(), fileA == file);
            for (size_t i = 0; i < traceA.size() || i < g_trace.size(); ++i)
            {
                const auto& a = i < traceA.size() ? traceA[i] : std::vector<uintptr_t>{};
                const auto& b = i < g_trace.size() ? g_trace[i] : std::vector<uintptr_t>{};
                if (a == b)
                    continue;
                std::printf("    call %zu:", i);
                for (uintptr_t v : a) std::printf(" %zX", v);
                std::printf("  /");
                for (uintptr_t v : b) std::printf(" %zX", v);
                std::printf("\n");
                break;
            }
        }
        return same;
    }

#include "DrawMadeUp.inl"
#include "DrawClassic.inl"
#include "DrawRetail.inl"
#include "DrawPrograms.inl"
#include "DrawStockFolder.inl"
#include "CleanroomUnifiedTest.inl"
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (argument or WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    // The device and the client functions the draw reaches.
    for (void*& slot : g_vtable)
        slot = nullptr;
    g_vtable[0xA8 / 4] = reinterpret_cast<void*>(&Draw);
    g_vtable[0x118 / 4] = reinterpret_cast<void*>(&ShaderConstantsSet);
    g_vtable[0x36] = reinterpret_cast<void*>(&BufLock);
    g_vtable[0x37] = reinterpret_cast<void*>(&BufUnlock);
    auto* device = reinterpret_cast<CGxDevice*>(g_device);
    *reinterpret_cast<void***>(g_device) = g_vtable;
    device->m_context = 1;
    device->m_appRenderStates.m_count = 512;
    device->m_appRenderStates.m_data = g_states;
    Global<CGxDevice*>(off::g_theGxDevicePtr) = device;
    stock::Stub(off::CGxDevice::IRsDirty, reinterpret_cast<const void*>(&IRsDirty));
    stock::Stub(off::CGxDevice::RsPush, reinterpret_cast<const void*>(&RsPush));
    stock::Stub(off::CGxDevice::RsPop, reinterpret_cast<const void*>(&RsPop));
    stock::Stub(off::CGxDevice::RsSet, reinterpret_cast<const void*>(&RsSet));
    stock::Stub(off::CMapObj::UnifiedRender, reinterpret_cast<const void*>(&UnifiedRender));
    stock::Stub(off::CMapObjGroup::AllocVB, reinterpret_cast<const void*>(&AllocVB));
    stock::Stub(off::CMapObjGroup::SetIndexVB, reinterpret_cast<const void*>(&SetIndexVB));
    stock::Stub(off::CMapObjGroup::SetVertexVB, reinterpret_cast<const void*>(&SetVertexVB));
    stock::Stub(off::CMapObjGroup::SetTransparencyVB, reinterpret_cast<const void*>(&SetTransparencyVB));
    stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&GetGxTex));
    stock::Stub(off::CMapObj::CullBatch, reinterpret_cast<const void*>(&CullBatch));
    stock::Stub(off::TextureIsOpaque, reinterpret_cast<const void*>(&IsOpaque));
    stock::Stub(off::CMapObj::SetEmissiveColor, reinterpret_cast<const void*>(&SetEmissive));
    stock::Stub(off::GxTexSetWrap, reinterpret_cast<const void*>(&TexWrap));
    stock::Stub(off::CShaderEffect::SetCurrent, reinterpret_cast<const void*>(&SetCurrent));
    stock::Stub(off::SetShaderFogFromDayNight, reinterpret_cast<const void*>(&Fog));
    stock::Stub(off::CMapObjGroup::SetLighting_, reinterpret_cast<const void*>(&SetLighting));
    stock::Stub(off::CShadowCache::SetShadowMapGenericInterior, reinterpret_cast<const void*>(&ShadowInterior));
    stock::Stub(off::CShadowCache::GetShadowValue, reinterpret_cast<const void*>(&ShadowValue));
    stock::Stub(off::CShaderEffect::SetAlphaRefDefault, reinterpret_cast<const void*>(&AlphaRef));
    stock::Stub(off::CMapObj::SelectWorldShaders, reinterpret_cast<const void*>(&SelectShaders));
    // The loads the pairs go through (as in the native test).
    stock::Stub(off::CMap::LoadTexture, reinterpret_cast<const void*>(&LoadTexture));
    stock::Stub(off::SFileOpenFile, reinterpret_cast<const void*>(&Open));
    stock::Stub(off::SFileCloseFile, reinterpret_cast<const void*>(&Close));
    stock::Stub(off::HandleDuplicate, reinterpret_cast<const void*>(&Duplicate));
    // The client's heap, which the group files' buffers are allocated from.
    stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&ClientHeapAlloc));
    stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&ClientHeapFree));
    stock::Stub(off::CGxDevice::PrimVertexFormat, reinterpret_cast<const void*>(&PrimVertexFormat));
    stock::Stub(off::CGxDevice::PrimVertexMask, reinterpret_cast<const void*>(&PrimVertexMask));
    stock::Stub(off::CGxDevice::ShaderCreate, reinterpret_cast<const void*>(&ShaderCreate));
    stock::Stub(off::CGxShader::Valid, reinterpret_cast<const void*>(&ShaderValid));
    stock::Stub(off::CShaderEffect::SelectShadowShader, reinterpret_cast<const void*>(&SelectShadowShader));
    stock::Stub(off::VBBList::AllocVBB, reinterpret_cast<const void*>(&AllocVBB));
    stock::Stub(off::VBBList::FreeVBB, reinterpret_cast<const void*>(&FreeVBB));
    stock::Stub(off::CMapObjGroup::HandleAntiportal, reinterpret_cast<const void*>(+[](void*, void*) {}));
    stock::Stub(off::CMapObjGroup::AllocVertArray, reinterpret_cast<const void*>(+[](void* out, uint32_t) { *static_cast<void**>(out) = nullptr; }));
    stock::Stub(off::CMapObjGroup::GenLiquidVerts, reinterpret_cast<const void*>(+[](void*, void*) {}));
    MadeUp();
    MadeUpUnified();
    // Before the classic draws: their roots leave the client's green placeholder noted, which our draw watch then reads.
    CleanroomUnified();
    ClassicDraws();
    RetailStock();
    RetailPrograms();
    if (const char* folder = std::getenv("WXL_STOCK_WMO"); folder && *folder)
        StockFolder(folder);
    else
        std::printf("no stock map objects ($WXL_STOCK_WMO): the folder pass is skipped\n");
    return test::Result();
}
