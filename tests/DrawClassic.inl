// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's classic draws beside Wow.exe's on a made-up MOPY group: CMapObj::ExteriorRender,
// CMapObj::RenderGroupColorTex and CMapObj::RenderMapObjGroupsColor, the same draw calls in the same order, the same
// render states, globals, device and group bytes.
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

    /// One draw by Wow.exe's function and by the native one, each from the same globals, device, group and group file
    /// after `prepare`: equal traces, render states, globals, device, group and group file bytes.
    template <class Prepare, class Client, class Ours>
    bool ClassicAgrees(const char* what, CMapObjGroup& group, Bytes& file, int32_t lighting, int32_t shaders, Prepare prepare,
                       Client client, Ours ours)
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
        ours();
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

    void ClassicDraws()
    {
        // Wow.exe's own three draws; the primitive calls they make recorded.
        stock::Unstub(off::CMapObj::ExteriorRender);
        stock::Unstub(off::CMapObj::RenderGroupColorTex);
        stock::Unstub(off::CMapObj::RenderMapObjGroupsColor);
        const std::pair<uintptr_t, const void*> recorded[] = {
            {off::GxPrimVertexPtr_682400, reinterpret_cast<const void*>(&PrimVertexArrays)},
            {off::GxPrimIndexPtr, reinterpret_cast<const void*>(&PrimIndexArray)},
            {off::CGxDevice::BufStream, reinterpret_cast<const void*>(&BufStream)},
            {off::GxPrimVertexPtr, reinterpret_cast<const void*>(&PrimVertexBuffer)},
            {off::CGxDevice::PrimIndexPtr, reinterpret_cast<const void*>(&PrimIndexBuffer)},
        };
        for (const auto& [at, to] : recorded)
            stock::Stub(at, to);
        auto* device = reinterpret_cast<CGxDevice*>(g_device);
        static CMapObj root;
        static CMapObjGroup group;
        bool exterior = true, colorTex = true, groupsColor = true;
        for (const bool unified : {false, true})
            for (const uint32_t extra : {0u, 0x8u, 0x40u})
            {
                Bytes rootFile = MakeRoot(true, false, false, 1);
                if (unified)
                    rootFile[20 + 0x3C] |= 0x2;
                Bytes groupFile = MakeBox(Layout::Client, extra);
                LoadPair(root, rootFile, group, groupFile, 0);
                for (const uint32_t index : {0u, 1u})
                    for (const int32_t lighting : {0, 2})
                        for (const int32_t shaders : {0, 1})
                            for (const int32_t streaming : {0, 1})
                                exterior = exterior && ClassicAgrees("ExteriorRender", group, groupFile, lighting, shaders,
                                    [&] { Global<int32_t>(off::CMap::s_isStreamingMode) = streaming; },
                                    [&] { reinterpret_cast<Render>(off::CMapObj::ExteriorRender)(&root, nullptr, &group, index); },
                                    [&] { native::CMapObj_ExteriorRender(&root, nullptr, &group, index); });
                if (unified)
                    continue;
                for (const uint32_t index : {0u, 1u})
                    colorTex = colorTex && ClassicAgrees("RenderGroupColorTex", group, groupFile, 0, 1, [] {},
                        [&] { reinterpret_cast<Render>(off::CMapObj::RenderGroupColorTex)(&root, nullptr, &group, index); },
                        [&] { native::CMapObj_RenderGroupColorTex(&root, nullptr, &group, index); });
                using GroupsColor = void(__cdecl*)(CMapObjGroup**, uint32_t, C44Matrix**, const C44Matrix*, int32_t*);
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
                                [&] { reinterpret_cast<GroupsColor>(off::CMapObj::RenderMapObjGroupsColor)(groups, count, matrices, &world, &color); },
                                [&] { native::CMapObj_RenderMapObjGroupsColor(groups, count, matrices, &world, &color); });
                        }
                group.m_unkLoadedFlag = loaded;
                device->m_caps.m_colorFormat = GxCF_argb;
            }
        Global<int32_t>(off::CMap::s_isStreamingMode) = 0;
        for (const auto& [at, to] : recorded)
            stock::Unstub(at);
        Check(exterior, "CMapObj::ExteriorRender: Wow.exe's draw calls, render states, globals and group bytes on a MOPY group "
                        "(flags 0x8 and 0x40 off and on; lighting, shaders and streaming on and off; both passes; a unified "
                        "root passed to UnifiedRender)");
        Check(colorTex, "CMapObj::RenderGroupColorTex: Wow.exe's draw calls, render states and group bytes on a MOPY group (both passes)");
        Check(groupsColor, "CMapObj::RenderMapObjGroupsColor: Wow.exe's draw calls, streamed bytes, render states and world matrix on a "
                           "MOPY group (both colour formats, by batch and whole, one and two placements)");
    }
