// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::Load by tag: every chunk wherever the file keeps it, the ones a newer file lacks as empty slots, its
// FileDataID tables kept beside the root, its skybox by FileDataID.

// baseline: gen/CMapObj_Load.gen.cpp 0xd10730f8400beb72

#include "gen/Types.gen.hpp"
#include "bind/Counts.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/RootSide.hpp"
#include "bind/Names.hpp"
#include "bind/FileCheck.hpp"
#include "native/Natives.hpp"
#include "native/Switches.hpp"

#include "wxl/Log.hpp"
#include <cstring>

#include "wxl/formats/Chunks.hpp"

#include <algorithm>
#include <cmath>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;
    using wxl::formats::Tag;

    namespace
    {
        /// One chunk of the root: its data in the file's buffer and its size; data null when the root has none.
        struct Found
        {
            uint8_t* data = nullptr;
            uint32_t size = 0;
        };

        /// A chunk's data, or the empty slot (size 0) when the root lacks it.
        template <class T>
        T* Data(const Found& f)
        {
            return reinterpret_cast<T*>(f.data ? f.data : bind::EmptySlot());
        }
    }

    namespace
    {
        uint32_t g_toldSkybox = 0;

        /// The skybox a newer root names by FileDataID, written into its side; null when nothing names it or the
        /// file is not in the archives (logged once a name).
        char* SkyboxById(uint32_t id, char* into, const char* root)
        {
            char name[bind::kNameSize];
            bind::NameOf(id, "m2", name);
            bool firstMiss = false;
            if (!bind::FileThere(name, firstMiss)) {
                if (firstMiss && bind::LogFew(g_toldSkybox))
                    wxl::Log::Warn("map objects: skybox {} of {} is not in the archives", name, root);
                return nullptr;
            }
            std::memcpy(into, name, std::strlen(name) + 1);
            return into;
        }
    }

    // CMapObj::Load, Wow.exe 0x007D7470 (thiscall).
    void __fastcall CMapObj_Load(CMapObj* self, void* /* edx */)
    {
        Found mohd, motx, momt, mogn, mogi, mosb, mosi, mopv, mopt, mopr, movv, movb, molt, mods, modn, modi, modd,
            mfog, mcvp, gfid, mavg, mavd, mgi2, mddi;
        auto* file = static_cast<uint8_t*>(self->m_pWmoData);
        for (const wxl::formats::Chunk& c : wxl::formats::Chunks({file, static_cast<size_t>(self->m_wmoFileSize)}))
        {
            const Found f{file + c.offset + 8, c.Size()};
            switch (c.tag)
            {
            case Tag("MOHD"): mohd = f; break;
            case Tag("MOTX"): motx = f; break;
            case Tag("MOMT"): momt = f; break;
            case Tag("MOGN"): mogn = f; break;
            case Tag("MOGI"): mogi = f; break;
            case Tag("MOSB"): mosb = f; break;
            case Tag("MOSI"): mosi = f; break;
            case Tag("MOPV"): mopv = f; break;
            case Tag("MOPT"): mopt = f; break;
            case Tag("MOPR"): mopr = f; break;
            case Tag("MOVV"): movv = f; break;
            case Tag("MOVB"): movb = f; break;
            case Tag("MOLT"): molt = f; break;
            case Tag("MODS"): mods = f; break;
            case Tag("MODN"): modn = f; break;
            case Tag("MODI"): modi = f; break;
            case Tag("MODD"): modd = f; break;
            case Tag("MFOG"): mfog = f; break;
            case Tag("MCVP"): mcvp = f; break;
            case Tag("GFID"): gfid = f; break;
            case Tag("MAVG"): mavg = f; break;
            case Tag("MAVD"): mavd = f; break;
            case Tag("MGI2"): mgi2 = f; break;
            case Tag("MDDI"): mddi = f; break;
            default: break;
            }
        }

        // The header the client reads whole: a root without one (or a short one) reads zeros.
        self->m_header = mohd.size >= sizeof(SMOHeader) ? reinterpret_cast<SMOHeader*>(mohd.data)
                                                         : reinterpret_cast<SMOHeader*>(bind::EmptySlot());
        self->m_textureNameList = Data<char>(motx);
        self->m_texturesSize = motx.size;
        self->m_materialList = Data<SMOMaterial>(momt);
        self->m_materialsCount = momt.size / sizeof(SMOMaterial);
        self->m_groupNameList = Data<char>(mogn);
        self->m_groupNameSize = mogn.size;
        self->m_groupInfo = Data<SMOGroupInfo>(mogi);
        self->m_groupInfoCount = mogi.size / sizeof(SMOGroupInfo);

        // A newer root: textures by FileDataID (no MOTX), groups by GFID, doodads by MODI, its skybox by MOSI. Its
        // side keeps them.
        const bool newer = !motx.data || gfid.data || modi.data || !modn.data;
        const uint32_t skyboxId = mosi.size >= 4 ? *reinterpret_cast<const uint32_t*>(mosi.data) : 0;
        bind::RootSide* side = nullptr;
        if (newer) {
            side = bind::AttachRoot(self, momt.size / sizeof(SMOMaterial), skyboxId && g_switches.skybox);
        } else {
            bind::ReleaseRoot(self);
        }

        self->m_skybox = mosb.size ? reinterpret_cast<char*>(mosb.data) : nullptr;
        if (self->m_skybox && !self->m_skybox[0]) {
            self->m_skybox = nullptr;
        }
        if (!self->m_skybox && side && side->skyboxName) {
            self->m_skybox = SkyboxById(skyboxId, side->skyboxName, self->m_wmoName);
        }
        if (!self->m_skybox) {
            for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_groupInfoCount); i++) {
                self->m_groupInfo[i].m_flags &= ~0x40000;
            }
        }

        self->m_portalVertexList = Data<C3Vector>(mopv);
        self->m_planeVertCount = mopv.size / sizeof(C3Vector);
        self->m_portalList = Data<SMOPortal>(mopt);
        self->m_portalsCount = mopt.size / sizeof(SMOPortal);

        for (int32_t i = 0; i < self->m_portalsCount; i++) {
            if (std::isnan(static_cast<double>(self->m_portalList[i].m_plane.d))) {
                self->m_portalList[i].m_plane.n.x = 0.0f;
                self->m_portalList[i].m_plane.n.y = 0.0f;
                self->m_portalList[i].m_plane.n.z = 1.0f;
                self->m_portalList[i].m_plane.d = 800000.0f;
            }
        }

        self->m_portalRefList = Data<SMOPortalRef>(mopr);
        self->m_portalRefCount = mopr.size / sizeof(SMOPortalRef);
        self->m_visBlockVertList = Data<C3Vector>(movv);
        self->m_visBlockVertCount = movv.size / sizeof(C3Vector);
        self->m_visBlockList = Data<SMOVisibleBlock>(movb);
        self->m_visBlockCount = movb.size / sizeof(SMOVisibleBlock);
        self->m_lightList = Data<SMOLight>(molt);
        self->m_ligtsCount = molt.size / sizeof(SMOLight);
        self->m_doodadSetList = Data<SMODoodadSet>(mods);
        self->m_doodadSetCount = mods.size / sizeof(SMODoodadSet);
        self->m_doodadNameList = Data<char>(modn);
        self->m_doodadNameSize = modn.size;
        self->m_doodadDefList = Data<SMODoodadDef>(modd);
        self->m_doodadDefCount = modd.size / sizeof(SMODoodadDef);
        self->m_fogList = Data<SMOFog>(mfog);
        self->m_fogsCount = mfog.size / sizeof(SMOFog);

        if (mcvp.data) {
            self->m_convexVolumePlanes = reinterpret_cast<C4Plane*>(mcvp.data);
            self->m_convexVolumePlaneCount = mcvp.size / sizeof(C4Plane);
        }

        if (!side)
            return;
        ++bind::GetCounts().roots;
        side->lightCount = molt.size / sizeof(SMOLight);
        // The base ambient: MAVG's entry of doodad set 0 (else its first); without MAVG, the first ambient volume's.
        if (mavg.size >= 48) {
            side->globalAmbient = mavg.data;
            side->globalAmbientCount = mavg.size / 48;
        } else if (mavd.size >= 48) {
            side->globalAmbient = mavd.data;
            side->globalAmbientCount = 1;
        }
        side->textureIds = !motx.data;
        side->doodadIds = modi.data || !modn.data;
        side->groupIds = reinterpret_cast<const uint32_t*>(gfid.data);
        side->groupIdCount = gfid.size / 4;
        // The LOD levels GFID names: MOHD's numLod (the base included), as far as GFID holds whole levels.
        side->groups = self->m_header->m_nGroups;
        side->lodFlag = (self->m_header->m_flags & 0x10) != 0;
        side->levels = 1;
        if (side->lodFlag && side->groups && self->m_header->m_numLod > 1)
            side->levels = std::min<uint32_t>(self->m_header->m_numLod, side->groupIdCount / side->groups);
        side->groupInfo2 = mgi2.data;
        side->groupInfo2Count = mgi2.size / 8;
        bind::Counts& counts = bind::GetCounts();
        counts.lodGroupInfo2 += mgi2.data != nullptr;
        if (side->lodFlag && self->m_header->m_numLod > side->levels)
            ++counts.lodShortGfid;
        if (side->levels > 1) {
            ++counts.lodRoots;
            for (uint32_t at = side->groups; at < side->levels * side->groups; ++at)
                ++(side->groupIds[at] ? counts.lodFiles : counts.lodNoFile);
        }
        side->doodadIdList = reinterpret_cast<const uint32_t*>(modi.data);
        side->doodadIdCount = modi.size / 4;
        side->skyboxId = skyboxId;
        side->doodadColorScales = reinterpret_cast<const float*>(mddi.data);
        side->doodadColorScaleCount = mddi.size / 4;
    }
}
