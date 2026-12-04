// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a group file and of its distance groups, version 17: the SDK's layouts, each with what takes its data.
// A distance group (_lodN) has a group's chunks; the client never asks for one, so all of it is the extension's.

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

        /// The group's chunks the extension takes; the client takes the others.
        constexpr uint32_t kExtensionTags[] = {
            Tag("MOC2"), Tag("MOBS"), Tag("MOPB"), Tag("MDAL"), Tag("MNLR"), Tag("MOLP"),
            Tag("MOP2"), Tag("MOLS"), Tag("MLSP"), Tag("MLSS"), Tag("MLSK"), Tag("MOPL"),
            Tag("MOTA"), Tag("MAVR"), Tag("MBVR"), Tag("MFVR"), Tag("MPVR"),
        };

        constexpr std::array<Handler, wxl::formats::wmo::kGroupChunks.size()> kGroup =
            Assign(wxl::formats::wmo::kGroupChunks, kExtensionTags);
        constexpr std::array<Handler, wxl::formats::wmo::kLodChunks.size()> kLod =
            Assign(wxl::formats::wmo::kLodChunks, {}, true);
    }

    std::span<const Handler> GroupHandlers() { return kGroup; }
    std::span<const Handler> LodHandlers() { return kLod; }
}
