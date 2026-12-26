// SPDX-License-Identifier: GPL-3.0-or-later
// The buildings a renderer draws left out of the client's own drawing: Wow.exe's map object pass (CWorldScene::
// RenderMapObjDefGroups, 0x007964A0) and its draw of a group (CMapObj::RenderGroup, 0x007ABF50), hooked as the installer hooks
// them, over a made-up device with Wow.exe's own render states, every call out of them recorded. Which groups the client still
// draws and with which calls; when a building begins with the renderer and when it goes back; and what is left behind a pass
// whose first, last or all groups were left out: what a pass without them in view leaves.

#include "BuildingFiles.hpp"
#include "BuildingLoad.hpp"
#include "BuildingRenderer.hpp"

#include "bind/Ambient.hpp"
#include "building/Choice.hpp"
#include "native/InstallParts.hpp"

#include "wxl/Core.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxShader.hpp"
#include "wxl/offsets/CShadowCache.hpp"
#include "wxl/offsets/VBBList.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <initializer_list>

namespace
{
    using namespace building_load;
    using namespace building_files;
    using test::Check;
    namespace r = building_renderer;
    using building::Kept;

    // --- the calls -----------------------------------------------------------------------------------------------------------

    enum Call : uintptr_t { World = 1, Lights, OfGroup, Setup, Pointed, Global, Projection, Batches, DrawBatch, Constants, Other };
    using Trace = std::vector<std::vector<uintptr_t>>;
    Trace g_trace;
    void Rec(std::initializer_list<uintptr_t> call) { g_trace.emplace_back(call); }

    /// What the client does around the draw of a group, in its pass.
    void __cdecl SetWorldProjection(void*) { Rec({World}); }
    void __fastcall SelectLights(void*, void*, void*) { Rec({Lights}); }
    void __fastcall GroupLights(CMapObjDefGroup* group, void*, void*) { Rec({OfGroup, reinterpret_cast<uintptr_t>(group)}); }
    void __cdecl SetupLighting(void*, void*) { Rec({Setup}); }
    void __cdecl SetEmissiveAmbient(uint32_t colour) { Rec({Pointed, colour}); }
    /// And in the draw itself, the first call out of it.
    void __cdecl SetGlobalLighting(void*) { Rec({Global}); }
    void __cdecl UpdateProjection() { Rec({Projection}); }
    void __fastcall Unified(CMapObj* root, void* edx, CMapObjGroup* group, uint32_t frustum)
    {
        Rec({Batches, reinterpret_cast<uintptr_t>(group), frustum});
        native::CMapObj_UnifiedRender(root, edx, group, frustum);
    }

    void __fastcall DeviceDraw(void*, void*, CGxBatch* batch, uint32_t count)
    {
        Rec({DrawBatch, static_cast<uintptr_t>(batch->m_primType), batch->m_start, batch->m_count, batch->m_minIndex, batch->m_maxIndex, count});
    }
    void __fastcall DeviceConstants(void*, void*, int32_t target, uint32_t index, const float* values, uint32_t count)
    {
        std::vector<uintptr_t> call = {Constants, static_cast<uintptr_t>(target), index, count};
        const auto* bits = reinterpret_cast<const uint32_t*>(values);
        call.insert(call.end(), bits, bits + 4 * count);
        g_trace.push_back(call);
    }
    int32_t __fastcall DeviceNothing(void*, void*) { return 1; }

    /// Any other function of the client's that a draw calls: its number and its arguments.
    template <int Id, int Answer, class... A>
    int32_t __cdecl Free(A... a) { return Rec({Other + Id, static_cast<uintptr_t>(a)...}), Answer; }
    template <int Id, int Answer, class... A>
    int32_t __fastcall Of(void*, void*, A... a) { return Rec({Other + Id, static_cast<uintptr_t>(a)...}), Answer; }
    void __cdecl SetGroupLighting(void* group, uint32_t mode)
    {
        // As the client's: nothing for the mode it is in.
        auto& now = *reinterpret_cast<uint32_t*>(off::CMapObj::s_lightingMode);
        if (now != mode)
            now = mode, Rec({Other + 40, reinterpret_cast<uintptr_t>(group), mode});
    }
    uint32_t g_texture[64];   // read by the render state that takes one
    void* __cdecl GetGxTex(void* handle, int, int) { return Rec({Other + 5, reinterpret_cast<uintptr_t>(handle)}), g_texture; }
    int32_t __fastcall MakeShaders(void*, void*, void** out, int32_t, const char*, const char*, uint32_t count)
    {
        std::fill(out, out + count, nullptr);   // none made: the batches go through the client's own families
        return 0;
    }

    // --- the device ------------------------------------------------------------------------------------------------------------

    void* g_vtable[512];
    alignas(16) uint8_t g_device[sizeof(CGxDevice)];
    CGxAppRenderState g_states[512];
    uint32_t g_dirty[1024], g_marks[64];
    uint8_t g_saved[0x18 * 4096];

    void Device()
    {
        for (void*& slot : g_vtable)
            slot = reinterpret_cast<void*>(&DeviceNothing);
        g_vtable[0xA8 / 4] = reinterpret_cast<void*>(&DeviceDraw);
        g_vtable[0x118 / 4] = reinterpret_cast<void*>(&DeviceConstants);
        auto* device = reinterpret_cast<CGxDevice*>(g_device);
        *reinterpret_cast<void***>(g_device) = g_vtable;
        device->m_context = 1;
        device->m_appRenderStates.m_count = 512;
        device->m_appRenderStates.m_data = g_states;
        // The states saved, the places in them of each push, and the states changed since a draw: arrays the client lets grow,
        // each with room enough (room, used, data, step).
        const auto array = [](size_t at, uint32_t room, void* data) {
            const uint32_t words[4] = {room, 0, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data)), 64};
            std::memcpy(g_device + at, words, sizeof words);
        };
        array(0x04, 4096, g_saved), array(0x14, 64, g_marks), array(0x24, 1024, g_dirty);
        *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr) = device;
    }

    void Calls()
    {
        const auto stub = [](uintptr_t at, auto* to) { stock::Stub(at, reinterpret_cast<const void*>(to)); };
        stub(0x007A8320, &SetWorldProjection), stub(0x0081E400, &SelectLights), stub(0x007A9160, &SetupLighting);
        stub(0x007A8430, &SetEmissiveAmbient), stub(0x00872E40, &SetGlobalLighting), stub(0x00872C10, &UpdateProjection);
        stub(off::CMapObj::UnifiedRender, &Unified);
        stub(off::CMapObjGroup::AllocVB, &Of<1, 1>), stub(off::CMapObjGroup::SetIndexVB, &Of<2, 1>), stub(off::CMapObjGroup::SetVertexVB, &Of<3, 1>);
        stub(off::CMapObjGroup::SetTransparencyVB, &Of<4, 1>), stub(off::TextureGetGxTex, &GetGxTex);
        stub(off::CMapObj::CullBatch, &Free<6, 0, uint32_t>), stub(off::TextureIsOpaque, &Free<7, 1, uint32_t>);
        stub(off::CMapObj::SetEmissiveColor, &Free<8, 0, uint32_t>), stub(off::GxTexSetWrap, &Free<9, 0, uint32_t, uint32_t, uint32_t>);
        stub(off::CShaderEffect::SetCurrent, &Of<10, 0>), stub(off::CMapObjGroup::SetLighting_, &SetGroupLighting);
        stub(off::CShadowCache::SetShadowMapGenericInterior, &Free<11, 0, uint32_t>), stub(off::CShadowCache::GetShadowValue, &Free<12, 3>);
        stub(off::CShaderEffect::SetAlphaRefDefault, &Free<13, 0>), stub(off::CMapObj::SelectWorldShaders, &Free<14, 0>);
        stub(off::CGxDevice::PrimVertexFormat, &Of<15, 0, uint32_t, uint32_t, uint32_t>), stub(off::CGxDevice::PrimVertexMask, &Of<16, 0, uint32_t>);
        stub(off::CGxDevice::ShaderCreate, &MakeShaders), stub(off::CShaderEffect::SelectShadowShader, &Free<17, 0>);
        // The callbacks of the draw (its object's offset, then the function), for a group inside and one outside.
        for (const uintptr_t at : {0x00CFBEC4, 0x00CFBECC})
            *reinterpret_cast<uintptr_t*>(at) = off::CMapObj::UnifiedRender, *reinterpret_cast<uint32_t*>(at + 4) = 0;
        auto* effects = reinterpret_cast<uintptr_t*>(off::CMapObj::s_unifiedShaders);
        for (int i = 0; i < 7; ++i)
            effects[i] = 0x7800 + 0x10 * i;
    }

    // --- the hooks --------------------------------------------------------------------------------------------------------------

    alignas(16) uint8_t g_ways[2][32];

    /// As the core's: the detour at the function, its first whole instructions and the way back elsewhere.
    int __cdecl Attach(const char*, uintptr_t target, void* detour, void** original, int)
    {
        const size_t which = target == off::CMapObj::RenderGroup ? 0 : 1, size = which ? 9 : 7;
        if (target != off::CMapObj::RenderGroup && target != off::CWorldScene::RenderMapObjDefGroups)
            return 0;
        uint8_t* way = g_ways[which];
        std::memcpy(way, reinterpret_cast<const void*>(target), size);
        DWORD was;
        VirtualProtect(g_ways, sizeof g_ways, PAGE_EXECUTE_READWRITE, &was);
        stock::Stub(reinterpret_cast<uintptr_t>(way) + size, reinterpret_cast<const void*>(target + size));
        stock::Stub(target, detour);
        *original = way;
        return 1;
    }

    std::vector<std::string> g_log;
    void __cdecl TakeLog(int, const char*, const char* format, ...)
    {
        char text[2048];
        va_list values;
        va_start(values, format);
        std::vsnprintf(text, sizeof text, format, values);
        va_end(values);
        g_log.push_back(text);
    }
    uint32_t Logged(const char* what)
    {
        return static_cast<uint32_t>(std::count_if(g_log.begin(), g_log.end(), [&](const std::string& line) { return line.find(what) != std::string::npos; }));
    }

    // --- the frame --------------------------------------------------------------------------------------------------------------

    /// What the client looks through to a placed group (252 bytes): its link in the list of the group's openings, or the pool's.
    struct alignas(4) Opening
    {
        uint8_t bytes[0xF4];
        void* previous;
        uintptr_t next;
    };
    static_assert(sizeof(Opening) == 0xFC);
    Opening g_openings[64];
    void* g_groupTable[8] = {nullptr, reinterpret_cast<void*>(&GroupLights)};

    struct Link
    {
        uintptr_t previous, next;
    };
    struct ClientList
    {
        ptrdiff_t link;
        Link end;
    };
    /// A list of the client's with these objects in it, each way.
    template <class T>
    void Listed(ClientList& list, ptrdiff_t link, const std::vector<T*>& of)
    {
        list.link = link;
        Link* before = &list.end;
        before->next = reinterpret_cast<uintptr_t>(&list.end) | 1;
        for (T* one : of)
        {
            auto* at = reinterpret_cast<Link*>(reinterpret_cast<uint8_t*>(one) + link);
            at->previous = reinterpret_cast<uintptr_t>(before);
            at->next = before->next, before->next = reinterpret_cast<uintptr_t>(one);
            before = at;
        }
        list.end.previous = reinterpret_cast<uintptr_t>(before);
    }

    ClientList& Sorted() { return *reinterpret_cast<ClientList*>(off::CWorldScene::s_sortedMapObjDefGroups); }
    ClientList& Pool() { return *reinterpret_cast<ClientList*>(0x00ADF6A8); }
    uint32_t PoolSize()
    {
        uint32_t n = 0;
        for (uintptr_t at = Pool().end.next; at && !(at & 1) && n < 100; at = reinterpret_cast<Opening*>(at)->next)
            ++n;
        return n;
    }

    using Placed = std::vector<CMapObjDefGroup*>;

    /// The groups in the client's list, each with an opening it is seen through.
    void Set(const Placed& placed)
    {
        Listed(Pool(), offsetof(Opening, previous), std::vector<Opening*>{});
        for (size_t i = 0; i < placed.size(); ++i)
        {
            *reinterpret_cast<void***>(placed[i]) = g_groupTable;
            Listed(*reinterpret_cast<ClientList*>(reinterpret_cast<uint8_t*>(placed[i]) + 0x6C), offsetof(Opening, previous), std::vector<Opening*>{&g_openings[i]});
        }
        Listed(Sorted(), offsetof(CMapObjDefGroup, m_sortTableLink), placed);
    }
    void ClientPass() { reinterpret_cast<void(__cdecl*)()>(off::CWorldScene::RenderMapObjDefGroups)(); }

    /// A frame's pass over these groups, its calls. The device begins the frame clean, as after a draw of something else.
    const Trace& Draw(const Placed& placed, bool light = true)
    {
        r::NewFrame(), r::g_light = light, r::g_calls.clear();
        std::memset(g_states, 0, sizeof g_states);
        *reinterpret_cast<uint32_t*>(g_device + 0x08) = *reinterpret_cast<uint32_t*>(g_device + 0x18) = *reinterpret_cast<uint32_t*>(g_device + 0x28) = 0;
        Set(placed);
        g_trace.clear();
        ClientPass();
        return g_trace;
    }

    /// The placed groups the client drew something of, in its order.
    Placed Drew(const Trace& trace)
    {
        Placed drawn;
        CMapObjDefGroup* at = nullptr;
        for (const auto& call : trace)
            if (call[0] == OfGroup)
                at = reinterpret_cast<CMapObjDefGroup*>(call[1]);
            else if (call[0] == DrawBatch && (drawn.empty() || drawn.back() != at))
                drawn.push_back(at);
        return drawn;
    }

    /// The calls of a pass, less those of the draws of `left` and nothing else.
    Trace Without(const Trace& trace, const Placed& left)
    {
        Trace out;
        bool skipped = false;
        const CMapObjDefGroup* at = nullptr;
        for (const auto& call : trace)
        {
            if (call[0] == OfGroup)
                at = reinterpret_cast<const CMapObjDefGroup*>(call[1]);
            if (call[0] == World)
                skipped = false;
            if (call[0] == Global)
                skipped = std::find(left.begin(), left.end(), at) != left.end();
            if (!skipped)
                out.push_back(call);
        }
        return out;
    }

    Placed All(Placement& place)
    {
        Placed all;
        for (CMapObjDefGroup& group : place.placed)
            all.push_back(&group);
        return all;
    }
    Placed Both(const Placed& a, const Placed& b)
    {
        Placed all = a;
        all.insert(all.end(), b.begin(), b.end());
        return all;
    }

    const r::Frame& Told() { return r::g_frames.back(); }
    /// Ready: every group told but those.
    void ReadyBut(std::initializer_list<uint32_t> not_ = {})
    {
        r::g_ready.clear();
        for (const auto& [number, group] : r::g_groups)
            if (std::find(not_.begin(), not_.end(), number) == not_.end())
                r::g_ready.insert(number);
    }
    /// The number the renderer has of the group at this place of the last frame's list.
    uint32_t NumberOf(size_t at) { return at < Told().visible.size() ? Told().visible[at].group : ~0u; }

    void Fresh()
    {
        g_settings.BuildingsByRenderer = false;
        r::Reset();
        Draw({});
        r::Reset();
        g_settings.BuildingsByRenderer = true;
        building::MapLeft(0);
        g_log.clear();
    }

    /// A building of so many groups, each of its own size, and the draws the client makes of it alone.
    struct Building
    {
        Object object;
        Placement place;
        Placed all;

        explicit Building(const char* name, uint32_t groups = 4, const RootOptions& root = {}) : object(name, RootFile(root)), place(Fill(object, groups), groups)
        {
            all = All(place);
        }
        static Object& Fill(Object& object, uint32_t groups)
        {
            for (uint32_t i = 0; i < groups; ++i)
                object.Group(i, GroupFile({.vertices = 9 + i, .x = 10.0f * static_cast<float>(i)}));
            bind::ApplyGlobalAmbient(object.root.get());
            return object;
        }
    };

    // --- switched off ------------------------------------------------------------------------------------------------------------

    /// Before the hooks: the client alone.
    Trace g_alone, g_aloneOthers;
    std::unique_ptr<Building> g_one, g_blended;

    void ClientAlone()
    {
        g_one = std::make_unique<Building>("world\\wmo\\one.wmo");
        g_blended = std::make_unique<Building>("world\\wmo\\blended.wmo", 2, RootOptions{.blend = 2});
        g_one->place.placed[1].m_flags = MAPOBJ_FLAG_INT_FOG;
        Draw(Both(g_one->all, g_blended->all));   // the first draw of a group: what is done once
        g_alone = Draw(g_one->all);
        g_aloneOthers = Draw(Both(g_one->all, g_blended->all));
        uint32_t draws = 0;
        for (const auto& call : g_alone)
            draws += call[0] == DrawBatch;
        std::printf("the client's pass over 4 groups: %zu calls, %u draws\n", g_alone.size(), draws);
        CHECK(Drew(g_alone) == g_one->all && draws >= 4 && PoolSize() == 6);
    }

    void SwitchedOff()
    {
        g_settings.BuildingsByRenderer = false;
        r::Reset();
        Check(Draw(g_one->all) == g_alone && r::g_calls.empty(), "switched off: every call of the client's pass, one by one, and none to the renderer");
        CHECK(Draw(Both(g_one->all, g_blended->all)) == g_aloneOthers && r::g_calls.empty());
        g_settings.BuildingsByRenderer = true;
        r::g_available = 0;
        CHECK(Draw(g_one->all) == g_alone && r::g_calls.empty());
        r::g_available = 1;
    }

    // --- a building with the renderer ----------------------------------------------------------------------------------------------

    void WholeStart()
    {
        Fresh();
        Building one("world\\wmo\\start.wmo");
        const Trace alone = (Draw(one.all), Draw(one.all));
        CHECK(Drew(alone) == one.all && r::g_groups.size() == 4 && Told().visible.size() == 4 && Told().told.drawCount == 0);
        ReadyBut({NumberOf(2)});
        const uint64_t waiting = building::Now().kept[static_cast<size_t>(Kept::Whole)];
        Check(Draw(one.all) == alone && Told().told.drawCount == 0, "a building with one group in view not ready is the client's whole");
        CHECK(building::Now().kept[static_cast<size_t>(Kept::Whole)] == waiting + 3 && Logged("from now on") == 0);
        ReadyBut();
        const Trace& none = Draw(one.all);
        Check(Told().told.drawCount == 4 && Drew(none).empty() && none == Without(alone, one.all),
              "all ready: it is the renderer's whole, and the client makes every call around its groups and none of their draws");
        CHECK(Logged("the renderer draws on map 0 from now on: 4 of the 4 placed groups in view in its first frame, the client the others") == 1);
        CHECK(PoolSize() == 4 && (Sorted().end.next & 1));   // its list is emptied, its openings are back in the pool
        Draw(one.all);
        CHECK(Logged("from now on") == 1 && building::Now().astray == 0);
    }

    void ComesLater()
    {
        Fresh();
        Building one("world\\wmo\\later.wmo");
        const Placed first = {one.all[1], one.all[3]};
        const Trace alone = (Draw(one.all), Draw(one.all));
        const uint32_t numbers[2] = {NumberOf(1), NumberOf(3)}, late = NumberOf(0);
        ReadyBut({late, NumberOf(2)});
        Draw(first);
        CHECK(Told().told.drawCount == 2 && Drew(g_trace).empty());
        const Trace& now = Draw(one.all);
        Check(Drew(now) == Placed({one.all[0], one.all[2]}) && now == Without(alone, first),
              "a group that comes in view later and is not ready is the client's, the others stay the renderer's");
        Check(Told().told.drawCount == 2 && Told().visible.size() == 4 && NumberOf(0) == numbers[0] && NumberOf(1) == numbers[1],
              "the pairs to draw are first in the list, whatever the client's order");
        ReadyBut();
        Draw(one.all);
        CHECK(Told().told.drawCount == 4 && Drew(g_trace).empty());
        // A place moved stays with it.
        one.place.Put(50.0f, 1.0f);
        ReadyBut({late});
        Draw(one.all);
        CHECK(r::Calls("place") == 1 && Told().told.drawCount == 3 && Drew(g_trace) == Placed({one.all[0]}));
        // A group read again is another, not ready: the client's meanwhile.
        ReadyBut();
        one.object.Group(1, GroupFile({.vertices = 30}));
        Draw(one.all);
        CHECK(Told().told.drawCount == 3 && Drew(g_trace) == Placed({one.all[1]}));
        CHECK(r::g_invalid == 0);
    }

    void NewSession()
    {
        Fresh();
        Building one("world\\wmo\\session.wmo");
        const Trace alone = (Draw(one.all), ReadyBut(), Draw(one.all), CHECK(Told().told.drawCount == 4), g_settings.BuildingsByRenderer = false, Draw(one.all));
        g_settings.BuildingsByRenderer = true;
        Draw(one.all), ReadyBut(), Draw(one.all);
        CHECK(Told().told.drawCount == 4);
        r::NewSession();
        Check(Draw(one.all) == alone && Told().told.drawCount == 0 && r::g_groups.size() == 4, "another session: everything is told again and the client draws meanwhile");
        ReadyBut({NumberOf(0)});
        Check(Draw(one.all) == alone && Told().told.drawCount == 0, "and the building begins again, whole");
        ReadyBut();
        Draw(one.all);
        CHECK(Told().told.drawCount == 4 && Drew(g_trace).empty());
        // Withdrawn: a matrix no renderer takes; then one it takes.
        reinterpret_cast<float*>(&one.place.def.m_mat)[10] = 3.0f;
        CHECK(Drew(Draw(one.all)) == one.all && r::g_places.empty());
        one.place.Put(0.0f, 1.0f);
        ReadyBut({r::g_groups.begin()->first});
        Draw(one.all), Draw(one.all);
        CHECK(Told().told.drawCount == 0 && r::g_places.size() == 1 && Drew(g_trace) == one.all);
        CHECK(r::g_invalid == 0 && building::Now().astray == 0);
    }

    void Refused()
    {
        Fresh();
        Building one("world\\wmo\\refused.wmo");
        const Trace alone = (Draw(one.all), Draw(one.all));
        for (const uint32_t answer : {WXL_GX_BUILDING_LATER, WXL_GX_BUILDING_NOT_IN_FRAME, WXL_GX_BUILDING_INVALID, WXL_GX_BUILDING_UNAVAILABLE})
        {
            ReadyBut();
            r::g_frameAnswer = answer;
            const uint64_t before = building::Now().kept[static_cast<size_t>(Kept::Frame)];
            Check(Draw(one.all) == alone && r::Calls("frame") == 1, "a frame not taken: the client draws it whole");
            CHECK(building::Now().kept[static_cast<size_t>(Kept::Frame)] == before + 4);
            // Nor did the building begin in it.
            r::g_frameAnswer = WXL_GX_BUILDING_OK;
            ReadyBut({NumberOf(0)});
            CHECK(Draw(one.all) == alone && Told().told.drawCount == 0);
        }
        // Without the ground's light: asked twice, taken the second time.
        ReadyBut();
        Draw(one.all, false);
        Check(r::Calls("no light") == 1 && r::Calls("frame") == 1 && Told().told.drawCount == 4 && Drew(g_trace).empty(), "the second call of a frame without a light counts");
        r::g_frameAnswer = WXL_GX_BUILDING_LATER;
        CHECK(Draw(one.all, false) == alone && r::Calls("no light") == 1);
        r::g_frameAnswer = WXL_GX_BUILDING_OK;
        // The picture goes into a texture: told, none drawn.
        auto* device = reinterpret_cast<CGxDevice*>(g_device);
        auto& target = reinterpret_cast<uintptr_t&>(device->m_textureTarget[0].m_texture);
        target = 0x1000;
        CHECK(Draw(one.all) == alone && Told().told.drawCount == 0 && Told().visible.size() == 4);
        target = 0;
        Draw(one.all);
        CHECK(Told().told.drawCount == 4 && Drew(g_trace).empty() && r::g_invalid == 0);
    }

    void Twice()
    {
        Fresh();
        Building one("world\\wmo\\twice.wmo");
        // A second entry of the client's list with the same placement and the same group.
        CMapObjDefGroup again = one.place.placed[2];
        Placed all = one.all;
        all.push_back(&again);
        const Trace alone = (Draw(all), Draw(all));
        CHECK(Drew(alone) == all && Told().visible.size() == 4 && r::g_invalid == 0);
        ReadyBut();
        const uint64_t before = building::Now().twice;
        const Trace& none = Draw(all);
        Check(Told().told.drawCount == 4 && Told().visible.size() == 4 && building::Now().twice == before + 1 && none == Without(alone, all),
              "a pair that would be listed twice is listed once and counted, and both are left out");
        CHECK(building::Now().astray == 0 && r::g_invalid == 0);
    }

    /// One left out by its load stands there empty: it holds no building back.
    void EmptyGroup()
    {
        Fresh();
        Building one("world\\wmo\\empty.wmo", 3);
        one.object.Group(1, GroupFile({.tree = false}));
        CHECK(one.object.root->m_mapObjGroupArray[1]->m_batchListCount == 0);
        Draw(one.all), ReadyBut(), Draw(one.all);
        Check(Told().told.drawCount == 2 && Told().visible.size() == 2 && Drew(g_trace).empty(), "a group its load left out holds no building back");
        // A building of nothing else has a reason of its own.
        Object none("world\\wmo\\none.wmo", RootFile());
        none.Group(0, GroupFile({.tree = false}));
        Placement place(none, 1);
        Draw(All(place));
        CHECK(building::Lines(1, false).back().find("without a group read (none yet, or none its load keeps): 1 (the first world\\wmo\\none.wmo)") != std::string::npos);
    }

    /// An unreachable one (MOGP 0x80): the client's pass comes to it as to any other and has nothing of it to draw.
    void Unreachable()
    {
        Fresh();
        Building one("world\\wmo\\castle.wmo", 3);
        one.object.Group(1, GroupFile({.flags = 0x8 | 0x80, .colours = 0, .vertices = 12}));
        g_settings.BuildingsByRenderer = false;
        const Trace alone = (Draw(one.all), Draw(one.all));
        CHECK(Drew(alone) == Placed({one.all[0], one.all[2]}) && r::g_calls.empty());
        g_settings.BuildingsByRenderer = true;
        Draw(one.all);
        const auto batches = [](uint32_t number) { return r::g_groups.count(number) ? r::g_groups[number].batches.size() : 0; };
        Check(g_trace == alone && Told().visible.size() == 3 && batches(NumberOf(1)) == 3, "an unreachable group is told with its batches, and the client draws none of it");
        ReadyBut();
        const Trace& none = Draw(one.all);
        Check(Told().told.drawCount == 3 && Told().visible.size() == 3 && Drew(none).empty() && none == Without(alone, one.all),
              "in view, the renderer is asked to draw it with the rest of its building");
        CHECK(building::Now().astray == 0 && r::g_invalid == 0);
    }

    // --- what is left behind --------------------------------------------------------------------------------------------------------

    /// The client's own data and the device with its states.
    constexpr uintptr_t kData = 0x00AC0000, kDataEnd = 0x00DD0000;
    std::vector<uint8_t> Memory()
    {
        std::vector<uint8_t> all(reinterpret_cast<const uint8_t*>(kData), reinterpret_cast<const uint8_t*>(kDataEnd));
        all.insert(all.end(), g_device, g_device + sizeof g_device);
        const auto* states = reinterpret_cast<const uint8_t*>(g_states);
        all.insert(all.end(), states, states + sizeof g_states);
        return all;
    }

    /// Any of three buildings left out, first, last, all or none: the calls are the client's less those draws, and what it keeps
    /// of the device is what it is after a pass that never had them in view.
    void LeftBehind()
    {
        Fresh();
        Building a("world\\wmo\\a.wmo", 1), b("world\\wmo\\b.wmo", 1), c("world\\wmo\\c.wmo", 1);
        b.place.placed[0].m_flags = MAPOBJ_FLAG_INT_FOG;
        const Placed all = {a.all[0], b.all[0], c.all[0]};
        Draw(all);
        const Trace alone = Draw(all);
        CHECK(Drew(alone) == all && Told().visible.size() == 3);
        bool calls = true, memory = true;
        for (uint32_t which = 0; which < 8; ++which)
        {
            Placed left, seen;
            const auto prepare = [&] {
                // Each begins with the renderer again.
                building::MapLeft(0);
                r::g_ready.clear();
                Draw(all);
                for (uint32_t i = 0; i < 3; ++i)
                    if (which >> i & 1)
                        r::g_ready.insert(NumberOf(i));
            };
            for (uint32_t i = 0; i < 3; ++i)
                (which >> i & 1 ? left : seen).push_back(all[i]);
            prepare();
            const Trace with = Draw(all);
            const std::vector<uint8_t> after = Memory();
            calls &= with == Without(alone, left) && Drew(with) == seen && Told().told.drawCount == left.size();
            prepare();
            r::g_ready.clear();
            Draw(seen);
            const std::vector<uint8_t> never = Memory();
            for (size_t i = 0; i < after.size(); ++i)
            {
                const uintptr_t at = kData + i;
                // Whether the last group passed is a room: written by the pass for each, before its draw. The pool the openings are
                // given back to.
                if (after[i] == never[i] || (at >= off::s_curGroupIsInterior && at < off::s_curGroupIsInterior + 4) || (at >= 0x00ADF6A8 && at < 0x00ADF6B4))
                    continue;
                if (memory)
                    std::printf("  left out %u: %s%zX is %02X, and %02X without them in view\n", which, at < kDataEnd ? "0x" : "the device +", at < kDataEnd ? at : i - (kDataEnd - kData),
                                after[i], never[i]);
                memory = false;
            }
        }
        Check(calls, "none, the first, the last, any or all left out: the client's calls less those draws, the others' the same one by one");
        Check(memory, "and all the client keeps, with the device's states, is as after a pass that never had them in view");
        CHECK(r::g_invalid == 0 && building::Now().astray == 0);
    }

    /// What the first draw of a group does to it once is done for one left out: the models of the room take their light there.
    void Doors()
    {
        const auto colours = [](bool byRenderer) {
            Fresh();
            Building one("world\\wmo\\doors.wmo", 1);
            CMapObjGroup& group = *one.object.root->m_mapObjGroupArray[0];
            const Bytes made(reinterpret_cast<uint8_t*>(group.m_colorVertexList), reinterpret_cast<uint8_t*>(group.m_colorVertexList) + 36);
            if (byRenderer)
            {
                // Told and ready before it is ever drawn.
                InView(one.all), r::NewFrame(), r::g_light = true;
                Pass();
                ReadyBut();
            }
            Draw(one.all);
            CHECK(Drew(g_trace).empty() == byRenderer);
            const Bytes after(reinterpret_cast<uint8_t*>(group.m_colorVertexList), reinterpret_cast<uint8_t*>(group.m_colorVertexList) + 36);
            CHECK(after != made && (group.m_unkLoadedFlag & 2));
            return after;
        };
        const Bytes client = colours(false);
        Check(colours(true) == client, "the colours a draw lessens at the doors once are so for a group never drawn by the client");
    }

    // --- back to the client ----------------------------------------------------------------------------------------------------------

    void TurnedOff()
    {
        Fresh();
        Building one("world\\wmo\\off.wmo");
        const Trace alone = (Draw(one.all), Draw(one.all));
        ReadyBut(), Draw(one.all);
        CHECK(Told().told.drawCount == 4);
        g_settings.BuildingsByRenderer = false;
        Check(Draw(one.all) == alone && r::g_calls == std::vector<std::string>{"clear"}, "turned off: the client draws everything in that very pass, the renderer forgets");
        CHECK(Draw(one.all) == alone && r::g_calls.empty());
        g_settings.BuildingsByRenderer = true;
        CHECK(Draw(one.all) == alone && r::g_groups.size() == 4);
        ReadyBut(), Draw(one.all);
        CHECK(Told().told.drawCount == 4 && Drew(g_trace).empty());
        // The map left: all told again, begun again.
        building::MapLeft(0);
        CHECK(Logged("of the placed groups in view of a frame the renderer drew") == 1);
        r::g_ready.clear();
        CHECK(Draw(one.all) == alone && r::g_calls[0] == "clear" && Told().told.drawCount == 0);
        ReadyBut({NumberOf(1)});
        CHECK(Draw(one.all) == alone);
    }

    /// Groups left to the renderer that the client's pass never comes to.
    void Astray()
    {
        Fresh();
        Building one("world\\wmo\\astray.wmo");
        const Trace alone = (Draw(one.all), Draw(one.all));
        ReadyBut(), Draw(one.all);
        const auto lost = [&] {
            r::NewFrame(), r::g_light = true;
            Set(one.all);
            Pass();   // the list told, the client's pass not run
        };
        for (uint32_t i = 0; i + 1 < building::kMostAstray; ++i)
            lost();
        CHECK(Logged("4 placed groups were left to the renderer, the client's pass came to such a group 0 times") == 1 && building::Now().astray == building::kMostAstray - 1);
        Draw(one.all);   // one that agrees: counted from none again
        CHECK(Drew(g_trace).empty());
        for (uint32_t i = 0; i + 1 < building::kMostAstray; ++i)
            lost();
        CHECK(Draw(one.all) != alone && Logged("the client draws every building until the next map") == 0);
        for (uint32_t i = 0; i < building::kMostAstray; ++i)
            lost();
        CHECK(Logged("the client draws every building until the next map") == 1 && Logged("such a group") == 1);
        Check(Draw(one.all) == alone && Draw(one.all) == alone && r::g_calls.empty(), "passes in a row that miss what was left out: the client draws all, as switched off");
        building::MapLeft(0);
        Draw(one.all), ReadyBut(), Draw(one.all);
        Check(Told().told.drawCount == 4 && Drew(g_trace).empty(), "until the next map");
    }

    void Says()
    {
        Fresh();
        Building one("world\\wmo\\says.wmo"), two("world\\wmo\\waits.wmo", 2), blended("world\\wmo\\never.wmo", 1, {.blend = 2});
        const Placed all = Both(Both(one.all, two.all), blended.all);
        Draw(all);
        ReadyBut({NumberOf(5)});
        for (int i = 0; i < 4; ++i)
            Draw(all);
        const std::vector<std::string> lines = building::Lines(571, false);
        for (const std::string& line : lines)
            std::printf("  %s\n", line.c_str());
        Check(lines.size() == 4 && lines[0].find("the renderer drew 3.2 and the client 3.8: 2.0 not ready, 0.8 ready in a building that waits for another of its groups, "
                                                 "1.0 of a building not to be told; 1 of 3 places are the renderer's now") != std::string::npos,
              "the lines say who drew the placed groups, and why the client drew its own");
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        Check(false, why.c_str());
        return test::Result();
    }
    std::printf("the renderer's own checks: %s\n", building_rules::Real() ? "compiled in" : "not given, the stand-in alone");
    Install();
    bind::SetNameSource(&Named);
    building::g_sources = {&r::Service, [](WXL_LightState&) { return false; }, [] { return false; }};
    *reinterpret_cast<uint32_t*>(off::s_mapId) = 0;
    Device();
    Calls();
    ClientAlone();

    static WXL_Api api = {};
    api.structSize = sizeof api, api.apiVersion = WXL_API_VERSION;
    api.HookAttach = &Attach;
    api.Log = &TakeLog;
    wxl::Bind(&api, "wxl-modern-wmo");
    // Its draw of a group not observed: nothing is left out.
    wxl_modern_wmo::install::InstallPass();
    g_settings.BuildingsByRenderer = true;
    Draw(g_one->all), ReadyBut();
    Check(Draw(g_one->all) == g_alone && Told().told.drawCount == 0, "the client's draw of a group not observed: none is asked for");
    CHECK(Logged("draws none of them") == 1);
    wxl_modern_wmo::install::InstallRenderGroup();

    SwitchedOff();
    g_one.reset(), g_blended.reset();
    WholeStart();
    ComesLater();
    NewSession();
    Refused();
    Twice();
    EmptyGroup();
    Unreachable();
    LeftBehind();
    Doors();
    TurnedOff();
    Astray();
    Says();
    CHECK(r::g_disagreements == 0);
    return test::Result();
}
