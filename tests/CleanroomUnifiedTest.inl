// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's cases of the unified colour pass and of the shadow pass beside Wow.exe's own, from the same state:
// the default texture in streaming mode, textures not made, no context, no batch, batches marked drawn already, each
// material flag alone and mixed, the emissive colour's saturation, the translucent diffuse shader, exterior groups.
// Ours alone: the empty group given back before its buffers (SkipEmptyGroups), a newer root's blended batches drawn
// last without depth writes, the decals' depth bias. The shadow pass with its merge off: the same calls, world
// transform, states and timers; with it on: the same indices drawn in fewer draws, the first batch's texture bound.
// Part of DrawTest.cpp: inside its anonymous namespace, after DrawStockFolder.inl.

    /// A texture handle whose device texture is not made (TextureGetGxTex gives null for it).
    uintptr_t g_missingHandle = 0;
    void* __cdecl GetGxTexMissing(void* handle, int a, int b)
    {
        Rec({11, reinterpret_cast<uintptr_t>(handle), static_cast<uintptr_t>(a), static_cast<uintptr_t>(b)});
        if (!handle || reinterpret_cast<uintptr_t>(handle) == g_missingHandle)
            return nullptr;
        return static_cast<uint8_t*>(handle) + 0x1000;
    }
    int32_t __cdecl NotOpaque(void* t) { Rec({13, reinterpret_cast<uintptr_t>(t)}); return 0; }
    char __cdecl CullEvery(void* batch) { Rec({12, reinterpret_cast<uintptr_t>(batch)}); return 1; }

    /// Whether the trace holds the call.
    bool Holds(std::initializer_list<uintptr_t> call)
    {
        return std::find(g_trace.begin(), g_trace.end(), std::vector<uintptr_t>(call)) != g_trace.end();
    }

    /// The unified pass's cases beside Wow.exe's on a made-up stock group (an indoor box, a transition batch and an
    /// ordinary one, both on material 0).
    void UnifiedCases()
    {
        Bytes rootFile = MakeRoot(true, false, false, 1);
        rootFile[20 + 0x3C] |= 0x2;
        Bytes groupFile = MakeBox(Layout::Client, 0);
        static CMapObj root;
        static CMapObjGroup group;
        LoadPair(root, rootFile, group, groupFile, 0);
        auto* device = reinterpret_cast<CGxDevice*>(g_device);
        SMOMaterial& material = root.m_materialList[0];
        const SMOMaterial saved = material;
        const int32_t groupFlags = group.m_flags;
        const int32_t batchCount = group.m_batchListCount;
        auto restore = [&] {
            material = saved;
            group.m_flags = groupFlags;
            group.m_batchListCount = batchCount;
            device->m_context = 1;
            g_missingHandle = 0;
            stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&GetGxTex));
            stock::Stub(off::TextureIsOpaque, reinterpret_cast<const void*>(&IsOpaque));
        };
        // Each case from the first draw of the frame, the client's shaders on and off.
        auto agrees = [&](uint32_t index, const std::function<void()>& setup) {
            bool same = true;
            for (int32_t shaders : {1, 0})
                same = UnifiedAgrees(root, group, groupFile, index, 2, shaders, setup) && same;
            restore();
            return same;
        };
        auto streaming = [](CTexture* fallback) {
            Global<int32_t>(off::CMap::s_isStreamingMode) = 1;
            Global<CTexture*>(off::CWorldScene::s_defaultTexture) = fallback;
        };
        auto* const fallback = reinterpret_cast<CTexture*>(0x9900);

        Check(agrees(0, [&] { streaming(fallback); material.m_runTimeData[2] = 0, material.m_runTimeData[3] = 0; }),
              "unified: streaming mode, both textures absent, drawn with the default texture as Wow.exe draws them");
        Check(Holds({6, GxRs_Texture0, 0xA900}) && Holds({6, GxRs_Texture1, 0}), "unified: the default texture stands in for the first one only");
        Check(agrees(0, [&] { streaming(nullptr); material.m_runTimeData[2] = 0; }) && Calls(1).empty(),
              "unified: streaming mode without a default texture, the first texture absent: no draw, as Wow.exe");
        Check(agrees(0, [&] {
                  stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&GetGxTexMissing));
                  g_missingHandle = 0x7700, material.m_runTimeData[3] = 0x7700;
              }) && Calls(1).empty(),
              "unified: the second texture not made, no default texture: no draw, as Wow.exe");
        Check(agrees(0, [&] {
                  stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&GetGxTexMissing));
                  streaming(fallback);
                  g_missingHandle = 0x7700, material.m_runTimeData[3] = 0x7700;
              }) && Holds({6, GxRs_Texture1, 0xA900}),
              "unified: the second texture not made, drawn with the default texture as Wow.exe draws it");
        Check(agrees(0, [&] { device->m_context = 0; }), "unified: no device context (no cached state set), as Wow.exe");
        Check(agrees(0, [&] { group.m_batchListCount = 0; }), "unified: a group of no batch: buffers, push, caches and pop as Wow.exe");
        // The marks set by the case itself: earlier draws leave theirs in the file.
        auto marks = [&](bool first, bool second) {
            SMOBatch* const b = group.m_batchList;
            b[0].m_flags = static_cast<uint8_t>((b[0].m_flags & 0x0F) | (first ? 0xF0 : 0));
            b[1].m_flags = static_cast<uint8_t>((b[1].m_flags & 0x0F) | (second ? 0xF0 : 0));
        };
        Check(agrees(1, [&] { marks(true, false); }) && Calls(1).size() == 1 && agrees(1, [&] { marks(true, true); }) &&
                  Calls(1).empty(),
              "unified: batches marked drawn already, a later draw of the frame (index 1): left as Wow.exe leaves them");

        bool same = true;
        for (uint32_t flags : {0x1u, 0x2u, 0x4u, 0x10u, 0x20u, 0x40u, 0x80u, 0xFFu, 0x21u, 0xC2u, 0x14u, 0x35u, 0x63u})
            same = agrees(0, [&] { material.m_flags = flags; }) && same;
        Check(same, "unified: each material flag (0x1 to 0x80) alone and mixed, as Wow.exe");
        Check(agrees(0, [&] {
                  Global<uint32_t>(off::s_emissiveAmbient) = 0x80808080;
                  const uint32_t glow = 0x80808080;
                  std::memcpy(&material.m_frameSidnColor, &glow, 4);
                  material.m_flags = 0x10;
              }) && Holds({14, 0x007F7F7F}),
              "unified: ambient and night glow 0x80808080: b, g, r saturated and halved, a wrapped to 0, as Wow.exe");
        Check(agrees(0, [&] {
                  stock::Stub(off::TextureIsOpaque, reinterpret_cast<const void*>(&NotOpaque));
                  material.m_shader = 0, material.m_blendMode = 0;
              }) && Holds({16, 0x7800 + 0x10 * 4}),
              "unified: a diffuse material without blending on a texture not opaque takes shader 4, as Wow.exe");
        same = agrees(0, [&] { group.m_flags = groupFlags | 0x8; }) && agrees(0, [&] { group.m_flags = groupFlags | 0x40; });
        same = agrees(0, [&] { group.m_flags = groupFlags | 0x8, material.m_flags = 0x1; }) && same;
        Check(same, "unified: exterior groups (0x8, 0x40), lit and unlit materials, as Wow.exe");
        same = agrees(0, [&] { Global<int32_t>(off::s_shadowInterior) = 0; }) &&
               agrees(0, [&] { Global<int32_t>(off::s_shadowInterior) = 1; });
        Check(same, "unified: the shadow cache at 0 or 1 before the group (GetShadowValue giving 3), as Wow.exe");
    }

    /// Ours alone: the empty group's skip, a newer root's blended batches last, the decals' bias.
    void UnifiedOurs()
    {
        Bytes rootFile = MakeRoot(true, false, false, 1);
        rootFile[20 + 0x3C] |= 0x2;
        Bytes groupFile = MakeBox(Layout::Client, 0);
        static CMapObj root;
        static CMapObjGroup group;
        LoadPair(root, rootFile, group, groupFile, 0);

        // SkipEmptyGroups: the tests made first; no batch left: nothing set, the tests alone in the trace.
        ModernWmoDrawSettings settings{};
        settings.SkipEmptyGroups = true;
        const ModernWmoDrawSettings* liveDraw = draw::Live();
        const ModernWmoDiagnosticsSettings* liveDiagnostics = draw::LiveDiagnostics();
        draw::Follow(&settings, liveDiagnostics);
        stock::Stub(off::CMapObj::CullBatch, reinterpret_cast<const void*>(&CullEvery));
        ResetState(2, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        Check(Calls(8).empty() && Calls(4).empty() && Calls(5).empty() && Calls(12).size() == 2 && g_trace.size() == 2,
              "SkipEmptyGroups: every batch outside the view: no AllocVB, RsPush or RsPop, the two tests alone");
        stock::Stub(off::CMapObj::CullBatch, reinterpret_cast<const void*>(&CullBatch));
        ResetState(2, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        size_t lastTest = 0, firstAlloc = g_trace.size();
        for (size_t k = 0; k < g_trace.size(); ++k)
        {
            if (g_trace[k][0] == 12)
                lastTest = k;
            if (g_trace[k][0] == 8 && firstAlloc == g_trace.size())
                firstAlloc = k;
        }
        Check(Calls(12).size() == 2 && lastTest < firstAlloc && Calls(1).size() == 3,
              "SkipEmptyGroups: the tests made before the buffers, the batches then drawn");
        draw::Follow(liveDraw, liveDiagnostics);

        // The decals: the constant bias set for a decal batch and set back to 0 for the next; the slope bias left set
        // after a decal batch drawn last, for the group's end to put back.
        const float bias = draw::g_config.decalBias, slope = draw::g_config.decalSlope;
        draw::g_config.decalBias = 3e-7f, draw::g_config.decalSlope = 1.0f;
        auto offset = [] { return g_states[GxRs_PolygonOffset].m_value.m_data.f[0]; };
        const uint8_t firstDecal[2] = {1, 0}, lastDecal[2] = {0, 1};
        ResetState(2, 1);
        {
            native::unified::GroupDraw batches(&root, &group, nullptr, false, false, firstDecal, 1, nullptr);
            batches.Batch(0);
            const float set = offset();
            batches.Batch(1);
            Check(set == 3e-7f && offset() == 0.0f && !batches.SlopeSet() && batches.Draws() == 3,
                  "decals: the polygon offset set for the decal batch, back to 0 for the next one, the slope bias back");
        }
        ResetState(2, 1);
        {
            native::unified::GroupDraw batches(&root, &group, nullptr, false, false, lastDecal, 1, nullptr);
            batches.Batch(0);
            batches.Batch(1);
            Check(offset() == 3e-7f && batches.SlopeSet(), "decals: a decal batch drawn last leaves the slope bias for the group's end");
        }
        draw::g_config.decalBias = bias, draw::g_config.decalSlope = slope;

        // A newer root's blended batch drawn after the others, with depth writes off.
        bind::SetNameSource(&FakeNames);
        g_files = {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp"};
        Bytes newerRoot = MakeNewerRoot(1);
        Bytes newerGroup = MakeBox(Layout::Newer);
        static CMapObj newer;
        static CMapObjGroup newerBox;
        LoadPair(newer, newerRoot, newerBox, newerGroup, 0);
        const bind::RootSide* side = bind::SideOf(&newer);
        newerBox.m_transparencyBatchesCount = 0;
        newer.m_materialList[0].m_blendMode = 2;
        ResetState(2, 1);
        g_states[GxRs_DepthWrite].m_value.m_data.i[0] = 1;
        native::CMapObj_UnifiedRender(&newer, nullptr, &newerBox, 0);
        const auto draws = Calls(1);
        size_t depthOff = 0, firstDraw = 0, secondDraw = 0, seen = 0;
        for (size_t k = 0; k < g_trace.size(); ++k)
        {
            if (g_trace[k] == std::vector<uintptr_t>{3, GxRs_DepthWrite} && !depthOff)
                depthOff = k;
            if (g_trace[k][0] == 1 && ++seen <= 2)
                (seen == 1 ? firstDraw : secondDraw) = k;
        }
        Check(side && side->textureIds && draws.size() == 2 && draws[0][2] == 18 && draws[1][2] == 0 && firstDraw < depthOff &&
                  depthOff < secondDraw && g_states[GxRs_DepthWrite].m_value.m_data.i[0] == 0,
              "a newer root's blended batch drawn after the group's others, depth writes off before it");
        bind::SetNameSource(nullptr);
    }

    // The shadow pass's client calls, recorded: the frustum's answer for each group in turn.
    std::vector<int32_t> g_cullAnswers;
    size_t g_cullCalls = 0;
    int32_t __fastcall FrustumCull(void*, void*, const CAaBox* box)
    {
        const int32_t answer = g_cullCalls < g_cullAnswers.size() ? g_cullAnswers[g_cullCalls] : 3;
        ++g_cullCalls;
        uint32_t bits[6];
        std::memcpy(bits, box, sizeof bits);
        Rec({40, static_cast<uintptr_t>(answer), bits[0], bits[1], bits[2], bits[3], bits[4], bits[5]});
        return answer;
    }
    void __cdecl UpdateWorldView() { Rec({41}); }
    void __cdecl ShadowAlphaRef(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        Rec({42, bits});
    }
    void __cdecl DefaultShaders(uint32_t which) { Rec({43, which}); }

    /// Groups made up in memory (their buffers' calls are stubs), with their matrices and the frustum's answers.
    struct ShadowScene
    {
        std::vector<std::unique_ptr<CMapObjGroup>> owned;
        std::vector<std::vector<SMOBatch>> batches;
        std::vector<CMapObjGroup*> groups;
        std::vector<std::unique_ptr<C44Matrix>> matrices;
        std::vector<C44Matrix*> matrixList;
        std::vector<int32_t> cull;
    };

    CMapObj g_shadowRoot;
    SMOMaterial g_shadowMaterials[4];

    SMOBatch ShadowBatchOf(uint32_t start, uint16_t count, uint8_t material, uint8_t flags = 0)
    {
        SMOBatch b{};
        b.m_indexStart = start, b.m_indexCount = count, b.m_vertexStart = static_cast<uint16_t>(start / 3);
        b.m_vertexEnd = static_cast<uint16_t>(start / 3 + 5), b.m_flags = flags, b.m_texture = material;
        return b;
    }

    void AddShadowGroup(ShadowScene& s, std::vector<SMOBatch> batches, uint32_t loaded, uint32_t indexMin, uint32_t indexMax)
    {
        auto group = std::make_unique<CMapObjGroup>();
        std::memset(group.get(), 0, sizeof(CMapObjGroup));
        const float n = static_cast<float>(s.groups.size());
        group->m_bbox.b = {-1.0f - n, -2.0f, -3.0f};
        group->m_bbox.t = {1.0f + n, 2.0f, 3.0f};
        group->m_parent = &g_shadowRoot;
        group->m_unkLoadedFlag = loaded;
        group->m_indexMin = indexMin, group->m_indexMax = indexMax, group->m_vertexMin = 1, group->m_vertexMax = 9;
        s.batches.push_back(std::move(batches));
        group->m_batchList = s.batches.back().empty() ? nullptr : s.batches.back().data();
        group->m_batchListCount = static_cast<int32_t>(s.batches.back().size());
        auto m = std::make_unique<C44Matrix>();
        std::memset(m.get(), 0, sizeof(C44Matrix));
        m->a0 = m->b1 = m->c2 = 1.0f + 0.5f * n, m->d3 = 1.0f, m->d0 = n, m->d1 = 2.0f * n;
        s.groups.push_back(group.get());
        s.matrixList.push_back(m.get());
        s.owned.push_back(std::move(group));
        s.matrices.push_back(std::move(m));
    }

    void ResetShadowRoot()
    {
        std::memset(&g_shadowRoot, 0, sizeof g_shadowRoot);
        std::memset(g_shadowMaterials, 0, sizeof g_shadowMaterials);
        const uint32_t handles[4] = {0x6000, 0x6100, 0, 0x6300};
        for (uint32_t m = 0; m < 4; ++m)
            g_shadowMaterials[m].m_runTimeData[2] = handles[m];
        g_shadowMaterials[1].m_blendMode = 1;   // alpha key: cuts texels
        g_shadowRoot.m_materialList = g_shadowMaterials;
        g_shadowRoot.m_materialsCount = 4;
    }

    struct ShadowResult
    {
        std::vector<std::vector<uintptr_t>> calls;      ///< without TextureGetGxTex
        std::vector<std::vector<uintptr_t>> textures;   ///< TextureGetGxTex in order
        std::vector<uint8_t> world;                     ///< the world transform's stack
        std::vector<uint32_t> state;                    ///< globals and the 512 states
        std::vector<uint32_t> timers;
        bool operator==(const ShadowResult&) const = default;
    };
    using ShadowFn = void(__cdecl*)(void*, uint32_t, void*, const C44Matrix&, CFrustum&);

    ShadowResult RunShadow(ShadowFn fn, ShadowScene& s, uint32_t count, const std::function<void()>& setup)
    {
        ResetState(0, 1);
        CGxMatrixStack& world = reinterpret_cast<CGxDevice*>(g_device)->m_xforms[GxXform_World];
        std::memset(&world, 0, sizeof world);
        world.m_level = 1;
        for (uint32_t k = 0; k < 4; ++k)
        {
            world.m_flags[k] = F_Identity | 0x10;
            float* f = &world.m_mtx[k].a0;
            for (int i = 0; i < 16; ++i)
                f[i] = static_cast<float>(k * 16 + i);
        }
        g_cullCalls = 0;
        g_cullAnswers = s.cull;
        for (CMapObjGroup* g : s.groups)
            g->m_timer = 5.0f;
        if (setup)
            setup();
        C44Matrix translation{};
        translation.a0 = translation.b1 = translation.c2 = translation.d3 = 1.0f;
        translation.d0 = 10.0f, translation.d1 = 20.0f, translation.d2 = 30.0f;
        static CFrustum frustum{};
        fn(s.groups.data(), count, s.matrixList.data(), translation, frustum);
        ShadowResult r;
        for (const auto& c : g_trace)
            (c[0] == 11 ? r.textures : r.calls).push_back(c);
        const auto* bytes = reinterpret_cast<const uint8_t*>(&world);
        r.world.assign(bytes, bytes + sizeof world);
        r.state = Snapshot();
        for (CMapObjGroup* g : s.groups)
        {
            uint32_t bits;
            std::memcpy(&bits, &g->m_timer, 4);
            r.timers.push_back(bits);
        }
        return r;
    }

    const ShadowFn kWowShadow = reinterpret_cast<ShadowFn>(off::CMapObj::RenderMapObjGroupsShadowMap);

    /// Wow.exe's shadow pass and ours with its merge off, from the same state: everything equal.
    bool ShadowAgrees(ShadowScene& s, uint32_t count, const std::function<void()>& setup = {})
    {
        const ShadowResult a = RunShadow(kWowShadow, s, count, setup);
        native::shadow::SetMerge(false);
        const ShadowResult b = RunShadow(&native::CMapObj_RenderMapObjGroupsShadowMap, s, count, setup);
        native::shadow::SetMerge(true);
        const bool same = a == b && !a.calls.empty();
        if (!same)
            std::printf("  shadow differs: calls %zu / %zu (%d), textures %d, world %d, states %d, timers %d\n", a.calls.size(),
                        b.calls.size(), a.calls == b.calls, a.textures == b.textures, a.world == b.world, a.state == b.state,
                        a.timers == b.timers);
        return same;
    }

    /// The draws of a run: first index, count, and the texture bound on stage 0 just before.
    std::vector<std::array<uintptr_t, 3>> ShadowDraws(const ShadowResult& r)
    {
        std::vector<std::array<uintptr_t, 3>> out;
        uintptr_t texture = 0;
        for (const auto& c : r.calls)
        {
            if (c[0] == 6 && c[1] == GxRs_Texture0)
                texture = c[2];
            if (c[0] == 1)
                out.push_back({c[2], c[3], texture});
        }
        return out;
    }

    void ShadowCases()
    {
        stock::Stub(off::CFrustum::Cull, reinterpret_cast<const void*>(&FrustumCull));
        stock::Stub(off::CShaderEffect::UpdateWorldViewMatrix, reinterpret_cast<const void*>(&UpdateWorldView));
        stock::Stub(off::CShaderEffect::SetAlphaRef, reinterpret_cast<const void*>(&ShadowAlphaRef));
        stock::Stub(off::CShaderEffect::SetDefaultShaders, reinterpret_cast<const void*>(&DefaultShaders));
        ResetShadowRoot();
        auto* device = reinterpret_cast<CGxDevice*>(g_device);

        ShadowScene s;
        AddShadowGroup(s, {ShadowBatchOf(0, 6, 0)}, 0, 0, 5);                              // outside the frustum
        AddShadowGroup(s, {}, 0, 0, 5);                                                    // no batch: Cull not asked
        AddShadowGroup(s, {ShadowBatchOf(0, 36, 0)}, 0x4, 0, 35);                          // all opaque
        AddShadowGroup(s, {ShadowBatchOf(0, 36, 0)}, 0x4, 10, 5);                          // all opaque, range reversed
        AddShadowGroup(s, {ShadowBatchOf(0, 6, 0), ShadowBatchOf(6, 6, 0), ShadowBatchOf(12, 6, 1), ShadowBatchOf(18, 6, 2),
                           ShadowBatchOf(24, 6, 0), ShadowBatchOf(30, 0, 3), ShadowBatchOf(30, 6, 3), ShadowBatchOf(40, 6, 0)},
                       0, 0, 45);                                                          // batch by batch
        AddShadowGroup(s, {ShadowBatchOf(0, 6, 1), ShadowBatchOf(6, 6, 1)}, 0, 0, 11);     // every batch alpha-keyed
        s.cull = {0, 3, 3, 3, 3};
        const uint32_t all = static_cast<uint32_t>(s.groups.size());

        Check(ShadowAgrees(s, 0), "shadow: no group: push and pop alone, as Wow.exe");
        Check(ShadowAgrees(s, all), "shadow, merge off: a group outside, one of no batch, all-opaque ones (one reversed), batches with "
                                    "holes, alpha keys and no texture, as Wow.exe (calls, textures, world transform, states, timers)");
        Check(ShadowAgrees(s, all, [] { g_states[GxRs_Texture0].m_value.m_data.u[0] = 0x1234; }),
              "shadow, merge off: stage 0 holding a texture before an all-opaque group, as Wow.exe");
        Check(ShadowAgrees(s, all, [&] { device->m_context = 0; }), "shadow, merge off: no device context, as Wow.exe");
        device->m_context = 1;

        // The merge on, over the batch-by-batch group alone: the same indices in fewer draws, each draw with its first
        // batch's texture.
        ShadowScene merged;
        AddShadowGroup(merged, s.batches[4], 0, 0, 45);
        const ShadowResult wow = RunShadow(kWowShadow, merged, 1, {});
        const ShadowResult ours = RunShadow(&native::CMapObj_RenderMapObjGroupsShadowMap, merged, 1, {});
        const auto a = ShadowDraws(wow), b = ShadowDraws(ours);
        std::set<uintptr_t> indicesA, indicesB;
        for (const auto& d : a)
            for (uintptr_t i = d[0]; i < d[0] + d[1]; ++i)
                indicesA.insert(i);
        bool firstTexture = true;
        for (const auto& d : b)
        {
            for (uintptr_t i = d[0]; i < d[0] + d[1]; ++i)
                indicesB.insert(i);
            const auto it = std::find_if(a.begin(), a.end(), [&](const auto& w) { return w[0] == d[0]; });
            firstTexture = firstTexture && it != a.end() && (*it)[2] == d[2];
        }
        Check(indicesA == indicesB && b.size() < a.size() && firstTexture && wow.world == ours.world && wow.timers == ours.timers,
              "shadow, merge on: the same indices drawn in fewer draws, each with its first batch's texture");

        // A newer group's wide material (flag 0x2, its id where the box was): ours reads material 3's texture.
        ShadowScene wide;
        SMOBatch b0 = ShadowBatchOf(0, 6, 0, 0x2);
        b0.m_tz = 3;
        AddShadowGroup(wide, {b0}, 0, 0, 5);
        RunShadow(&native::CMapObj_RenderMapObjGroupsShadowMap, wide, 1, {});
        Check(Calls(11).size() == 1 && Calls(11)[0][1] == 0x6300, "shadow: a newer batch's wide material read for its texture");
    }

    void CleanroomUnified()
    {
        UnifiedCases();
        UnifiedOurs();
        ShadowCases();
    }
