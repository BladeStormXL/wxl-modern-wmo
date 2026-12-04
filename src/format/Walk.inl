// SPDX-License-Identifier: GPL-3.0-or-later
// Walk: the version read first (MVER), then the chunks, and a group's MOGP sub-chunks, in file order.

#pragma once

#include "format/Tables.hpp"

namespace wxl_modern_wmo::format
{
    template <class Fn>
    WalkResult Walk(wxl::formats::wmo::FileKind kind, std::span<const uint8_t> bytes, Fn&& fn)
    {
        namespace wmo = wxl::formats::wmo;
        using wxl::formats::Chunk;
        using wxl::formats::Tag;
        WalkResult result;
        const wxl::formats::Chunks top(bytes);
        Chunk version;
        if (top.Find(Tag("MVER"), version) && version.As<uint32_t>())
            result.version = *version.As<uint32_t>();
        auto visit = [&](wmo::Scope scope, const Chunk& chunk) {
            const Handler* h = FindHandler(kind, scope, chunk.tag, result.version);
            fn(Visit{scope, chunk, h, h ? wmo::LayoutProblem(*h, chunk.Size()) : nullptr});
            ++result.chunks;
        };
        for (const Chunk& chunk : top)
        {
            visit(wmo::Scope::Top, chunk);
            if (kind == wmo::FileKind::Root || chunk.tag != Tag("MOGP"))
                continue;
            if (chunk.Size() < wmo::kMogpHeaderSize)
                return result.error = "MOGP is shorter than its header", result;
            const wxl::formats::Chunks inside = wxl::formats::Inside(chunk, wmo::kMogpHeaderSize);
            for (const Chunk& sub : inside)
                visit(wmo::Scope::Mogp, sub);
            if (inside.Error() != wxl::formats::ChunkError::None)
                result.error = "a sub-chunk runs past MOGP";
        }
        if (top.Error() != wxl::formats::ChunkError::None)
            result.error = "a chunk runs past the end of the file";
        return result;
    }
}
