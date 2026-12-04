// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group's batches of our programs lit by every map light reaching the group (draw/MapLights.hpp).

#include "draw/MapLights.hpp"

#include "draw/Gx.hpp"
#include "draw/MapLightRows.hpp"
#include "draw/MapLightSettings.hpp"
#include "draw/Retail.hpp"

#include "wxl/Log.hpp"
#include "wxl/MapLight.hpp"
#include "wxl/offsets/CWorldScene.hpp"

#include <algorithm>
#include <chrono>

namespace wxl_modern_wmo::draw::maplight
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        /// The first of the light rows: four a light, after the count row.
        constexpr uint32_t kLightRegister = kMapLightRegister + 1;
        /// The shadow rows of our programs follow the light rows.
        constexpr uint32_t kShadowRegister = 224;
        static_assert(kLightRegister + 4 * kMaxLights <= kShadowRegister, "the light rows end before the shadow rows");

        /// An absent service is looked up again after this many group uploads (a lookup asks the core).
        constexpr uint32_t kRetryUploads = 256;

        wxl::Service<wxl::MapLight> g_service;
        const wxl::MapLight* g_found = nullptr;
        uint32_t g_wait = 0;
        bool g_toldMissing = false;

        const ModernWmoMapLightSettings kDefaults{};
        const ModernWmoMapLightSettings* g_settings = nullptr;

        Keeper g_keeper;

        /// The draws of the minute: group uploads and what they were given.
        struct Minute
        {
            uint64_t groups = 0;       ///< given lights
            uint64_t lights = 0;       ///< their rows
            uint64_t maxReached = 0;   ///< the most reaching one group
            uint64_t truncated = 0;    ///< groups reached by more than kMaxLights
            uint64_t client = 0;       ///< left to the client's lights
        } g_minute;
        std::chrono::steady_clock::time_point g_since;

        /// The service once published, looked up again from time to time while it is not.
        const wxl::MapLight* Published()
        {
            if (g_found)
                return g_found;
            if (g_wait)
            {
                --g_wait;
                return nullptr;
            }
            g_found = g_service.Get();
            if (g_found)
            {
                wxl::Log::Info("map object lights: wxl.maplight found: a group's batches of our programs are lit by every map "
                                 "light reaching the group");
                return g_found;
            }
            g_wait = kRetryUploads;
            if (!g_toldMissing)
            {
                g_toldMissing = true;
                wxl::Log::Info("map object lights: wxl.maplight is missing (it is published by wxl-modern-scene): groups are lit "
                                 "by the client's 4 lights");
            }
            return nullptr;
        }

        /// The group's lights for this draw, in its space.
        Placed Lights(const CMapObjGroup* group)
        {
            const wxl::MapLight* service = Published();
            if (!service || !group)
                return {};
            const ModernWmoMapLightSettings& settings = g_settings ? *g_settings : kDefaults;
            const CGxMatrixStack& stack = gx::Device()->m_xforms[GxXform_World];
            const float* world = reinterpret_cast<const float*>(&stack.m_mtx[stack.m_level]);
            const float* camera = reinterpret_cast<const float*>(off::CWorldScene::s_camPos);
            const float low[3] = {group->m_bbox.b.x, group->m_bbox.b.y, group->m_bbox.b.z};
            const float high[3] = {group->m_bbox.t.x, group->m_bbox.t.y, group->m_bbox.t.z};
            return g_keeper.Place(*service, group, world, low, high, camera,
                                  {settings.MapLightGroupCache, settings.MapLightGroupCache && settings.MapLightModelRows});
        }

        /// The minute's counts told, each minute with a draw.
        void Tick()
        {
            const auto now = std::chrono::steady_clock::now();
            if (g_since == std::chrono::steady_clock::time_point{})
                g_since = now;
            if (now - g_since < std::chrono::seconds(60))
                return;
            g_since = now;
            const Minute minute = g_minute;
            const Counts counts = g_keeper.TakeCounts();
            g_minute = {};
            if (!minute.groups && !minute.client)
                return;
            wxl::Log::Info("map object lights: last minute: {} group draws lit by every map light reaching them ({:.2f} lights a "
                             "group, {} at most reaching one, {} groups past {}: the weakest left out); {} left to the client's lights "
                             "(no map light reaching them, or no service), {} with a world transform not inverted; the service asked {} "
                             "times ({} for a placement not kept yet, {} for new lights or colours), {} draws given the rows kept, "
                             "{} given their rows as kept in the group's space and {} placed; {} placements kept, {} forgotten with "
                             "their group",
                             minute.groups, minute.groups ? static_cast<double>(minute.lights) / static_cast<double>(minute.groups) : 0.0,
                             minute.maxReached, minute.truncated, kMaxLights, minute.client, counts.singular, counts.asked,
                             counts.askedNew, counts.askedLights, counts.kept, counts.modelKept, counts.modelMade, g_keeper.Kept(),
                             counts.forgotten);
        }
    }

    void Follow(const ModernWmoMapLightSettings* settings) { g_settings = settings; }

    void Upload(const CMapObjGroup* group)
    {
        Tick();
        const Placed placed = Lights(group);
        float count[4] = {};
        if (placed.count)
        {
            count[0] = static_cast<float>(placed.count);
            count[1] = 1.0f;
            ++g_minute.groups;
            g_minute.lights += placed.count;
            g_minute.maxReached = std::max<uint64_t>(g_minute.maxReached, placed.reached);
            g_minute.truncated += placed.reached > kMaxLights ? 1 : 0;
        }
        else
        {
            ++g_minute.client;
        }
        gx::VertexConstants(kMapLightRegister, count, 1);
        if (placed.count)
            gx::VertexConstants(kLightRegister, reinterpret_cast<const float*>(placed.rows), 4 * placed.count);
    }

    void Forget(const CMapObjGroup* group) { g_keeper.Forget(group); }
}
