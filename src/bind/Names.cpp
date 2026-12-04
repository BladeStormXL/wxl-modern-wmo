// SPDX-License-Identifier: GPL-3.0-or-later
// NameOf over the source the extension sets, with the fallback name when nothing names an id.

#include "bind/Names.hpp"

#include "wxl/Log.hpp"
#include "wxl/formats/FileDataIds.hpp"

#include <cstring>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        NameSource g_source = nullptr;
        bool g_toldNoSource = false;
    }

    void SetNameSource(NameSource source) { g_source = source; }

    bool NameOf(uint32_t fileDataId, const char* extension, char (&out)[kNameSize])
    {
        if (const char* name = g_source ? g_source(fileDataId) : nullptr)
        {
            const size_t n = std::strlen(name);
            if (n < kNameSize)
            {
                std::memcpy(out, name, n + 1);
                return true;
            }
        }
        if (!g_source && !g_toldNoSource)
        {
            g_toldNoSource = true;
            wxl::Log::Warn("map objects: no FileDataID names (wxl.fdid): files named by id take fdid\\<id> names");
        }
        char fallback[32];
        wxl::formats::FallbackName(fileDataId, extension, fallback);
        std::memcpy(out, fallback, std::strlen(fallback) + 1);
        return false;
    }
}
