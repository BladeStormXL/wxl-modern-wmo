// SPDX-License-Identifier: GPL-3.0-or-later
// wxl-modern-wmo: map object files of newer clients read natively by the client. Entry point.

#include "ModernWmo.hpp"
#include "ModernWmoSettings.settings.hpp"
#include "api/Fdid.hpp"
#include "bind/Names.hpp"
#include "format/Tables.hpp"
#include "native/Install.hpp"

using namespace wxl;

namespace
{
    Service<Fdid> g_fdid;

    /// The names service's path for an id; null while nothing publishes it (the fallback names then).
    const char* NameFromService(uint32_t fileDataId)
    {
        const Fdid* fdid = g_fdid.Get();
        return fdid ? fdid->Name(fileDataId) : nullptr;
    }
}

class ModernWmo : public Extension
{
    Settings<ModernWmoSettings> m_settings;

    void OnStart() override
    {
        m_settings.Start();
        size_t handlers = 0;
        wxl_modern_wmo::format::EachHandler([&](const wxl_modern_wmo::format::Handler&) { ++handlers; });
        Log::Info("map object readers: {} chunk handlers", handlers);
        g_fdid.OnReady([](Fdid&) { wxl_modern_wmo::bind::SetNameSource(&NameFromService); });
        wxl_modern_wmo::InstallNative(m_settings.Values());
    }
};

Export<ModernWmo> extension;
