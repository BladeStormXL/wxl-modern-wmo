// SPDX-License-Identifier: GPL-3.0-or-later
// The replaced function groups, installed by the settings that name them.

#pragma once

struct ModernWmoDiagnosticsSettings;
struct ModernWmoDrawSettings;
struct ModernWmoLodSettings;
struct ModernWmoMinimapSettings;
struct ModernWmoNativeSettings;
struct ModernWmoOcclusionSettings;

namespace wxl_modern_wmo
{
    /// The settings of every module, as the extension holds them (they outlive the installer).
    struct InstallSettings
    {
        const ModernWmoNativeSettings& native;
        const ModernWmoLodSettings& lod;
        const ModernWmoDrawSettings& draw;
        const ModernWmoDiagnosticsSettings& diagnostics;
        const ModernWmoOcclusionSettings& occlusion;
        const ModernWmoMinimapSettings& minimap;
    };

    void InstallNative(const InstallSettings& settings);
}
