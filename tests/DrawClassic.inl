// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's classic draws corrected in place beside Wow.exe's own: CMapObj::ExteriorRender,
// CMapObj::RenderGroupColorTex and CMapObj::RenderMapObjGroupsColor on a made-up MOPY group, the same draw calls in the
// same order, the same render states, globals, device and group bytes; the four classic draws on an MPY2 group whose
// batches keep their materials wide, and two debug draws of faces on both groups.
// Part of DrawTest.cpp: inside its anonymous namespace, after DrawMadeUp.inl.

    /// A streamed buffer's bytes as the draw hands it to the device, summed (its address differs between runs).
    uintptr_t BufferSum(const CGxBuf* buf)
    {
        for (const auto& b : g_blocks)
            if (&b->buf == buf)
            {
                uint32_t sum = 2166136261u;
                for (const uint8_t v : b->bytes)
                    sum = (sum ^ v) * 16777619u;
                return sum;
            }
        return 0;
    }

    // The primitive calls of the classic draws, recorded with what they point at: the group's arrays, the streamed bytes.
    void __cdecl PrimVertexArrays(uint32_t count, const C3Vector* position, uint32_t positionStride, const C3Vector* normal,
                                  uint32_t normalStride, const CImVector* color, uint32_t colorStride, const C2Vector* tex0,
                                  uint32_t tex0Stride, const C2Vector* tex1, uint32_t tex1Stride)
    {
        Rec({40, count, reinterpret_cast<uintptr_t>(position), positionStride, reinterpret_cast<uintptr_t>(normal), normalStride,
             reinterpret_cast<uintptr_t>(color), colorStride, reinterpret_cast<uintptr_t>(tex0), tex0Stride,
             reinterpret_cast<uintptr_t>(tex1), tex1Stride});
    }
    void __cdecl PrimIndexArray(uint32_t count, const uint16_t* indices) { Rec({41, count, reinterpret_cast<uintptr_t>(indices)}); }
    CGxBuf* __fastcall BufStream(void*, void*, EGxPoolTarget target, uint32_t itemSize, uint32_t count)
    {
        auto made = std::make_unique<FakeBlock>();
        made->bytes.assign(size_t{itemSize} * count, 0);
        CGxBuf* buf = &made->buf;
        g_blocks.push_back(std::move(made));
        Rec({42, static_cast<uintptr_t>(target), itemSize, count});
        return buf;
    }
    void __cdecl PrimVertexBuffer(CGxBuf* buf, EGxVertexBufferFormat format)
    {
        Rec({43, BufferSum(buf), buf->m_hasData, static_cast<uintptr_t>(format)});
    }
    void __fastcall PrimIndexBuffer(void*, void*, CGxBuf* buf) { Rec({44, BufferSum(buf), buf->m_hasData}); }
    void __cdecl RenderModeLight() { Rec({45}); }

    /// The first call where two traces part, printed.
    void TellFirstDifference(const std::vector<std::vector<uintptr_t>>& a, const std::vector<std::vector<uintptr_t>>& b)
    {
        for (size_t i = 0; i < a.size() || i < b.size(); ++i)
        {
            const auto& ca = i < a.size() ? a[i] : std::vector<uintptr_t>{};
            const auto& cb = i < b.size() ? b[i] : std::vector<uintptr_t>{};
            if (ca == cb)
                continue;
            std::printf("    call %zu:", i);
            for (uintptr_t v : ca) std::printf(" %zX", v);
            std::printf("  /");
            for (uintptr_t v : cb) std::printf(" %zX", v);
            std::printf("\n");
            return;
        }
    }

    /// An object's bytes.
    template <class T>
    std::vector<uint8_t> BytesOf(const T& object)
    {
        const auto* at = reinterpret_cast<const uint8_t*>(&object);
        return std::vector<uint8_t>(at, at + sizeof object);
    }

    /// One draw by Wow.exe's function and by the same corrected in place, each from the same globals, device, group and
    /// group file after `prepare`: equal traces, render states, globals, device, group and group file bytes.
    template <class Prepare, class Client>
    bool ClassicAgrees(const char* what, CMapObjGroup& group, Bytes& file, int32_t lighting, int32_t shaders, Prepare prepare,
                       Client client)
    {
        const Bytes fileBefore = file;
        const std::vector<uint8_t> deviceBefore = BytesOf(g_device), groupBefore = BytesOf(group);
        ResetState(lighting, shaders);
        prepare();
        client();
        const auto traceA = g_trace;
        const auto stateA = Snapshot();
        const Bytes fileA = file;
        const std::vector<uint8_t> deviceA = BytesOf(g_device), groupA = BytesOf(group);
        file = fileBefore;
        std::memcpy(g_device, deviceBefore.data(), deviceBefore.size());
        std::memcpy(&group, groupBefore.data(), groupBefore.size());
        ResetState(lighting, shaders);
        prepare();
        Corrected(patch::BatchMaterialSites(), client);
        const bool sameState = stateA == Snapshot(), sameFile = fileA == file;
        const bool sameDevice = BytesOf(g_device) == deviceA, sameGroup = BytesOf(group) == groupA;
        const bool same = traceA == g_trace && sameState && sameFile && sameDevice && sameGroup && !traceA.empty();
        static int told = 0;
        if (!same && told++ < 3)
        {
            std::printf("  %s differs (lighting %d, shaders %d): trace %zu / %zu calls, states %d, file %d, device %d, group %d\n", what,
                        lighting, shaders, traceA.size(), g_trace.size(), sameState, sameFile, sameDevice, sameGroup);
            TellFirstDifference(traceA, g_trace);
        }
        return same;
    }

    /// A matrix of a uniform scale and a translation.
    C44Matrix Placed(float scale, float x, float y, float z)
    {
        C44Matrix m{};
        m.a0 = m.b1 = m.c2 = scale;
        m.d0 = x, m.d1 = y, m.d2 = z, m.d3 = 1.0f;
        return m;
    }

    using GroupsColor = void(__cdecl*)(CMapObjGroup**, uint32_t, C44Matrix**, const C44Matrix*, int32_t*);
    using CollidableFaces = void(__stdcall*)(CMapObjGroup*);

    /// A group of wide batch materials drawn by `run` corrected in place, and by Wow.exe's own with each batch's wide id
    /// written in its material byte (the flags alike): equal traces and states. `distinct` is set when the draw also
    /// differs from Wow.exe's own reading the byte (a draw that does not show its material in a mode cannot).
    template <class Run>
    bool WideAgrees(const char* what, const CMapObj& root, CMapObjGroup& group, Bytes& file, int32_t lighting, int32_t shaders,
                    bool& distinct, Run run)
    {
        const Bytes fileBefore = file;
        const std::vector<uint8_t> deviceBefore = BytesOf(g_device), groupBefore = BytesOf(group);
        const std::vector<SMOBatch> batches(group.m_batchList, group.m_batchList + group.m_batchListCount);
        const auto restore = [&] {
            file = fileBefore;
            std::memcpy(g_device, deviceBefore.data(), deviceBefore.size());
            std::memcpy(&group, groupBefore.data(), groupBefore.size());
            std::copy(batches.begin(), batches.end(), group.m_batchList);
        };
        ResetState(lighting, shaders);
        Corrected(patch::BatchMaterialSites(), run);
        const auto traceWide = g_trace;
        const auto stateWide = Snapshot();
        restore();
        ResetState(lighting, shaders);
        run();
        const auto traceByte = g_trace;
        restore();
        for (int32_t i = 0; i < group.m_batchListCount; ++i)
            group.m_batchList[i].m_texture = static_cast<uint8_t>(bind::BatchMaterial(group.m_batchList[i], &root));
        ResetState(lighting, shaders);
        run();
        const bool same = traceWide == g_trace && stateWide == Snapshot() && !traceWide.empty();
        distinct = distinct || traceWide != traceByte;
        static int told = 0;
        if (!same && told++ < 3)
        {
            std::printf("  %s over wide materials differs: trace %zu / %zu calls, the byte's %zu\n", what, traceWide.size(),
                        g_trace.size(), traceByte.size());
            TellFirstDifference(traceWide, g_trace);
        }
        restore();
        return same;
    }

    /// The two debug draws of faces checked here (RenderGroupRenderFaces and RenderGroupCollidableFaces: the face pointer
    /// at +0xC and at +8 in the frame), by Wow.exe's own or corrected in place through their wraps: their calls in order.
    std::vector<std::vector<uintptr_t>> FaceTrace(CMapObj& root, CMapObjGroup& group, bool corrected)
    {
        ResetState(0, 1);
        if (corrected)
            Corrected(patch::FaceStepSites(), [&] {
                native::CMapObj_RenderGroupRenderFaces(&root, nullptr, &group, 0);
                native::CMapObj_RenderGroupCollidableFaces(&group);
            });
        else
        {
            reinterpret_cast<Render>(off::CMapObj::RenderGroupRenderFaces)(&root, nullptr, &group, 0);
            reinterpret_cast<CollidableFaces>(off::CMapObj::RenderGroupCollidableFaces)(&group);
        }
        return g_trace;
    }

    /// An MPY2 group of a newer root (classic path) whose batches keep their materials wide (0 and 2, byte 0): the four
    /// classic draws corrected in place read the wide ids, and the debug draws step its faces by 4.
    void WideDraws()
    {
        bind::SetNameSource(&FakeNames);
        g_files = {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp"};
        static CMapObj root;
        static CMapObjGroup group;
        Bytes rootFile = MakeNewerRoot(1, 0);
        Bytes groupFile = MakeBox(Layout::Wide);
        LoadPair(root, rootFile, group, groupFile, 0);
        bool interior = true, exterior = true, colorTex = true;
        bool interiorDistinct = false, exteriorDistinct = false, colorTexDistinct = false, groupsColorDistinct = false;
        for (const int32_t lighting : {0, 2})
            for (const int32_t shaders : {0, 1})
            {
                interior = interior && WideAgrees("InteriorRender", root, group, groupFile, lighting, shaders, interiorDistinct,
                    [&] { reinterpret_cast<Render>(off::CMapObj::InteriorRender)(&root, nullptr, &group, 0); });
                exterior = exterior && WideAgrees("ExteriorRender", root, group, groupFile, lighting, shaders, exteriorDistinct,
                    [&] { reinterpret_cast<Render>(off::CMapObj::ExteriorRender)(&root, nullptr, &group, 0); });
            }
        colorTex = WideAgrees("RenderGroupColorTex", root, group, groupFile, 0, 1, colorTexDistinct,
            [&] { reinterpret_cast<Render>(off::CMapObj::RenderGroupColorTex)(&root, nullptr, &group, 0); });
        const uint32_t loaded = group.m_unkLoadedFlag;
        group.m_unkLoadedFlag = loaded & ~0x4u;
        C44Matrix placed = Placed(1.0f, 10.0f, -4.0f, 2.5f);
        const C44Matrix world = Placed(0.5f, 1.0f, 2.0f, 3.0f);
        CMapObjGroup* groups[1] = {&group};
        C44Matrix* matrices[1] = {&placed};
        int32_t color = static_cast<int32_t>(0x80402010u);
        const bool groupsColor = WideAgrees("RenderMapObjGroupsColor", root, group, groupFile, 0, 1, groupsColorDistinct,
            [&] { reinterpret_cast<GroupsColor>(off::CMapObj::RenderMapObjGroupsColor)(groups, 1, matrices, &world, &color); });
        group.m_unkLoadedFlag = loaded;
        // ExteriorRender reads the wide id too (its trace equals Wow.exe's own over that id), but the fixture's materials 0
        // and 2 draw alike in it: only the other three can show the byte's material apart.
        static_cast<void>(exteriorDistinct);
        Check(interior && exterior && colorTex && groupsColor && interiorDistinct && colorTexDistinct && groupsColorDistinct,
              "the classic draws corrected in place (InteriorRender, ExteriorRender, RenderGroupColorTex, RenderMapObjGroupsColor "
              "by batch) draw an MPY2 group's batches with their wide materials, as Wow.exe's own with those ids in the byte");

        // The faces' flags laid out as MOPY records: what Wow.exe's own draws over them (nothing else of a face is read).
        const auto* wide = reinterpret_cast<const uint8_t*>(group.m_polyList);
        std::vector<uint8_t> narrow(2 * static_cast<size_t>(group.m_polyListSize), 0);
        for (size_t i = 0; i < narrow.size() / 2; ++i)
            narrow[2 * i] = wide[4 * i];
        SMOPoly* const faces = group.m_polyList;
        group.m_polyList = reinterpret_cast<SMOPoly*>(narrow.data());
        const auto reference = FaceTrace(root, group, false);
        group.m_polyList = faces;
        const auto corrected = FaceTrace(root, group, true);
        const auto byTwo = FaceTrace(root, group, false);
        Check(!reference.empty() && corrected == reference && corrected != byTwo,
              "the debug draws of faces corrected in place step an MPY2 group's faces by 4 (RenderGroupRenderFaces and "
              "RenderGroupCollidableFaces: Wow.exe's own draws over the same flags as MOPY records)");
        bind::ReleaseRoot(&root);
        bind::SetNameSource(nullptr);
    }

    void ClassicDraws()
    {
        // Wow.exe's own draws; the primitive calls they make recorded.
        stock::Unstub(off::CMapObj::ExteriorRender);
        stock::Unstub(off::CMapObj::RenderGroupColorTex);
        stock::Unstub(off::CMapObj::RenderMapObjGroupsColor);
        stock::Unstub(off::CMapObj::RenderGroupRenderFaces);
        stock::Unstub(off::CMapObj::RenderGroupCollidableFaces);
        const std::pair<uintptr_t, const void*> recorded[] = {
            {off::GxPrimVertexPtr_682400, reinterpret_cast<const void*>(&PrimVertexArrays)},
            {off::GxPrimIndexPtr, reinterpret_cast<const void*>(&PrimIndexArray)},
            {off::CGxDevice::BufStream, reinterpret_cast<const void*>(&BufStream)},
            {off::GxPrimVertexPtr, reinterpret_cast<const void*>(&PrimVertexBuffer)},
            {off::CGxDevice::PrimIndexPtr, reinterpret_cast<const void*>(&PrimIndexBuffer)},
            {off::CMapObj::SetRenderModeLight, reinterpret_cast<const void*>(&RenderModeLight)},
        };
        for (const auto& [at, to] : recorded)
            stock::Stub(at, to);
        auto* device = reinterpret_cast<CGxDevice*>(g_device);
        static CMapObj root;
        static CMapObjGroup group;
        bool exterior = true, colorTex = true, groupsColor = true, faces = true;
        for (const bool unified : {false, true})
            for (const uint32_t extra : {0u, 0x8u, 0x40u})
            {
                Bytes rootFile = MakeRoot(true, false, false, 1);
                if (unified)
                    rootFile[20 + 0x3C] |= 0x2;
                Bytes groupFile = MakeBox(Layout::Client, extra);
                LoadPair(root, rootFile, group, groupFile, 0);
                const auto facesTrace = FaceTrace(root, group, false);
                faces = faces && !facesTrace.empty() && FaceTrace(root, group, true) == facesTrace;
                for (const uint32_t index : {0u, 1u})
                    for (const int32_t lighting : {0, 2})
                        for (const int32_t shaders : {0, 1})
                            for (const int32_t streaming : {0, 1})
                                exterior = exterior && ClassicAgrees("ExteriorRender", group, groupFile, lighting, shaders,
                                    [&] { Global<int32_t>(off::CMap::s_isStreamingMode) = streaming; },
                                    [&] { reinterpret_cast<Render>(off::CMapObj::ExteriorRender)(&root, nullptr, &group, index); });
                if (unified)
                    continue;
                for (const uint32_t index : {0u, 1u})
                    colorTex = colorTex && ClassicAgrees("RenderGroupColorTex", group, groupFile, 0, 1, [] {},
                        [&] { reinterpret_cast<Render>(off::CMapObj::RenderGroupColorTex)(&root, nullptr, &group, index); });
                C44Matrix first = Placed(1.0f, 10.0f, -4.0f, 2.5f), second = Placed(2.0f, -7.0f, 3.0f, 0.0f);
                const C44Matrix world = Placed(0.5f, 1.0f, 2.0f, 3.0f);
                CMapObjGroup* groups[2] = {&group, &group};
                C44Matrix* matrices[2] = {&first, &second};
                const uint32_t loaded = group.m_unkLoadedFlag;
                for (const EGxColorFormat format : {GxCF_argb, GxCF_rgba})
                    for (const uint32_t whole : {0u, 0x4u})
                        for (const uint32_t count : {1u, 2u})
                        {
                            device->m_caps.m_colorFormat = format;
                            group.m_unkLoadedFlag = (loaded & ~0x4u) | whole;
                            int32_t color = static_cast<int32_t>(0x80402010u);
                            groupsColor = groupsColor && ClassicAgrees("RenderMapObjGroupsColor", group, groupFile, 0, 1, [] {},
                                [&] { reinterpret_cast<GroupsColor>(off::CMapObj::RenderMapObjGroupsColor)(groups, count, matrices, &world, &color); });
                        }
                group.m_unkLoadedFlag = loaded;
                device->m_caps.m_colorFormat = GxCF_argb;
            }
        Global<int32_t>(off::CMap::s_isStreamingMode) = 0;
        WideDraws();
        for (const auto& [at, to] : recorded)
            stock::Unstub(at);
        Check(exterior, "CMapObj::ExteriorRender corrected in place: Wow.exe's draw calls, render states, globals and group bytes on a MOPY group "
                        "(flags 0x8 and 0x40 off and on; lighting, shaders and streaming on and off; both passes; a unified "
                        "root passed to UnifiedRender)");
        Check(colorTex, "CMapObj::RenderGroupColorTex corrected in place: Wow.exe's draw calls, render states and group bytes on a MOPY group (both passes)");
        Check(groupsColor, "CMapObj::RenderMapObjGroupsColor corrected in place: Wow.exe's draw calls, streamed bytes, render states and world matrix on a "
                           "MOPY group (both colour formats, by batch and whole, one and two placements)");
        Check(faces, "CMapObj::RenderGroupRenderFaces and RenderGroupCollidableFaces corrected in place: Wow.exe's draw calls and "
                     "streamed bytes on a MOPY group");
    }
