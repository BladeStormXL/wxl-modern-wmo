// SPDX-License-Identifier: GPL-3.0-or-later
// What the installer's parts share: a whole replacement or a wrap attached or logged, a group of the client's code
// corrected in place, the parts' own installers, and the viewer's traversal hooks the installer attaches with the
// switches it sets as they are made.

#pragma once

#include "client/Types.hpp"
#include "native/ClientPatches.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"

#include <cstdint>
#include <vector>

struct ModernWmoOcclusionSettings;

namespace wxl_modern_wmo::install
{
    template <class H, class F>
    bool Replace(H& hook, const char* name, uintptr_t address, F* with)
    {
        if (hook.Attach(name, address, with))
            return true;
        wxl::Log::Warn("{}: not replaced", name);
        return false;
    }

    /// A wrap attached on the client's function, its way on being `original` itself: the variable the wrap calls, where
    /// the core writes the chain's next link and rewrites it whenever the chain changes. It keeps the client's function
    /// when the attach fails.
    template <class F>
    bool Wrap(const char* name, uintptr_t address, F* with, F*& original)
    {
        if (wxl::AttachLink(name, address, with, original))
            return true;
        wxl::Log::Warn("{}: not wrapped", name);
        return false;
    }

    /// The sites of `group` written whole: none when the client's bytes at one of them are not the ones expected or a
    /// write is refused (logged; those already written are given back), and the client's code is left as it is.
    bool Patch(const char* group, const std::vector<patch::Site>& sites);

    /// The client's BSP queries at a group's face size (InstallQueries.cpp); false when a part is missing.
    bool InstallWidePolys();

    /// The viewer's traversal observed (InstallTraversal.cpp): its hooks, attached by the installer, and whether the
    /// exterior reopens after it (OutdoorGate) and a split group's family follows the group reached, set by the
    /// installer as their hooks are made.
    void __fastcall RenderWithCallback(client::CMapObjDef* def, void* edx, void* groups);
    void __cdecl CullSortTable(void* rect);
    void __cdecl GroupCallback(uint32_t index, client::CMapObjDef* def);
    extern wxl::Hook<decltype(&RenderWithCallback)> g_renderWithCallback;
    extern wxl::Hook<decltype(&CullSortTable)> g_cullSortTable;
    extern wxl::Hook<decltype(&GroupCallback)> g_groupCallback;
    extern bool g_outdoorGate, g_splitGroups;

    /// The world's map object draw observed (InstallDraw.cpp): a scaled placement's bounds and doodads, the map object
    /// pass framed for the occlusion, and the group draw (LOD off when it is refused).
    void InstallScale();
    void InstallOcclusion(const ModernWmoOcclusionSettings& s);
    void InstallRenderGroup();
}
