// SPDX-License-Identifier: GPL-3.0-or-later
// The retail corpus test's tallies: newer shader ids, LOD levels and their level groups.
// Part of RetailCorpus.cpp: inside its anonymous namespace, after its helpers.

    CMapObjGroup g_groups[512];

    /// Each newer shader id: its materials, and its batches (in groups made).
    struct ShaderTally
    {
        uint64_t materials = 0, batches = 0, groups = 0;
    };
    ShaderTally g_shaders[limits::kShaderIds];

    /// Every newer root's LOD levels: each group's file at each level by its state, by the base group's kind.
    struct LodTally
    {
        uint64_t flagged = 0, withLevels = 0, flaggedSingle = 0, noLevels = 0, shortGfid = 0, groups = 0;
        uint64_t byLevel[lod::kMaxLevels][4] = {};   ///< [level][FileState]
        uint64_t interiorNone = 0, exteriorNone = 0;
        std::vector<std::string> reasons;
    };
    LodTally g_lod;

    /// One tally's lines: its roots, each level's files by state, the zero entries by kind, the first reasons.
    uint64_t PrintLevels(const char* what, const LodTally& l, uint32_t groupInfo2)
    {
        std::printf("LOD %s: %llu roots with MOHD 0x10 (%llu with numLod 1 or less, %llu whose GFID holds fewer levels than numLod), "
                    "%llu with levels, %llu groups; MGI2 in %u roots (not applied)\n",
                    what, static_cast<unsigned long long>(l.flagged), static_cast<unsigned long long>(l.flaggedSingle),
                    static_cast<unsigned long long>(l.shortGfid), static_cast<unsigned long long>(l.withLevels),
                    static_cast<unsigned long long>(l.groups), groupInfo2);
        uint64_t present = 0;
        for (uint32_t level = 1; level < lod::kMaxLevels; ++level)
        {
            const uint64_t* b = l.byLevel[level];
            if (!(b[0] | b[1] | b[2] | b[3]))
                continue;
            std::printf("  level %u: %llu present, %llu without a file (zero id), %llu unnamed, %llu not in the archives\n", level,
                        static_cast<unsigned long long>(b[1]), static_cast<unsigned long long>(b[0]),
                        static_cast<unsigned long long>(b[2]), static_cast<unsigned long long>(b[3]));
            present += b[1];
        }
        std::printf("  zero entries: %llu of interior groups (not drawn at that level), %llu of exterior ones (their lower level)\n",
                    static_cast<unsigned long long>(l.interiorNone), static_cast<unsigned long long>(l.exteriorNone));
        for (const std::string& r : l.reasons)
            std::printf("  %s\n", r.c_str());
        return present;
    }

    /// The tally of one corpus folder: g_lod less what the folders before it added.
    LodTally Since(const LodTally& now, const LodTally& before)
    {
        LodTally d;
        d.flagged = now.flagged - before.flagged, d.withLevels = now.withLevels - before.withLevels;
        d.flaggedSingle = now.flaggedSingle - before.flaggedSingle, d.noLevels = now.noLevels - before.noLevels;
        d.shortGfid = now.shortGfid - before.shortGfid, d.groups = now.groups - before.groups;
        for (uint32_t level = 0; level < lod::kMaxLevels; ++level)
            for (uint32_t k = 0; k < 4; ++k)
                d.byLevel[level][k] = now.byLevel[level][k] - before.byLevel[level][k];
        d.interiorNone = now.interiorNone - before.interiorNone, d.exteriorNone = now.exteriorNone - before.exteriorNone;
        d.reasons.assign(now.reasons.begin() + static_cast<ptrdiff_t>(before.reasons.size()), now.reasons.end());
        return d;
    }

    /// Every level file of a root made into its level group (read at once), then freed with the root.
    void BuildLevels(CMapObj& root, const bind::RootSide* side)
    {
        if (!side || side->levels <= 1)
            return;
        for (uint32_t g = 0; g < side->groups; ++g)
            for (uint32_t level = 1; level < side->levels; ++level)
                if (lod::FileId(*side, g, level))
                    lod::Acquire(&root, g, level, true);
        lod::ReleaseRoot(&root);
    }

    void TallyLevels(const CMapObj& root, const bind::RootSide* side)
    {
        if (!side || !side->lodFlag)
            return;
        ++g_lod.flagged;
        if (root.m_header->m_numLod <= 1)
            ++g_lod.flaggedSingle;
        if (root.m_header->m_numLod > 1 && root.m_header->m_numLod > side->levels)
        {
            ++g_lod.shortGfid;
            if (g_lod.reasons.size() < 8)
                g_lod.reasons.push_back(std::string(root.m_wmoName) + ": numLod " + std::to_string(root.m_header->m_numLod) +
                                        ", GFID holds " + std::to_string(side->levels) + " levels");
        }
        if (side->levels <= 1)
        {
            g_lod.noLevels += root.m_header->m_numLod > 1;
            return;
        }
        ++g_lod.withLevels;
        char name[bind::kNameSize];
        for (uint32_t g = 0; g < side->groups; ++g)
        {
            ++g_lod.groups;
            const bool interior = g < static_cast<uint32_t>(root.m_groupInfoCount) && (root.m_groupInfo[g].m_flags & 0x2000);
            for (uint32_t level = 1; level < side->levels && level < lod::kMaxLevels; ++level)
            {
                const lod::FileState state = lod::Resolve(*side, g, level, name);
                ++g_lod.byLevel[level][static_cast<uint32_t>(state)];
                if (state == lod::FileState::kNone)
                    ++(interior ? g_lod.interiorNone : g_lod.exteriorNone);
                if ((state == lod::FileState::kUnnamed || state == lod::FileState::kAbsent) && g_lod.reasons.size() < 8)
                    g_lod.reasons.push_back(std::string(root.m_wmoName) + " group " + std::to_string(g) + " level " +
                                            std::to_string(level) + " (" + name + "): " + lod::StateName(state));
            }
        }
    }

    void TallyShaders(const CMapObj& root, const CMapObjGroup& g, const bind::RootSide* side)
    {
        if (!side || !side->savedMaterials)
            return;
        bool seen[limits::kShaderIds] = {};
        for (uint32_t b = 0; b < static_cast<uint32_t>(g.m_batchListCount); ++b)
        {
            const uint32_t m = native::BatchMaterial(g.m_batchList[b], &root);
            if (m >= side->materialCount)
                continue;
            const uint32_t shader = side->materials[m].shader;
            if (shader < limits::kStockShaders || shader >= limits::kShaderIds)
                continue;
            ShaderTally& t = g_shaders[shader];
            ++t.batches;
            if (seen[shader])
                continue;
            seen[shader] = true;
            ++t.groups;
        }
    }
