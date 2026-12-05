// SPDX-License-Identifier: GPL-3.0-or-later
// The client's code corrected in place: each site's bytes as Wow.exe holds them and as they are written, by group. The
// installer writes a group whole or not at all (InstallPatches.cpp); the tests write the same sites into their image.

#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace wxl_modern_wmo::patch
{
    /// One run of client bytes (8 at most): what Wow.exe holds there, what is written in its place.
    struct Site
    {
        const char* name = nullptr;
        uintptr_t address = 0;
        uint8_t size = 0;
        uint8_t expected[8] = {};
        uint8_t bytes[8] = {};
    };

    namespace detail
    {
        inline void PutCall(uint8_t* at, uintptr_t from, uintptr_t to)
        {
            const uint32_t rel = static_cast<uint32_t>(to - (from + 5));
            at[0] = 0xE8;
            std::memcpy(at + 1, &rel, sizeof rel);
        }
    }

    /// Whole instructions (5 to 8 bytes) replaced by a call to `to`, padded with NOPs: the code at `to` returns onto
    /// the NOPs, and the client goes on after the site.
    inline Site CallOver(const char* name, uintptr_t address, std::initializer_list<uint8_t> expected, uintptr_t to)
    {
        Site site{name, address, static_cast<uint8_t>(std::min<size_t>(expected.size(), sizeof site.expected))};
        std::copy_n(expected.begin(), site.size, site.expected);
        std::memset(site.bytes, 0x90, sizeof site.bytes);
        detail::PutCall(site.bytes, address, to);
        return site;
    }

    /// A call of `from` redirected to `to`.
    inline Site Redirect(const char* name, uintptr_t address, uintptr_t from, uintptr_t to)
    {
        Site site{name, address, 5};
        detail::PutCall(site.expected, address, from);
        detail::PutCall(site.bytes, address, to);
        return site;
    }

    /// A 32-bit operand (a displacement or an immediate) replaced.
    inline Site Operand(const char* name, uintptr_t address, uint32_t expected, uint32_t value)
    {
        Site site{name, address, 4};
        std::memcpy(site.expected, &expected, sizeof expected);
        std::memcpy(site.bytes, &value, sizeof value);
        return site;
    }

    /// The batch material read by the classic draws (CMapObj::InteriorRender, ExteriorRender, RenderGroupColorTex and
    /// RenderMapObjGroupsColor): a call to an adapter per site, which reads it as bind::BatchMaterial does
    /// (PatchMaterial.cpp).
    std::vector<Site> BatchMaterialSites();

    /// The face step of the five debug draws of a group's faces: by the record size their wraps set (PatchFaceStep.cpp).
    std::vector<Site> FaceStepSites();

    /// CMapObjGroup::GetTrisFromQuery: its faces read from bind::g_testFaces and bind::g_hitFaces, a batch made of up
    /// to `hitLimit` hits (PatchQuery.cpp).
    std::vector<Site> QueryResultSites(uint32_t hitLimit);

    /// CMapObj::ReadGroup's call of CMap::SafeOpen, given the name native::ReadGroupFileName chooses
    /// (CMapObj_ReadGroup.cpp).
    Site ReadGroupOpenSite();
}
