// SPDX-License-Identifier: GPL-3.0-or-later
// The horizon budget between two extensions in one fake core: this extension replaces the client's horizon draw and says
// on the scene's table (wxl.scene, a fake here) that the draw holds every group (0, no bound); the terrain extension
// ($WXL_ADT_DLL, skipped without) loads beside it with its far horizon on. The terrain reads the budget inside its horizon
// pass, which a fake core does not run: the budget it would read is the one checked here.

#include "FakeCore.hpp"

#include "wxl/abi/Scene.h"
#include "wxl/abi/Settings.h"
#include "wxl/abi/Storage.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
    int g_checks = 0, g_failures = 0;
    void Check(bool ok, const char* what)
    {
        ++g_checks;
        g_failures += !ok;
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    }

    // wxl.settings: every extension's declarations at their defaults, but the overrides below.
    struct Setting
    {
        std::string key, value;
    };
    std::vector<Setting>* g_settings = new std::vector<Setting>;   // left to the process exit
    const std::pair<const char*, const char*> kOverrides[] = {{"FarHorizon", "true"}};

    int __cdecl Declare(const WXL_SettingDecl* decls, uint32_t count)
    {
        for (uint32_t i = 0; i < count; ++i) {
            std::string value = decls[i].value;
            for (const auto& [key, to] : kOverrides)
                if (std::string(decls[i].key) == key)
                    value = to;
            g_settings->push_back({decls[i].key, value});
        }
        return WXL_OK;
    }
    const Setting* Find(const char* key)
    {
        for (auto it = g_settings->rbegin(); it != g_settings->rend(); ++it)
            if (key && it->key == key)
                return &*it;
        return nullptr;
    }
    int __cdecl Get(const char* key, char* buffer, uint32_t capacity, uint32_t* length)
    {
        const Setting* s = Find(key);
        if (!s)
            return WXL_E_NOT_FOUND;
        *length = static_cast<uint32_t>(s->value.size());
        if (!buffer || capacity <= s->value.size())
            return WXL_E_INVALID_ARGUMENT;
        std::memcpy(buffer, s->value.c_str(), s->value.size() + 1);
        return WXL_OK;
    }
    int __cdecl Set(const char*, const char*) { return WXL_OK; }
    int __cdecl Visit(WXL_SettingVisitFn, void*) { return WXL_OK; }
    int __cdecl SetOf(const char*, const char*, const char*) { return WXL_OK; }
    const WXL_SettingsApi g_settingsApi = {sizeof(WXL_SettingsApi), WXL_SETTINGS_API_VERSION, &Declare, &Get, &Set, &Visit, &SetOf};

    void __cdecl Provider(WXL_ProvideFn) {}
    void __cdecl Transform(const char*, WXL_TransformFn) {}
    void __cdecl Redirect(WXL_RedirectFn) {}
    const WXL_StorageApi g_storageApi = {sizeof(WXL_StorageApi), WXL_STORAGE_API_VERSION, &Provider, &Transform, &Redirect};

    // wxl.scene: nothing captured, nothing to give but the horizon budget, which is kept as a scene would keep it.
    uint32_t g_budget = WXL_SCENE_HORIZON_CLIENT_GROUPS, g_budgetSets = 0;
    uint32_t __cdecl GetFrame(WXL_SceneFrame*) { return 0; }
    void* __cdecl NoTexture() { return nullptr; }
    uint32_t __cdecl CaptureNormals() { return 0; }
    float __cdecl LinearizeDepth(float) { return 0.0f; }
    uint32_t __cdecl ViewPosition(float, float, float, float*) { return 0; }
    void __cdecl SetHorizonBudget(uint32_t maxGroups) { g_budget = maxGroups, ++g_budgetSets; }
    uint32_t __cdecl GetHorizonBudget() { return g_budget; }
    const WXL_SceneApi g_sceneApi = {sizeof(WXL_SceneApi), WXL_SCENE_API_VERSION, &GetFrame, &NoTexture, &NoTexture,
                                     &CaptureNormals, &LinearizeDepth, &ViewPosition, &SetHorizonBudget, &GetHorizonBudget};

    /// The extension loaded and started as the core would: true when WXL_Load accepted it.
    bool Load(const char* path, const WXL_Api& api)
    {
        HMODULE module = LoadLibraryA(path);
        const auto entry = module ? reinterpret_cast<WXL_LoadFn>(GetProcAddress(module, "WXL_Load")) : nullptr;
        return entry && entry(&api) != 0;
    }

    bool Hooked(const char* label)
    {
        for (const std::string& h : fake::g_hooks)
            if (h.rfind(label, 0) == 0)
                return true;
        return false;
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        std::printf("usage: wxl-modern-wmo-horizon-budget <wxl-modern-wmo.dll>\n");
        return 2;
    }
    fake::Publish(WXL_SETTINGS_API_NAME, WXL_SETTINGS_API_VERSION, const_cast<WXL_SettingsApi*>(&g_settingsApi));
    fake::Publish("wxl.storage", WXL_STORAGE_API_VERSION, const_cast<WXL_StorageApi*>(&g_storageApi));
    fake::Publish(WXL_SCENE_API_NAME, WXL_SCENE_API_VERSION, const_cast<WXL_SceneApi*>(&g_sceneApi));
    const WXL_Api api = fake::MakeApi();

    Check(Load(argv[1], api) && Hooked("CWorldScene::RenderHorizon"), "the map object extension loaded, the client's horizon draw replaced");
    fake::Raise<wxl::events::Event::OnExtensionsLoaded>({1});
    Check(g_budgetSets >= 1 && g_budget == 0, "the horizon budget set on the scene: 0 (no bound)");

    const char* adt = std::getenv("WXL_ADT_DLL");
    if (!adt || !*adt) {
        std::printf("no terrain extension ($WXL_ADT_DLL): the pair is skipped\n");
    } else {
        const bool loaded = Load(adt, api);
        fake::Raise<wxl::events::Event::OnExtensionsLoaded>({2});
        for (uint32_t i = 0; i < 3; ++i)
            fake::Raise<wxl::events::Event::OnUpdate>({0.016f, 100 + 16 * i});
        const Setting* farHorizon = Find("FarHorizon");
        Check(loaded && farHorizon && farHorizon->value == "true" && Hooked("CMapLowDetail::CullHorizonAreas"),
              "the terrain extension loaded beside it with FarHorizon on: its horizon pass attached");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    ExitProcess(g_failures == 0 ? 0 : 1);
}
