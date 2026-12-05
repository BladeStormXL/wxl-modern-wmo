// SPDX-License-Identifier: GPL-3.0-or-later
// The native test's CWorldScene::RenderHorizon beside Wow.exe's own with the device's context set: its render states
// read from an array of the fake device, CGxDevice::IRsDirty and DayNight::GetInfo stubbed to record the state and the
// value then in place. Cases: the fog start equal, different, NaN and -0.0; the fog colour equal and different; the
// world transform's level 0 and 2. Compared: the calls in order with their arguments, the groups and matrices drawn,
// the states, the world transform's level and dirty flag, the lists emptied. Part of NativeStockTest.cpp: inside its
// anonymous namespace, after NativeLodBases.inl (the horizon's helpers of NativeHorizon.inl).

    CGxAppRenderState g_horizonStates[GxRenderStates_Last];
    DayNight::DNInfo g_horizonDayNight;

    void __fastcall HorizonDirty(CGxDevice*, void*, uint32_t state)
    {
        g_horizon.push_back({10, state, g_horizonStates[state].m_value.m_data.u[0]});
    }
    const DayNight::DNInfo* __cdecl HorizonDayNight()
    {
        g_horizon.push_back({11});
        return &g_horizonDayNight;
    }

    /// One run's starting state: the current fog start (bits), the current and the day-night fog colours, the world
    /// transform's level.
    struct HorizonCase
    {
        const char* what;   ///< the check's line
        uint32_t fogStart;
        uint32_t fogColorNow;
        uint32_t fogColorDayNight;
        uint32_t worldLevel;
    };

    struct HorizonRun
    {
        std::vector<std::vector<uintptr_t>> calls;
        std::vector<CMapObjGroup*> groups;
        std::vector<C44Matrix*> matrices;
        std::vector<uint32_t> memory;   ///< the five states, the world transform's level and dirty flag, the lists emptied
    };

    uint32_t FloatWord(float f) { return static_cast<uint32_t>(Bits(f)); }

    HorizonRun RunHorizon(const HorizonCase& c, bool wow, CMapObjDef& def)
    {
        auto& device = *reinterpret_cast<CGxDevice*>(g_horizonDevice);
        std::memset(g_horizonStates, 0, sizeof g_horizonStates);
        g_horizonStates[GxRs_FogStart].m_value.m_data.u[0] = c.fogStart;
        g_horizonStates[GxRs_FogEnd].m_value.m_data.u[0] = FloatWord(1.0f);
        g_horizonStates[GxRs_FogColor].m_value.m_data.u[0] = c.fogColorNow;
        g_horizonStates[GxRs_Fog].m_value.m_data.u[0] = 0;
        g_horizonStates[GxRs_Lighting].m_value.m_data.u[0] = 1;
        std::memcpy(&g_horizonDayNight.m_fog.m_color, &c.fogColorDayNight, sizeof c.fogColorDayNight);
        device.m_xforms[GxXform_World].m_level = c.worldLevel;
        device.m_xforms[GxXform_World].m_dirty = 0;
        List({&def});
        Draw(wow);
        HorizonRun run{g_horizon, g_horizonGroups, g_horizonMatrices, {}};
        for (const EGxRenderState s : {GxRs_FogStart, GxRs_FogEnd, GxRs_FogColor, GxRs_Fog, GxRs_Lighting})
            run.memory.push_back(g_horizonStates[s].m_value.m_data.u[0]);
        run.memory.push_back(device.m_xforms[GxXform_World].m_level);
        run.memory.push_back(static_cast<uint32_t>(device.m_xforms[GxXform_World].m_dirty));
        run.memory.push_back(HorizonEmpty() ? 1 : 0);
        return run;
    }

    /// Whether Wow.exe's run marked `state` dirty.
    bool Dirtied(const HorizonRun& run, uint32_t state)
    {
        return std::any_of(run.calls.begin(), run.calls.end(), [&](const auto& c) { return c[0] == 10 && c[1] == state; });
    }

    void CleanroomHorizon()
    {
        auto& devicePtr = *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr);
        CGxDevice* const deviceBefore = devicePtr;
        std::memset(g_horizonDevice, 0, sizeof g_horizonDevice);
        for (void*& slot : g_horizonVtable)
            slot = nullptr;
        g_horizonVtable[40] = reinterpret_cast<void*>(&HorizonSetProjection);
        *reinterpret_cast<void***>(g_horizonDevice) = g_horizonVtable;
        auto& device = *reinterpret_cast<CGxDevice*>(g_horizonDevice);
        device.m_context = 1;
        device.m_appRenderStates.m_alloc = device.m_appRenderStates.m_count = GxRenderStates_Last;
        device.m_appRenderStates.m_data = g_horizonStates;
        device.m_projection.a0 = 3.0f;
        device.m_viewport = {{0.125f, 0.875f}, {0.25f, 0.75f}, {0.0f, 1.0f}};
        devicePtr = &device;
        const std::pair<uintptr_t, const void*> stubs[] = {
            {off::CWorldScene::BuildHorizonProjection, reinterpret_cast<const void*>(&HorizonProjection)},
            {off::GxXformSetViewport, reinterpret_cast<const void*>(&HorizonViewport)},
            {off::CGxDevice::RsPush, reinterpret_cast<const void*>(&HorizonRsPush)},
            {off::CGxDevice::RsPop, reinterpret_cast<const void*>(&HorizonRsPop)},
            {off::CGxDevice::XformPushAndSet, reinterpret_cast<const void*>(&HorizonPushAndSet)},
            {off::CGxDevice::IRsDirty, reinterpret_cast<const void*>(&HorizonDirty)},
            {off::DayNight::GetInfo, reinterpret_cast<const void*>(&HorizonDayNight)},
            {off::CMap::RenderLowDetail, reinterpret_cast<const void*>(&HorizonLowDetail)},
            {off::CMapObj::ReadGroup, reinterpret_cast<const void*>(&HorizonReadGroup)},
            {off::CMapObj::RenderMapObjGroupsColor, reinterpret_cast<const void*>(&HorizonDraw)},
        };
        for (const auto& [at, to] : stubs)
            stock::Stub(at, to);
        wxl_modern_wmo::lod::Configure(ModernWmoLodSettings{}, true);
        wxl_modern_wmo::lod::Forget();
        Empty(HorizonList(), offsetof(CMapObjDef, m_horizonLink));
        Empty(HorizonAreas(), offsetof(CMapAreaLow, m_horizonLink));
        *reinterpret_cast<C3Vector*>(off::CWorldScene::s_camPos) = {-10.0f, 20.0f, 3.5f};

        // A root of three groups: one exterior and read, one interior, one unread.
        static CMapObj root;
        static CMapObjGroup groups[3];
        StockHorizonRoot(root, groups, 3, 1, 2);
        static CMapObjDef def;
        std::memset(&def, 0, sizeof def);
        def.m_owner = &root;

        const uint32_t grey = 0xFF808080, blue = 0xFF2040C0;
        const HorizonCase cases[] = {
            {"RenderHorizon with the device's context, the fog start and colour already set, the world level 0: Wow.exe's "
             "calls, states and memory", FloatWord(0.0f), grey, grey, 0},
            {"RenderHorizon with the device's context, the fog start and colour different, the world level 2: Wow.exe's "
             "calls, states and memory", FloatWord(5.0f), blue, grey, 2},
            {"RenderHorizon with the device's context, the fog start NaN: Wow.exe's calls, states and memory", 0x7FC00000u, grey,
             grey, 0},
            {"RenderHorizon with the device's context, the fog start -0.0: Wow.exe's calls, states and memory", 0x80000000u, grey,
             grey, 2},
        };
        for (const HorizonCase& c : cases) {
            const HorizonRun wow = RunHorizon(c, true, def);
            const HorizonRun ours = RunHorizon(c, false, def);
            const bool same = wow.calls == ours.calls && wow.groups == ours.groups && wow.matrices == ours.matrices &&
                              wow.memory == ours.memory && wow.groups.size() == 1;
            if (c.fogStart == 0x7FC00000u || c.fogStart == 0x80000000u)
                std::printf("     Wow.exe with the fog start 0x%08X: %s\n", c.fogStart,
                            Dirtied(wow, GxRs_FogStart) ? "marked dirty and written" : "left as it is");
            if (!same)
                std::printf("     Wow.exe %zu calls, ours %zu\n", wow.calls.size(), ours.calls.size());
            Check(same, c.what);
        }

        for (const auto& [at, to] : stubs)
            stock::Unstub(at);
        devicePtr = deviceBefore;
    }
