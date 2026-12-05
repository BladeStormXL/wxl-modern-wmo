// SPDX-License-Identifier: GPL-3.0-or-later
// The client's code corrected in the test's image of Wow.exe as the installer corrects it in the game: a group of sites
// written while a Patched lives (none when the image's bytes at one of them are not the ones expected), the image's own
// bytes put back after.

#pragma once

#include "native/ClientPatches.hpp"

#include <windows.h>

#include <cstring>
#include <utility>
#include <vector>

namespace test
{
    class Patched
    {
    public:
        explicit Patched(std::vector<wxl_modern_wmo::patch::Site> sites) : m_sites(std::move(sites))
        {
            for (const auto& site : m_sites)
                if (std::memcmp(reinterpret_cast<const void*>(site.address), site.expected, site.size) != 0)
                    return;
            for (const auto& site : m_sites)
                Write(site.address, site.bytes, site.size);
            m_written = true;
        }

        ~Patched()
        {
            if (m_written)
                for (auto site = m_sites.rbegin(); site != m_sites.rend(); ++site)
                    Write(site->address, site->expected, site->size);
        }

        Patched(const Patched&) = delete;
        Patched& operator=(const Patched&) = delete;

        /// True when the group is written.
        explicit operator bool() const { return m_written; }

    private:
        static void Write(uintptr_t at, const uint8_t* bytes, size_t size)
        {
            void* code = reinterpret_cast<void*>(at);
            DWORD old = 0;
            VirtualProtect(code, size, PAGE_EXECUTE_READWRITE, &old);
            std::memcpy(code, bytes, size);
            VirtualProtect(code, size, old, &old);
            FlushInstructionCache(GetCurrentProcess(), code, size);
        }

        std::vector<wxl_modern_wmo::patch::Site> m_sites;
        bool m_written = false;
    };
}
