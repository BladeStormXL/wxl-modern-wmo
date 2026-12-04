// SPDX-License-Identifier: GPL-3.0-or-later
// FileDataID -> the canonical name the client opens: the names service's path, else "fdid\<id>.<ext>".

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// Room for any name NameOf writes.
    inline constexpr uint32_t kNameSize = 260;

    /// Where names come from: a path valid for the session, or null when nothing names the id.
    using NameSource = const char* (*)(uint32_t fileDataId);

    /// Sets the source (the names service, or a test's); null: no source, every id takes its fallback name.
    void SetNameSource(NameSource source);

    /// The name of a FileDataID as the client's file layer opens it: the source's path, else the fallback
    /// "fdid\<id>.<extension>". False (and the fallback written) when nothing names it; the first time there is
    /// no source at all is logged.
    bool NameOf(uint32_t fileDataId, const char* extension, char (&out)[kNameSize]);
}
