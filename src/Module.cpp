// SPDX-License-Identifier: GPL-3.0-or-later
// wxl-modern-wmo: map object files of newer clients read natively by the client. Entry point.

#include "ModernWmo.hpp"
#include "bind/Census.hpp"
#include "bind/Names.hpp"
#include "building/Buildings.hpp"
#include "building/Lamps.hpp"
#include "draw/DiagnosticsSettings.settings.hpp"
#include "draw/DrawSettings.settings.hpp"
#include "draw/MapLightSettings.settings.hpp"
#include "draw/MapLights.hpp"
#include "draw/Programs.hpp"
#include "lod/LodSettings.settings.hpp"
#include "minimap/MinimapSettings.settings.hpp"
#include "native/Install.hpp"
#include "native/NativeSettings.settings.hpp"

#include <wxl/Fdid.hpp>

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
    // One settings struct per module, all in the extension's one ini section.
    Settings<ModernWmoNativeSettings> m_native;
    Settings<ModernWmoLodSettings> m_lod;
    Settings<ModernWmoDrawSettings> m_draw;
    Settings<ModernWmoDiagnosticsSettings> m_diagnostics;
    Settings<ModernWmoMapLightSettings> m_mapLight;
    Settings<ModernWmoMinimapSettings> m_minimap;

    void OnStart() override
    {
        m_native.Start();
        m_lod.Start();
        m_draw.Start();
        m_mapLight.Start();
        wxl_modern_wmo::draw::maplight::Follow(&m_mapLight.Values());
        m_minimap.Start();
        // The last: of the groups an extension declares, the core keeps the last one for /wxl get and /wxl set.
        m_diagnostics.Start();
        g_fdid.OnReady([](Fdid&) { wxl_modern_wmo::bind::SetNameSource(&NameFromService); });
        // The map object programs compiled (or read from the cache) before the client makes its device; a program that
        // cannot be made leaves its shader ids to the client's stock families.
        if (m_native.Values().Enabled)
            wxl_modern_wmo::draw::programs::Adopt(wxl_modern_wmo::draw::programs::Build({}));
        wxl_modern_wmo::InstallNative({m_native.Values(), m_lod.Values(), m_draw.Values(), m_diagnostics.Values(),
                                       m_minimap.Values()});
    }

    // The placements are prepared, the ground and the buildings not drawn yet.
    void OnWorldRender(void*) override { wxl_modern_wmo::building::lamps::Frame(); }

    void OnWorldLeave(MapId map) override
    {
        wxl_modern_wmo::bind::census::MapLeft(map);
        wxl_modern_wmo::building::MapLeft(map);
        wxl_modern_wmo::building::lamps::Log(map, true);
    }
};

Export<ModernWmo> extension;
