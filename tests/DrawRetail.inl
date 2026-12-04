// The draw test's newer root: its batches of newer shaders drawn through the client's stock families (our programs not
// made) and by our programs (compiled here).
// Part of DrawTest.cpp: inside its anonymous namespace, after its helpers.

    /// A newer root's group with a four-layer batch (shader 23) and a two-layer environment batch (shader 7): each
    /// material takes the client's stock family of its form, and the batches are drawn with no program, vertex format
    /// or constant of ours, whatever extra coordinate sets and MOC2 the group file carries.
    void RetailStock()
    {
        bind::SetNameSource(&FakeNames);
        g_files = {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp"};
        Bytes rootFile = MakeNewerRoot(1);
        Bytes groupFile = MakeBox(Layout::Newer);
        // Batch 0 on material 1 (shader 23), batch 1 on material 2 (shader 7); four coordinate sets and MOC2.
        for (size_t at = 20 + 0x44; at + 8 <= groupFile.size();)
        {
            uint32_t tag, size;
            std::memcpy(&tag, &groupFile[at], 4), std::memcpy(&size, &groupFile[at + 4], 4);
            if (tag == Tag("MOBA"))
            {
                const uint16_t one = 1;
                std::memcpy(&groupFile[at + 8 + 0x0A], &one, 2);
            }
            at += 8 + size;
        }
        Bytes uv2(8 * 8), uv3(8 * 8), layers(8 * 4);
        for (size_t k = 0; k < uv2.size(); ++k)
            uv2[k] = static_cast<uint8_t>(k * 7 + 1), uv3[k] = static_cast<uint8_t>(k * 11 + 3);
        for (size_t k = 0; k < layers.size(); ++k)
            layers[k] = static_cast<uint8_t>(k * 13 + 5);
        AppendToMogp(groupFile, "MOTV", Bytes(8 * 8, 0x11));
        AppendToMogp(groupFile, "MOTV", uv2);
        AppendToMogp(groupFile, "MOTV", uv3);
        AppendToMogp(groupFile, "MOC2", layers);
        static CMapObj root;
        static CMapObjGroup group;
        Global<int32_t>(off::CShaderEffect::s_enableShaders) = 1;
        const bind::Counts before = bind::GetCounts();
        LoadPair(root, rootFile, group, groupFile, 0);
        const bind::RootSide* side = bind::SideOf(&root);
        Check(side && side->savedMaterials && side->materialCount == 3 && side->materials[1].shader == 23 &&
                  side->materials[2].shader == 7,
              "the newer root keeps its materials' shaders 23 and 7 beside the client's");
        Check(root.m_materialList[1].m_shader < limits::kStockShaders && root.m_materialList[2].m_shader < limits::kStockShaders,
              "the client's materials of shaders 23 and 7 take one of the client's own shader ids");
        Check(!(group.m_unkLoadedFlag & 0x8), "a group whose materials take no composite family carries no two-layer vertices");
        Check(bind::GetCounts().shadersMapped - before.shadersMapped == 2, "the two newer materials are counted as given their stock family");

        ResetState(1, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        const auto rs = Calls(6);
        auto bound = [&](uint32_t state) {
            std::vector<uintptr_t> values;
            for (const auto& c : rs)
                if (c[1] == state)
                    values.push_back(c[2]);
            return values;
        };
        // The transparent batch is drawn twice (the client's two passes), the other once.
        Check(Calls(1).size() == 3, "each batch of a newer shader is drawn as the client draws it: two passes of a transition batch, one of another");
        // The client's own fog setup still sets its constants (SetShaderFogFromDayNight): only programs are checked.
        Check(bound(GxRs_VertexShader).empty() && bound(GxRs_PixelShader).empty(),
              "no vertex or pixel program of ours is set for a newer shader");
        Check(Calls(31).empty() && Calls(32).empty(), "no vertex stream or format of ours is set, with MOTV 3, MOTV 4 and MOC2 in the group file");

        // A scaled placement drawn through the client's programs renormalises its normals; an unscaled one is left alone.
        C44Matrix m{};
        m.a0 = m.b1 = m.c2 = m.d3 = 1.0f;
        const bool plain = bind::NeedsNormalize(m);
        m.a0 = m.b1 = m.c2 = 1.5f;
        Check(!plain && bind::NeedsNormalize(m), "a scaled placement's normals renormalised where the client draws through its own programs");
        bind::SetNameSource(nullptr);
    }
