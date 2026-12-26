// SPDX-License-Identifier: GPL-3.0-or-later
// The messages of a building and of a group.

#include "building/Message.hpp"

#include "bind/Batches.hpp"
#include "bind/Census.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "building/Colours.hpp"

#include "wxl/formats/Chunks.hpp"
#include "wxl/formats/WmoFormat.hpp"
#include "wxl/offsets/CMap.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <span>
#include <string_view>

namespace wxl_modern_wmo::building
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace wmo = ::wxl::formats::wmo;

        constexpr uint32_t kAmbientSize = 48, kAmbientColour = 0x14, kAmbientSet = 0x24;   ///< a record of MAVG and MAVD
        constexpr uint32_t kGlowsAtNight = 0x10;     ///< MOMT
        constexpr uint32_t kGroupStrips = 0x20000;   ///< MOGP
        constexpr uint32_t kLayersShader = 23;       ///< the one that reads the pictures past the third
        constexpr uint32_t kNoName = 0xFFFFFFFF;

        constexpr const char* kNames[] = {
            "", "a shader without a program (10, 14, 22, over 24)", "a blend without a program", "a blended material", "a root of the client's own layout",
            "too many materials or ambient colours", "without a number", "a list missing or shorter than its vertices",
            "a batch of a material it does not have", "a batch out of its indices", "drawn by strips", "too large",
            "read before the renderer was there", "without a group read (none yet, or none its load keeps)", "a place of another shape", "refused by the renderer"};
        static_assert(std::size(kNames) == static_cast<size_t>(Refusal::Count));

        /// A name the renderer can take a file by: 1 to 259 bytes, with an extension.
        bool Named(std::string_view name)
        {
            const size_t dot = name.rfind('.');
            return name.size() <= WXL_GX_BUILDING_MAX_NAME_BYTES && dot != std::string_view::npos && dot + 1 < name.size() &&
                   name.find_first_of("\\/", dot) == std::string_view::npos;
        }

        /// The names of a root's pictures, by the value a material has for one: a FileDataID (0: none), or in a root with a table
        /// of names a place in it.
        class Pictures
        {
        public:
            Pictures(const CMapObj* root, bool byId, BuildingMessage& out)
                : m_out(out), m_table(root->m_textureNameList, static_cast<size_t>(std::max(0, root->m_texturesSize))), m_byId(byId)
            {
            }

            /// Where the name is in the message's names, or kNoName.
            uint32_t Add(uint32_t value)
            {
                char found[bind::kNameSize];
                std::string_view name;
                if (m_byId)
                {
                    if (!value)
                        return kNoName;
                    // A fallback name is no path of the client's data.
                    if (bind::NameOf(value, "blp", found))
                        name = found;
                }
                else if (value < m_table.size())
                    name = m_table.substr(value, m_table.find('\0', value) - value);
                if (!Named(name))
                {
                    m_out.unnamed += m_byId || !name.empty();
                    return kNoName;
                }
                const auto at = static_cast<uint32_t>(m_out.names.size());
                m_out.names.append(name).push_back('\0');
                return at;
            }

        private:
            BuildingMessage& m_out;
            std::string_view m_table;
            bool m_byId;
        };

        /// The data of a group's MOGP in its file, after the header. False: it has no file, or one without it.
        bool MogpOf(const CMapObjGroup* group, uint8_t*& begin, uint8_t*& end)
        {
            return group->m_filePtr && bind::MogpData(static_cast<uint8_t*>(group->m_filePtr), static_cast<uint32_t>(group->m_fileSize), begin, end);
        }

        /// A list of the file told when it has an entry a vertex. False: it is there and shorter.
        template <class T>
        bool Take(const bind::Slot& chunk, uint32_t entry, uint32_t vertices, const T*& to)
        {
            to = reinterpret_cast<const T*>(chunk.data);
            return !chunk || chunk.size / entry >= vertices;
        }
    }

    const char* NameOf(Refusal refusal) { return kNames[static_cast<size_t>(refusal)]; }

    Refusal CheckRoot(const CMapObj* root)
    {
        using bind::census::Reason;
        const auto count = static_cast<uint32_t>(std::max(0, root->m_materialsCount));
        const bind::RootSide* side = bind::SideOf(root);
        if (count > WXL_GX_BUILDING_MAX_MATERIALS || (side && side->doodadSetAmbientCount > WXL_GX_BUILDING_MAX_AMBIENTS))
            return Refusal::Large;
        uint32_t reasons = 0;
        for (uint32_t i = 0; i < count; ++i)
            reasons |= bind::census::ReasonsOf(root->m_materialList[i].m_shader, root->m_materialList[i].m_blendMode);
        constexpr std::pair<Reason, Refusal> kOrder[] = {
            {Reason::kShader, Refusal::Shader}, {Reason::kBlend, Refusal::Blend}, {Reason::kBlended, Refusal::Blended}};
        for (const auto& [reason, refusal] : kOrder)
            if (reasons >> static_cast<uint32_t>(reason) & 1u)
                return refusal;
        return Refusal::None;
    }

    bool GlowOf(const SMOMaterial& material, uint8_t (&out)[4])
    {
        const bool glows = (material.m_flags & kGlowsAtNight) != 0;
        if (glows)
            std::memcpy(out, &material.m_frameSidnColor, sizeof out);
        else
            std::memset(out, 0, sizeof out);
        return glows;
    }

    bool MakeBuilding(const CMapObj* root, uint32_t number, BuildingMessage& out)
    {
        const bind::RootSide* side = bind::SideOf(root);
        if (!side || (side->materialCount && !side->savedMaterials))
            return false;
        const SMOHeader& header = *root->m_header;
        out = {};
        out.building = wxl::GxBuilding::Building(number, header.m_flags);
        std::memcpy(out.building.headerAmbient, &header.m_ambColor, 4);

        Pictures pictures(root, side->textureIds, out);
        std::vector<uint32_t> names;
        names.reserve(size_t{side->materialCount} * WXL_GX_BUILDING_MAX_PICTURES);
        for (uint32_t i = 0; i < side->materialCount; ++i)
        {
            const SMOMaterial& from = root->m_materialList[i];
            const bind::MaterialSide& kept = side->materials[i];
            WXL_GxBuildingMaterial& to = out.materials.emplace_back(wxl::GxBuilding::Material(kept.shader, from.m_blendMode, from.m_flags));
            GlowOf(from, to.glow);
            std::memcpy(to.tint, &from.m_diffColor, sizeof to.tint);
            names.push_back(pictures.Add(from.m_texture1));
            names.push_back(pictures.Add(from.m_texture2));
            // In a table of names the third is never 0 where the file has one; past it only roots of ids have pictures.
            const uint32_t extra = kept.shader == kLayersShader && side->textureIds ? kept.extraCount : std::min(kept.extraCount, 1u);
            for (uint32_t k = 0; k < bind::kExtraIds; ++k)
                names.push_back(k < extra && kept.extra[k] ? pictures.Add(kept.extra[k]) : kNoName);
        }
        static_assert(2 + bind::kExtraIds == WXL_GX_BUILDING_MAX_PICTURES);
        for (size_t i = 0; i < names.size(); ++i)   // the names do not move any more
            if (names[i] != kNoName)
                out.materials[i / WXL_GX_BUILDING_MAX_PICTURES].pictures[i % WXL_GX_BUILDING_MAX_PICTURES] = out.names.data() + names[i];

        for (uint32_t i = 0; i < side->doodadSetAmbientCount; ++i)
        {
            const uint8_t* record = side->doodadSetAmbient + size_t{i} * kAmbientSize;
            WXL_GxBuildingAmbient& to = out.ambients.emplace_back();
            uint16_t set;
            std::memcpy(&set, record + kAmbientSet, sizeof set);
            to.doodadSet = set;
            std::memcpy(to.colour, record + kAmbientColour, sizeof to.colour);
        }
        out.building.volumeAmbient = side->volumeAmbient ? side->volumeAmbient + kAmbientColour : nullptr;
        out.building.materialCount = static_cast<uint32_t>(out.materials.size());
        out.building.materials = out.materials.empty() ? nullptr : out.materials.data();
        out.building.ambientCount = static_cast<uint32_t>(out.ambients.size());
        out.building.ambients = out.ambients.empty() ? nullptr : out.ambients.data();
        return true;
    }

    uint32_t FileBatches(const CMapObjGroup* group)
    {
        if (group->m_batchListCount > 0)
            return static_cast<uint32_t>(group->m_batchListCount);
        uint8_t *begin = nullptr, *end = nullptr;
        if (!MogpOf(group, begin, end))
            return 0;
        bind::GroupChunks chunks;
        bind::IndexGroup(begin, end, chunks);
        return chunks.moba.size / sizeof(SMOBatch);
    }

    const uint8_t* OwnAmbient(const CMapObjGroup* group)
    {
        uint8_t *begin = nullptr, *end = nullptr;
        if (MogpOf(group, begin, end))
            for (const wxl::formats::Chunk& chunk : wxl::formats::Chunks(std::span<const uint8_t>(begin, end)))
                if (chunk.tag == wxl::formats::Tag("MDAL") && chunk.Size() >= 4)
                    return begin + chunk.offset + 8;
        return nullptr;
    }

    Refusal MakeGroup(const CMapObjGroup* group, const CMapObj* root, uint32_t number, uint32_t building, const uint8_t* flat, GroupMessage& out)
    {
        uint8_t *begin = nullptr, *end = nullptr;
        if (!MogpOf(group, begin, end))
            return Refusal::List;
        const auto& header = *reinterpret_cast<const SMOGroupHeader*>(begin - sizeof(SMOGroupHeader));
        out = {};
        out.group = wxl::GxBuilding::Group(number, building, header.m_flags);

        bind::GroupChunks chunks;
        bind::IndexGroup(begin, end, chunks);
        const uint32_t batches = chunks.moba.size / sizeof(SMOBatch);
        if (!batches)
            return Refusal::None;   // nothing to draw: it stops who walks into it
        WXL_GxBuildingGroup& to = out.group;
        to.doorBatches = header.m_transBatchCount, to.insideBatches = header.m_intBatchCount, to.outsideBatches = header.m_extBatchCount;
        to.vertexCount = chunks.movt.size / 12;
        to.indexCount = chunks.movi.size / 2;
        to.indices = chunks.movi.data;
        if (!to.vertexCount || !to.indexCount || !chunks.monr || to.doorBatches > batches)
            return Refusal::List;

        bool whole = Take(chunks.movt, 12, to.vertexCount, to.positions) && Take(chunks.monr, 12, to.vertexCount, to.normals) &&
                     Take(chunks.moc2, 4, to.vertexCount, to.weights);
        to.coordinateCount = chunks.motvCount;
        for (uint32_t i = 0; i < chunks.motvCount; ++i)
            whole = Take(chunks.motv[i], 8, to.vertexCount, to.coordinates[i]) && whole;
        to.colourCount = chunks.mocvCount;
        for (uint32_t i = 0; i < chunks.mocvCount; ++i)
            whole = Take(chunks.mocv[i], 4, to.vertexCount, to.colours[i]) && whole;
        if (!whole)
            return Refusal::List;
        if (to.colourCount && colours::Written(root->m_header->m_flags, header.m_flags, to.doorBatches))
        {
            uint32_t size = 0;
            to.colours[0] = colours::Of(group, size);
            if (!to.colours[0] || size != chunks.mocv[0].size)
                return Refusal::Colours;
        }
        if ((header.m_flags & kGroupStrips) && chunks.mori && chunks.morb &&
            *reinterpret_cast<const uint8_t*>(::wxl::offsets::CMap::s_enableTriangleStrips))
            return Refusal::Strips;
        to.ambient = OwnAmbient(group);

        out.batches.resize(batches);
        const auto* from = reinterpret_cast<const SMOBatch*>(chunks.moba.data);
        for (uint32_t i = 0; i < batches; ++i)
        {
            WXL_GxBuildingBatch& batch = out.batches[i];
            batch.firstIndex = from[i].m_indexStart;
            batch.indexCount = from[i].m_indexCount;
            batch.material = bind::MaterialOf(from[i]);
            batch.flags = flat && flat[i] ? WXL_GX_BUILDING_BATCH_LAID_FLAT : 0u;
            if (batch.material >= static_cast<uint32_t>(std::max(0, root->m_materialsCount)))
                return Refusal::Material;
            if (batch.indexCount % 3 || batch.firstIndex > to.indexCount || batch.indexCount > to.indexCount - batch.firstIndex)
                return Refusal::Batch;
        }
        to.batchCount = batches;
        to.batches = out.batches.data();

        const uint64_t bytes = uint64_t{to.vertexCount} * (24u + 4u * to.colourCount + 8u * to.coordinateCount + (to.weights ? 4u : 0u)) +
                               uint64_t{to.indexCount} * to.indexBytes + uint64_t{batches} * sizeof(WXL_GxBuildingBatch) + 64u;
        if (bytes > WXL_GX_BUILDING_MAX_GROUP_BYTES)
            return Refusal::Bytes;
        out.bytes = static_cast<uint32_t>(bytes);
        return Refusal::None;
    }

    bool Upright(const float (&m)[16])
    {
        constexpr float kSame = 0.01f;   // half of what the renderer allows
        for (const float value : m)
            if (!std::isfinite(value))
                return false;
        if (m[3] != 0.0f || m[7] != 0.0f || m[11] != 0.0f || m[15] != 1.0f)
            return false;
        const float *x = m, *y = m + 4, *z = m + 8;
        const auto dot = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
        const float size = dot(x, x);
        if (!(size > 0.0f) || std::fabs(dot(y, y) - size) > kSame * size || std::fabs(dot(z, z) - size) > kSame * size ||
            std::fabs(dot(x, y)) > kSame * size || std::fabs(dot(x, z)) > kSame * size || std::fabs(dot(y, z)) > kSame * size)
            return false;
        const float cross[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
        return dot(cross, z) > 0.0f;
    }
}
