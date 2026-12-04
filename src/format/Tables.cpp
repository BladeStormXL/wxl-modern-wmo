// SPDX-License-Identifier: GPL-3.0-or-later
// Handler lookup by file kind, scope, chunk id and version; file kinds by name and by content.

#include "format/Tables.hpp"

#include "wxl/formats/Chunks.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <tuple>
#include <vector>

namespace wxl_modern_wmo::format
{
    namespace
    {
        auto Key(const Handler& h) { return std::make_tuple(h.kind, h.scope, h.tag, h.version); }

        /// Every handler sorted by its key, built on the first lookup.
        const std::vector<const Handler*>& Index()
        {
            static const std::vector<const Handler*> index = [] {
                std::vector<const Handler*> all;
                EachHandler([&](const Handler& h) { all.push_back(&h); });
                std::sort(all.begin(), all.end(), [](const Handler* a, const Handler* b) { return Key(*a) < Key(*b); });
                return all;
            }();
            return index;
        }

        bool Digits(const char* p, size_t n)
        {
            for (size_t i = 0; i < n; ++i)
                if (!std::isdigit(static_cast<unsigned char>(p[i])))
                    return false;
            return true;
        }
    }

    const Handler* Find(FileKind kind, Scope scope, uint32_t tag, uint32_t version)
    {
        const auto& index = Index();
        const auto want = std::make_tuple(kind, scope, tag, version);
        const auto it = std::lower_bound(index.begin(), index.end(), want,
                                         [](const Handler* h, const auto& key) { return Key(*h) < key; });
        return it != index.end() && Key(**it) == want ? *it : nullptr;
    }

    const char* KindName(FileKind kind)
    {
        static const char* const kNames[] = {"root", "group", "lod"};
        return kind < FileKind::Count ? kNames[static_cast<size_t>(kind)] : "?";
    }

    bool KindOf(const char* name, FileKind& kind)
    {
        size_t n = std::strlen(name);
        if (n < 4 || _strnicmp(name + n - 4, ".wmo", 4) != 0)
            return false;
        n -= 4;
        // _lodN after the group number.
        if (n >= 9 && _strnicmp(name + n - 5, "_lod", 4) == 0 && Digits(name + n - 1, 1) && name[n - 9] == '_' &&
            Digits(name + n - 8, 3))
            return kind = FileKind::Lod, true;
        if (n >= 4 && name[n - 4] == '_' && Digits(name + n - 3, 3))
            return kind = FileKind::Group, true;
        return kind = FileKind::Root, true;
    }

    FileKind Sniff(FileKind named, std::span<const uint8_t> bytes)
    {
        using wxl::formats::Tag;
        int index = 0;
        for (const wxl::formats::Chunk& chunk : wxl::formats::Chunks(bytes))
        {
            if (index++ != 1)
                continue;
            if (chunk.tag == Tag("MOHD"))
                return FileKind::Root;
            if (chunk.tag == Tag("MOGP"))
                return named == FileKind::Lod ? FileKind::Lod : FileKind::Group;
            break;
        }
        return named;
    }
}
