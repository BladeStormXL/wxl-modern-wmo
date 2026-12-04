// SPDX-License-Identifier: GPL-3.0-or-later
// Handler lookup by file kind, scope, chunk id and version.

#include "format/Tables.hpp"

#include <algorithm>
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
    }

    const Handler* FindHandler(wxl::formats::wmo::FileKind kind, wxl::formats::wmo::Scope scope, uint32_t tag, uint32_t version)
    {
        const auto& index = Index();
        const auto want = std::make_tuple(kind, scope, tag, version);
        const auto it = std::lower_bound(index.begin(), index.end(), want,
                                         [](const Handler* h, const auto& key) { return Key(*h) < key; });
        return it != index.end() && Key(**it) == want ? *it : nullptr;
    }
}
