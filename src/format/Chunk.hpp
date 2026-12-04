// SPDX-License-Identifier: GPL-3.0-or-later
// A map object file chunk's handler: the SDK's layout of the chunk (wxl/formats/WmoFormat.hpp) and what takes its data.

#pragma once

#include "wxl/formats/WmoFormat.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace wxl_modern_wmo::format
{
    /// What the chunk's data goes to.
    enum class Destination : uint8_t
    {
        Client,    ///< the client's own structures (its loaders, replaced natively)
        Extension, ///< a system this extension adds (new lights, ambient volumes, distance groups...)
    };

    /// One chunk id of one file kind and version: its layout (the SDK's row) and its destination.
    struct Handler : wxl::formats::wmo::ChunkInfo
    {
        Destination destination;
    };

    /// The handlers of an SDK table: a row whose tag is in `extension` goes to the extension (every row when
    /// `allExtension`), the others to the client.
    template <size_t N>
    constexpr std::array<Handler, N> Assign(const std::array<wxl::formats::wmo::ChunkInfo, N>& rows,
                                            std::span<const uint32_t> extension, bool allExtension = false)
    {
        std::array<Handler, N> out{};
        for (size_t i = 0; i < N; ++i)
        {
            bool takes = allExtension;
            for (const uint32_t tag : extension)
                takes = takes || tag == rows[i].tag;
            out[i] = Handler{rows[i], takes ? Destination::Extension : Destination::Client};
        }
        return out;
    }
}
