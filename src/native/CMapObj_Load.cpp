// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::Load replaced whole: the root's top-level chunks found by tag (wxl::formats::Chunks), each table of the
// client's CMapObj pointed at its chunk's data with its count (a chunk the file lacks: the shared empty slot, count 0);
// portal planes whose distance is NaN replaced, the groups' skybox flag cleared when the root has no skybox. A root laid
// out by a newer client gets its side (bind::RootSide): its FileDataID tables, its skybox named by MOSI, its counts.

#include "client/Types.hpp"
#include "bind/Census.hpp"
#include "bind/Counts.hpp"
#include "bind/FileCheck.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "building/Buildings.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"
#include "wxl/formats/Chunks.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        using wxl::formats::Tag;

        /// The record sizes the counts divide by.
        constexpr uint32_t kMaterialSize = 64, kGroupInfoSize = 32, kVertexSize = 12, kPortalSize = 20, kPortalRefSize = 8,
                           kVisBlockSize = 4, kLightSize = 48, kDoodadSetSize = 32, kDoodadDefSize = 40, kFogSize = 48,
                           kPlaneSize = 16, kIdSize = 4, kAmbientSize = 48, kGroupInfo2Size = 8;

        /// MOGI's skybox flag, cleared when the root has no skybox; MOHD's LOD flag.
        constexpr uint32_t kGroupSkyboxFlag = 0x40000;
        constexpr uint16_t kHeaderLodFlag = 0x10;

        /// The plane a portal whose distance is NaN is given.
        constexpr float kPortalDistance = 800000.0f;

        uint32_t g_toldSkybox = 0;

        /// The root's chunks this load reads, each the last of its tag in the file (no data: the file lacks it).
        struct RootChunks
        {
            bind::Slot mohd, motx, momt, mogn, mogi, mosb, mosi, mopv, mopt, mopr, movv, movb, molt, mods, modn, modi, modd,
                mfog, mcvp, gfid, mavg, mavd, mgi2, mddi;
        };

        struct TagSlot
        {
            uint32_t tag;
            bind::Slot RootChunks::*slot;
        };

        constexpr TagSlot kTags[] = {
            {Tag("MOHD"), &RootChunks::mohd}, {Tag("MOTX"), &RootChunks::motx}, {Tag("MOMT"), &RootChunks::momt},
            {Tag("MOGN"), &RootChunks::mogn}, {Tag("MOGI"), &RootChunks::mogi}, {Tag("MOSB"), &RootChunks::mosb},
            {Tag("MOSI"), &RootChunks::mosi}, {Tag("MOPV"), &RootChunks::mopv}, {Tag("MOPT"), &RootChunks::mopt},
            {Tag("MOPR"), &RootChunks::mopr}, {Tag("MOVV"), &RootChunks::movv}, {Tag("MOVB"), &RootChunks::movb},
            {Tag("MOLT"), &RootChunks::molt}, {Tag("MODS"), &RootChunks::mods}, {Tag("MODN"), &RootChunks::modn},
            {Tag("MODI"), &RootChunks::modi}, {Tag("MODD"), &RootChunks::modd}, {Tag("MFOG"), &RootChunks::mfog},
            {Tag("MCVP"), &RootChunks::mcvp}, {Tag("GFID"), &RootChunks::gfid}, {Tag("MAVG"), &RootChunks::mavg},
            {Tag("MAVD"), &RootChunks::mavd}, {Tag("MGI2"), &RootChunks::mgi2}, {Tag("MDDI"), &RootChunks::mddi},
        };

        /// The file's top-level chunks in file order, as far as the SDK's walk reads them; a tag seen again replaces
        /// the one before. The buffer is the client's own and writable: the data pointers are taken from it.
        RootChunks FindChunks(uint8_t* file, uint32_t size)
        {
            RootChunks found;
            const wxl::formats::Chunks chunks(std::span<const uint8_t>(file, size));
            for (const wxl::formats::Chunk& chunk : chunks)
                for (const TagSlot& known : kTags)
                    if (chunk.tag == known.tag) {
                        found.*known.slot = {file + chunk.offset + 8, static_cast<uint32_t>(chunk.Size())};
                        break;
                    }
            return found;
        }

        /// A table's data: the chunk's, or the shared empty slot when the file lacks it.
        template <class T>
        T* TableOf(const bind::Slot& chunk)
        {
            return reinterpret_cast<T*>(chunk ? chunk.data : bind::EmptySlot());
        }

        /// A side table's data: the chunk's, or null when the file lacks it.
        template <class T>
        const T* SideTableOf(const bind::Slot& chunk)
        {
            return reinterpret_cast<const T*>(chunk.data);
        }

        int32_t CountOf(const bind::Slot& chunk, uint32_t record) { return static_cast<int32_t>(chunk.size / record); }

        /// MOSI's skybox FileDataID: its first word, or 0 when it holds less than one.
        uint32_t SkyboxIdOf(const bind::Slot& mosi)
        {
            uint32_t id = 0;
            if (mosi.size >= sizeof id)
                std::memcpy(&id, mosi.data, sizeof id);
            return id;
        }

        /// The client's tables and counts, each from its chunk.
        void SetTables(CMapObj* self, const RootChunks& c)
        {
            self->m_header = c.mohd.size >= sizeof(SMOHeader) ? reinterpret_cast<SMOHeader*>(c.mohd.data)
                                                              : reinterpret_cast<SMOHeader*>(bind::EmptySlot());
            self->m_textureNameList = TableOf<char>(c.motx);
            self->m_texturesSize = static_cast<int32_t>(c.motx.size);
            self->m_materialList = TableOf<SMOMaterial>(c.momt);
            self->m_materialsCount = CountOf(c.momt, kMaterialSize);
            self->m_groupNameList = TableOf<char>(c.mogn);
            self->m_groupNameSize = static_cast<int32_t>(c.mogn.size);
            self->m_groupInfo = TableOf<SMOGroupInfo>(c.mogi);
            self->m_groupInfoCount = CountOf(c.mogi, kGroupInfoSize);
            self->m_portalVertexList = TableOf<C3Vector>(c.mopv);
            self->m_planeVertCount = CountOf(c.mopv, kVertexSize);
            self->m_portalList = TableOf<SMOPortal>(c.mopt);
            self->m_portalsCount = CountOf(c.mopt, kPortalSize);
            self->m_portalRefList = TableOf<SMOPortalRef>(c.mopr);
            self->m_portalRefCount = CountOf(c.mopr, kPortalRefSize);
            self->m_visBlockVertList = TableOf<C3Vector>(c.movv);
            self->m_visBlockVertCount = CountOf(c.movv, kVertexSize);
            self->m_visBlockList = TableOf<SMOVisibleBlock>(c.movb);
            self->m_visBlockCount = CountOf(c.movb, kVisBlockSize);
            self->m_lightList = TableOf<SMOLight>(c.molt);
            self->m_ligtsCount = CountOf(c.molt, kLightSize);
            self->m_doodadSetList = TableOf<SMODoodadSet>(c.mods);
            self->m_doodadSetCount = c.mods.size / kDoodadSetSize;
            self->m_doodadNameList = TableOf<char>(c.modn);
            self->m_doodadNameSize = static_cast<int32_t>(c.modn.size);
            self->m_doodadDefList = TableOf<SMODoodadDef>(c.modd);
            self->m_doodadDefCount = CountOf(c.modd, kDoodadDefSize);
            self->m_fogList = TableOf<SMOFog>(c.mfog);
            self->m_fogsCount = CountOf(c.mfog, kFogSize);
            if (c.mcvp) {
                self->m_convexVolumePlanes = reinterpret_cast<C4Plane*>(c.mcvp.data);
                self->m_convexVolumePlaneCount = CountOf(c.mcvp, kPlaneSize);
            }
        }

        /// The root's skybox: MOSB's name when it gives one, else (a side with room for it) MOSI's FileDataID name when
        /// the archives have that file; null otherwise.
        char* FindSkybox(CMapObj* self, const RootChunks& c, bind::RootSide* side, uint32_t skyboxId)
        {
            char* skybox = c.mosb && c.mosb.size ? reinterpret_cast<char*>(c.mosb.data) : nullptr;
            if (skybox && !*skybox)
                skybox = nullptr;
            if (skybox || !side || !side->skyboxName)
                return skybox;
            char name[bind::kNameSize];
            bind::NameOf(skyboxId, "m2", name);   // a name nothing gives: its fallback, which the archives lack
            bool firstMiss = false;
            if (bind::FileThere(name, firstMiss)) {
                std::memcpy(side->skyboxName, name, std::strlen(name) + 1);
                return side->skyboxName;
            }
            if (firstMiss && bind::LogFew(g_toldSkybox))
                wxl::Log::Warn("skybox {} of {} is not in the archives", name, self->m_wmoName);
            return nullptr;
        }

        /// Portals whose plane distance is NaN (tested as a double) get the plane z = 800000, written in the file.
        void FixPortals(CMapObj* self)
        {
            for (int32_t i = 0; i < self->m_portalsCount; ++i) {
                C4Plane& plane = self->m_portalList[i].m_plane;
                if (std::isnan(static_cast<double>(plane.d)))
                    plane = {{0.0f, 0.0f, 1.0f}, kPortalDistance};
            }
        }

        /// What a newer root keeps beside the client's fields, and the counts of its kind.
        void FillSide(bind::RootSide& side, const CMapObj* self, const RootChunks& c, uint32_t skyboxId)
        {
            bind::Counts& counts = bind::GetCounts();
            ++counts.roots;
            side.lightCount = c.molt.size / kLightSize;
            if (c.mavg.size >= kAmbientSize) {
                side.globalAmbient = c.mavg.data;
                side.globalAmbientCount = c.mavg.size / kAmbientSize;
            } else if (c.mavd.size >= kAmbientSize) {
                side.globalAmbient = c.mavd.data;
                side.globalAmbientCount = 1;
            }
            side.doodadSetAmbientCount = c.mavg.size / kAmbientSize;
            side.doodadSetAmbient = side.doodadSetAmbientCount ? c.mavg.data : nullptr;
            side.volumeAmbient = c.mavd.size >= kAmbientSize ? c.mavd.data : nullptr;
            side.textureIds = !c.motx;
            side.doodadIds = c.modi || !c.modn;
            side.groupIds = SideTableOf<uint32_t>(c.gfid);
            side.groupIdCount = c.gfid.size / kIdSize;

            const SMOHeader& header = *self->m_header;
            const uint32_t lods = header.m_numLod;
            side.groups = header.m_nGroups;
            side.lodFlag = (header.m_flags & kHeaderLodFlag) != 0;
            side.levels = 1;
            // A GFID shorter than one whole level gives 0 levels.
            if (side.lodFlag && side.groups && lods > 1)
                side.levels = std::min(lods, side.groupIdCount / side.groups);
            side.groupInfo2 = SideTableOf<uint8_t>(c.mgi2);
            side.groupInfo2Count = c.mgi2.size / kGroupInfo2Size;
            if (c.mgi2)
                ++counts.lodGroupInfo2;
            if (side.lodFlag && lods > side.levels)
                ++counts.lodShortGfid;
            if (side.levels > 1) {
                ++counts.lodRoots;
                // The entries of levels 1 on (the base's come first): within GFID, as levels * groups <= its count.
                for (uint32_t i = side.groups; i < side.levels * side.groups; ++i)
                    ++(side.groupIds[i] ? counts.lodFiles : counts.lodNoFile);
            }
            side.doodadIdList = SideTableOf<uint32_t>(c.modi);
            side.doodadIdCount = c.modi.size / kIdSize;
            side.skyboxId = skyboxId;
            side.doodadColorScales = SideTableOf<float>(c.mddi);
            side.doodadColorScaleCount = c.mddi.size / kIdSize;
        }
    }

    // CMapObj::Load (wxl::offsets::CMapObj::Load, thiscall, no argument): the root's file, already in m_pWmoData, read
    // by tag into the client's fields.
    void __fastcall CMapObj_Load(CMapObj* self, void* /*edx*/)
    {
        const RootChunks c = FindChunks(static_cast<uint8_t*>(self->m_pWmoData), static_cast<uint32_t>(self->m_wmoFileSize));
        SetTables(self, c);

        // A newer client's layout: textures by FileDataID (no MOTX), group files by GFID, doodads by MODI (or no MODN).
        const bool newer = !c.motx || c.gfid || c.modi || !c.modn;
        const uint32_t skyboxId = SkyboxIdOf(c.mosi);
        bind::RootSide* side = nullptr;
        if (newer)
            side = bind::AttachRoot(self, c.momt.size / kMaterialSize, skyboxId != 0);
        else
            bind::ReleaseRoot(self);

        self->m_skybox = FindSkybox(self, c, side, skyboxId);
        if (!self->m_skybox)
            for (int32_t i = 0; i < self->m_groupInfoCount; ++i)
                self->m_groupInfo[i].m_flags &= ~kGroupSkyboxFlag;
        FixPortals(self);

        if (side)
            FillSide(*side, self, c, skyboxId);
        bind::census::RootRead(self, side != nullptr);
        building::RootRead(self, side != nullptr);
    }
}
