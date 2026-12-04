// SPDX-License-Identifier: GPL-3.0-or-later
// A map object file walked chunk by chunk, a group's MOGP sub-chunks included, each matched to its handler.

#pragma once

#include "format/Chunk.hpp"

#include "wxl/formats/Chunks.hpp"

namespace wxl_modern_wmo::format
{
    /// The fixed header of a group file's MOGP, before its sub-chunks.
    inline constexpr size_t kGroupHeader = 0x44;

    /// What a walk met: each chunk with its handler (null when it has none) and its layout problem (null).
    struct Visit
    {
        Scope scope;
        const wxl::formats::Chunk& chunk;
        const Handler* handler;
        const char* problem;
    };

    /// The file's version, the chunks walked, and why the walk stopped early (null: it did not).
    struct WalkResult
    {
        uint32_t version = 0;
        uint32_t chunks = 0;
        const char* error = nullptr;
    };

    /// Walks a file of a kind: fn(const Visit&) for every top chunk and every MOGP sub-chunk.
    template <class Fn>
    WalkResult Walk(FileKind kind, std::span<const uint8_t> bytes, Fn&& fn);
}

#include "format/Walk.inl"
