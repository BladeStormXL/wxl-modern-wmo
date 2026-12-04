// SPDX-License-Identifier: GPL-3.0-or-later
// The draw test's newer root drawn by our programs, compiled here (skipped without the shader compiler).
// Part of DrawTest.cpp: inside its anonymous namespace, after its helpers.

    /// Our programs compiled, their cache in the system's temporary folder so that later runs read them back.
    bool MakePrograms(draw::programs::Library& library)
    {
        draw::programs::Options options;
        options.folder = std::filesystem::temp_directory_path() / "wxl-modern-wmo-draw-test";
        options.progress = false;
        draw::programs::BuildStats stats;
        library = draw::programs::Build(options, &stats);
        return stats.failed == 0 && stats.familiesReady == stats.families;
    }

    /// A newer root's group with a four-layer batch (shader 23) and a two-layer environment batch (shader 7): drawn by
    /// our programs at the client's permutation, their textures and our stream bound, the client's state back.
    void RetailPrograms()
    {
        if (!wxl::d3d9::CompilerAvailable())
        {
            std::printf("no shader compiler (d3dcompiler_47.dll): the draw by our programs is skipped\n");
            return;
        }
        draw::programs::Library library;
        const bool made = MakePrograms(library);
        Check(made, "every program of ours compiles (or reads back from the cache)");
        if (!made)
            return;
        draw::programs::Adopt(draw::programs::Library(library));
        lod::fade::SetPrograms(draw::programs::FadeReady());
        Check(draw::programs::Active() && draw::programs::FadeReady() && draw::programs::Usable(23) && draw::programs::Usable(7) &&
                  !draw::programs::Usable(22) && !draw::programs::Usable(10),
              "programs ready for the shader ids they cover (7 to 9, 11 to 13, 15, 17 to 21, 23), none for 10, 14, 16 and 22");

        bind::SetNameSource(&FakeNames);
        g_files = {"world\\a.blp", "world\\b.blp", "world\\c.blp", "world\\d.blp", "world\\e.blp"};
        Bytes rootFile = MakeNewerRoot(1);
        // Shader 23's fourth texture (color_2, its slot 3) names a FileDataID nothing holds: a named layer that cannot be
        // loaded; its slots 4 and 5 stay at 0, layers the material does not use.
        for (size_t at = 0; at + 8 <= rootFile.size();)
        {
            uint32_t tag, size;
            std::memcpy(&tag, &rootFile[at], 4), std::memcpy(&size, &rootFile[at + 4], 4);
            if (tag == Tag("MOMT"))
            {
                const uint32_t unloadable = 7777;
                std::memcpy(&rootFile[at + 8 + 64 + 0x28], &unloadable, 4);
                break;
            }
            at += 8 + size;
        }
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
        LoadPair(root, rootFile, group, groupFile, 0);
        const bind::RootSide* side = bind::SideOf(&root);
        Check(side && side->savedMaterials && side->materialCount == 3 && side->materials[1].shader == 23 &&
                  side->materials[2].shader == 7,
              "the newer root keeps its materials' shaders 23 and 7 beside the client's");
        Check(group.m_unkLoadedFlag & 0x8, "a group our two-layer programs draw carries the client's two-layer vertices");
        // Shader 23's textures past the client's: texture_2, texture_3 and its runtime words' ids loaded, the rest absent.
        const bind::MaterialSide& four = side->materials[1];
        Check(four.textures[1] && four.textures[2] && four.textures[7] && !four.textures[3] && !four.textures[8],
              "shader 23: texture_2, texture_3 and the named extras loaded beside the client's first, absent ones left empty");

        const uint32_t vp = 1 + 2 * (2 + 15 * 1);
        const bind::Counts before = bind::GetCounts();
        draw::programs::Forget();
        g_families.clear();
        g_shaders.clear();
        g_blocks.clear();
        ResetState(1, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        auto rs = Calls(6);
        auto bound = [&](uint32_t state) {
            std::vector<uintptr_t> values;
            for (const auto& c : rs)
                if (c[1] == state)
                    values.push_back(c[2]);
            return values;
        };
        const auto vs = bound(GxRs_VertexShader), ps = bound(GxRs_PixelShader);
        // The transparent batch's first draw is made with the client's shadow value from GetShadowValue (3, two at most
        // for the vertex programs), its second with 1.
        const uint32_t vpShadow2 = 1 + 2 * (2 + 15 * 2);
        const uintptr_t four_vs = Program("WxlMapObjVertex_FOUR", vp), four_ps = Program("WxlMapObj_23", g_pixelPermutation);
        const uintptr_t four_vs2 = Program("WxlMapObjVertex_FOUR", vpShadow2);
        const uintptr_t env_vs = Program("WxlMapObjVertex_COMP_REFL", vp), env_ps = Program("WxlMapObj_7", g_pixelPermutation);
        // The transparent batch (23) twice, the other (7) once.
        Check(vs.size() == 3 && ps.size() == 3 && vs[0] == four_vs2 && vs[1] == four_vs && vs[2] == env_vs && ps[0] == four_ps &&
                  ps[1] == four_ps && ps[2] == env_ps && four_vs && env_ps,
              "each batch of a newer shader draws by our programs at the client's vertex and pixel permutations");
        // Our families are made from no file: the folder names nothing, and every program holds the compiled code (a version
        // token vs_3_0 / ps_3_0, then its length).
        bool embeddedCode = !g_families.empty();
        namespace fields = off::CGxShader::fields;
        for (size_t k = 0; k < g_families.size(); ++k)
        {
            const std::string& f = g_families[k];
            const bool vertex = f.find("|WxlMapObjVertex_") != std::string::npos;
            embeddedCode = embeddedCode && f.compare(0, 2, "\\\\") == 0 && f.find("wxl-modern-wmo-embedded|") != std::string::npos;
            for (uint32_t i = 0; i < 2; ++i)
            {
                const uint8_t* bytes = FakeShader(k, i);
                uint32_t size, data;
                std::memcpy(&size, bytes + fields::m_code_m_count, 4);
                std::memcpy(&data, bytes + fields::m_code_m_data, 4);
                uint32_t version = 0;
                if (size >= 4 && data)
                    std::memcpy(&version, reinterpret_cast<const void*>(static_cast<uintptr_t>(data)), 4);
                if (!(size >= 8 && version == (vertex ? 0xFFFE0300u : 0xFFFF0300u)))
                    std::printf("  %s [%u]: size %u data %08X version %08X\n", f.c_str(), i, size, data, version);
                embeddedCode = embeddedCode && size >= 8 && version == (vertex ? 0xFFFE0300u : 0xFFFF0300u);
            }
        }
        Check(embeddedCode, "our families are made from no file, and each program holds its compiled vs_3_0 / ps_3_0 code");
        // Shader 23's slots: s1-s3 and s8-s12 bound (s4-s7 left to the shadow maps), cleared after each draw.
        const auto t1 = bound(GxRs_Texture1), t3 = bound(GxRs_Texture3), t8 = bound(GxRs_Texture8), t12 = bound(GxRs_Texture12),
                   t4 = bound(GxRs_Texture4);
        Check(t3.size() == 4 && t8.size() == 4 && t12.size() == 4 && t4.empty() && t8[1] == 0 && t1.size() > 1 && t8[0] == t1[1] && t8[0] != 0 && t12[0] == 0,
              "shader 23: its slots past the first bound on s1-s3 and s8-s12 (an absent colour layer drawn with the first layer, an absent height map empty), never s4-s7, emptied after the draw");
        Check(!t1.empty() && t1[1] == reinterpret_cast<uintptr_t>(four.textures[1]) + 0x1000,
              "the second slot reads the texture_2 we loaded where the client left it out");
        // Our stream: its block allocated once, filled with the third and fourth coordinates and MOC2, bound by the
        // client's vertex format calls once for the group's batches that read it, and the client's own format back before
        // the batch that does not.
        const auto blocks = Calls(33), formats = Calls(31), masks = Calls(32);
        bool bytes = g_blocks.size() == 1 && g_blocks[0]->bytes.size() == 20 * 8;
        for (uint32_t v = 0; bytes && v < 8; ++v)
            bytes = std::memcmp(&g_blocks[0]->bytes[20 * v], &uv2[8 * v], 8) == 0 && std::memcmp(&g_blocks[0]->bytes[20 * v + 8], &uv3[8 * v], 8) == 0 &&
                    std::memcmp(&g_blocks[0]->bytes[20 * v + 16], &layers[4 * v], 4) == 0;
        Check(blocks.size() == 1 && blocks[0][1] == 20 && blocks[0][2] == 8 && bytes,
              "our stream: one block of the client's vertex list, 20 bytes a vertex, MOTV 3, MOTV 4 and MOC2 in place");
        Check(formats.size() == 1 && formats[0].size() == 3 + 12 && formats[0][3] == GxVA_TexCoord2 && formats[0][7] == GxVA_TexCoord3 &&
                  formats[0][11] == GxVA_TexCoord4 && formats[0][12] == 0 && masks.size() == 1 && masks[0][1] == 0x7F9,
              "our stream bound beside the client's two-layer buffer, once for the batch's two draws: the third and fourth coordinates and the layer weights");
        std::vector<size_t> draws;
        size_t formatBack = 0;
        for (size_t k = 0; k < g_trace.size(); ++k)
        {
            if (g_trace[k][0] == 1)
                draws.push_back(k);
            if (g_trace[k][0] == 10 && draws.size() == 2 && !formatBack)
                formatBack = k;
        }
        Check(draws.size() == 3 && formatBack > draws[1] && formatBack < draws[2],
              "the client's vertex format set again after the draws with our stream, before the draw of the batch that does not read it");
        // The colour slots drawn with the first colour texture: a named FileDataID that cannot be loaded (slot 3, 7777) is
        // counted as such; the unused layers (FileDataID 0: slots 4 of shader 23, and what shader 7's material leaves)
        // apart.
        const bind::Counts after = bind::GetCounts();
        Check(after.programSlotsStoodIn - before.programSlotsStoodIn == 2 && after.programSlotsUnused > before.programSlotsUnused,
              "a named layer that cannot be loaded is counted apart from the layers a material does not use (FileDataID 0)");
        Check(after.programBatches - before.programBatches == 3, "our draws counted");

        // The constants of ours: the map lights' count zero, the four layers' tint, each once for the group.
        const auto constants = Calls(2);
        size_t lights = 0, tints = 0;
        for (const auto& c : constants)
        {
            lights += c[1] == GxSh_Vertex && c[2] == draw::kMapLightRegister;
            tints += c[1] == GxSh_Pixel && c[2] == draw::kLayerTintRegister;
        }
        Check(lights == 1 && tints == 1, "the map lights' row and the four layers' tint are set once for the group");

        // A level cross-fade drawn by two levels: the fade variants of our programs, and the fade row set once for the draw.
        {
            const lod::fade::Scope scope(lod::fade::Role::kEnter, 0.25f, false, true);
            ResetState(1, 1);
            const bind::Counts fadeBefore = bind::GetCounts();
            native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
            rs = Calls(6);
            const auto fadePs = bound(GxRs_PixelShader);
            const lod::fade::Row row = lod::fade::RowOf(lod::fade::Role::kEnter, 0.25f, false);
            uint32_t bits[4];
            std::memcpy(bits, &row, sizeof bits);
            size_t rows = 0;
            for (const auto& c : Calls(2))
                rows += c[1] == GxSh_Pixel && c[2] == draw::kFadeRegister && c[3] == bits[0] && c[4] == bits[1] && c[5] == bits[2] && c[6] == bits[3];
            Check(fadePs.size() == 3 && fadePs[0] == Program("WxlMapObjFade_23", g_pixelPermutation) &&
                      fadePs[2] == Program("WxlMapObjFade_7", g_pixelPermutation) && rows == 1,
                  "in a dithered cross-fade the batches draw by the fade variants of our programs, the fade row set once");
            Check(bind::GetCounts().fadeDithered[23] - fadeBefore.fadeDithered[23] == 2 && bind::GetCounts().fadeSkipped == fadeBefore.fadeSkipped,
                  "the dithered draws are counted by shader id, none left to the other level");
        }
        {
            // A cross-fade whose level is drawn whole (no dither): the plain programs, no row.
            const lod::fade::Scope scope(lod::fade::Role::kEnter, 0.75f, false, false);
            ResetState(1, 1);
            native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
            rs = Calls(6);
            const auto plainPs = bound(GxRs_PixelShader);
            size_t rows = 0;
            for (const auto& c : Calls(2))
                rows += c[1] == GxSh_Pixel && c[2] == draw::kFadeRegister;
            Check(plainPs.size() == 3 && plainPs[0] == Program("WxlMapObj_23", g_pixelPermutation) && rows == 0,
                  "a level drawn whole in a cross-fade's role draws by the plain programs, with no fade row");
        }

        // Without programs: the client's choice for every batch, no family made.
        draw::programs::Adopt({});
        g_families.clear();
        g_shaders.clear();
        ResetState(1, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        rs = Calls(6);
        Check(bound(GxRs_VertexShader).empty() && bound(GxRs_PixelShader).empty() && g_families.empty() && Calls(31).empty(),
              "no programs ready: no program, texture or stream of ours");
        draw::programs::Adopt(draw::programs::Library(library));

        // Refused by the device: the client's choice, the family logged once.
        g_refusePrograms = true;
        draw::programs::Forget();
        ResetState(1, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        rs = Calls(6);
        Check(bound(GxRs_VertexShader).empty() && bound(GxRs_PixelShader).empty() && draw::programs::Now().refused >= 1,
              "programs the device refuses: the client's own draw them, the refusal counted");
        g_refusePrograms = false;
        draw::programs::Forget();

        // A shader with no program of ours (parallax): the client's choice.
        bind::RootSide* sideW = bind::SideOf(&root);
        sideW->materials[1].shader = 22, sideW->materials[2].shader = 22;
        ResetState(1, 1);
        native::CMapObj_UnifiedRender(&root, nullptr, &group, 0);
        rs = Calls(6);
        Check(bound(GxRs_VertexShader).empty() && bound(GxRs_PixelShader).empty(), "a shader id with no program of ours keeps the client's choice");

        // The client freeing the group's buffers frees our block with them.
        draw::streams::FreeBlock(&group);
        Check(!Calls(34).empty(), "our stream's block goes back to the client's list with the group's buffers");

        draw::programs::Adopt({});
        lod::fade::SetPrograms(false);
        bind::SetNameSource(nullptr);
    }
