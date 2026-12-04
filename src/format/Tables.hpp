// SPDX-License-Identifier: GPL-3.0-or-later
// Every handler table, one per file kind and version; a new version is a new table in a new folder.

#pragma once

#include "format/Chunk.hpp"

namespace wxl_modern_wmo::format
{
    namespace v17
    {
        std::span<const Handler> RootHandlers();
        std::span<const Handler> GroupHandlers();
        std::span<const Handler> LodHandlers();
    }

    /// The handler of a chunk id in a file kind, scope and version, or null (the chunk has none): the
    /// SDK's row of it with its destination.
    const Handler* FindHandler(wxl::formats::wmo::FileKind kind, wxl::formats::wmo::Scope scope, uint32_t tag, uint32_t version);

    /// Calls fn(const Handler&) for every handler of every table.
    template <class Fn>
    void EachHandler(Fn&& fn)
    {
        for (auto table : {v17::RootHandlers(), v17::GroupHandlers(), v17::LodHandlers()})
            for (const Handler& h : table)
                fn(h);
    }
}
