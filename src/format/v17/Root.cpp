// SPDX-License-Identifier: GPL-3.0-or-later
// The root file's chunks, version 17: the SDK's layouts, each with what takes its data.

#include "format/Tables.hpp"

#include "wxl/formats/Chunks.hpp"
#include "wxl/formats/WmoFormat.hpp"

#include <array>
#include <cstdint>

namespace wxl_modern_wmo::format::v17
{
    namespace
    {
        using wxl::formats::Tag;

        /// The root's chunks the extension takes; the client takes the others.
        constexpr uint32_t kExtensionTags[] = {
            Tag("MAVD"), Tag("MBVD"), Tag("MPVD"), Tag("MFED"), Tag("MGI2"), Tag("MNLD"),
            Tag("MDDL"), Tag("MOMX"), Tag("MOUV"), Tag("MOLV"), Tag("MOPE"), Tag("MFOB"),
        };

        constexpr std::array<Handler, wxl::formats::wmo::kRootChunks.size()> kRoot =
            Assign(wxl::formats::wmo::kRootChunks, kExtensionTags);
    }

    std::span<const Handler> RootHandlers() { return kRoot; }
}
