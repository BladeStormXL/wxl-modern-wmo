// SPDX-License-Identifier: GPL-3.0-or-later
// A group of the client's code corrected in place, written whole or not at all (low_level).

#include "native/InstallParts.hpp"

#include "wxl/Log.hpp"
#include "wxl/Patch.hpp"

#include <span>

namespace wxl_modern_wmo::install
{
    bool Patch(const char* group, const std::vector<patch::Site>& sites)
    {
        // The core checks each site's expected bytes as it writes; a refusal gives back the sites written before it.
        for (size_t i = 0; i < sites.size(); ++i) {
            const patch::Site& site = sites[i];
            const wxl::Result<void> written = wxl::Patch(site.name, site.address, std::span<const uint8_t>(site.expected, site.size),
                                                         std::span<const uint8_t>(site.bytes, site.size));
            if (written)
                continue;
            wxl::Log::Warn("{}: not patched, {} refused: {}; the client's code is left as it is", group, site.name, written.Message());
            while (i--) {
                const patch::Site& back = sites[i];
                if (!wxl::Patch(back.name, back.address, std::span<const uint8_t>(back.bytes, back.size),
                                std::span<const uint8_t>(back.expected, back.size)))
                    wxl::Log::Warn("{}: {} could not be given back", group, back.name);
            }
            return false;
        }
        return true;
    }
}
