// SPDX-License-Identifier: GPL-3.0-or-later
// A group's faces read where the file keeps them.

#include "bind/Polys.hpp"

#include "bind/GroupChunks.hpp"

#include "wxl/formats/Chunks.hpp"
#include "wxl/formats/WmoFormat.hpp"

#include <cstring>

namespace wxl_modern_wmo::bind
{
    namespace wmo = ::wxl::formats::wmo;

    uint32_t PolySize(const client::CMapObjGroup* group)
    {
        const auto* faces = reinterpret_cast<const uint8_t*>(group ? group->m_polyList : nullptr);
        if (!faces || faces == EmptySlot() || !group->m_filePtr)
            return wmo::kPolySize;
        // The chunk header sits right before the data the poly list points at, inside the group's file.
        const auto* file = static_cast<const uint8_t*>(group->m_filePtr);
        if (faces < file + 8 || faces > file + group->m_fileSize)
            return wmo::kPolySize;
        uint32_t tag;
        std::memcpy(&tag, faces - 8, sizeof tag);
        return tag == wxl::formats::Tag("MPY2") ? wmo::kWidePolySize : wmo::kPolySize;
    }

    PolyScope::PolyScope(const client::CMapObjGroup* group) : m_saved(g_polyQuery)
    {
        g_polyQuery.size = PolySize(group);
        g_polyQuery.materials = group && group->m_parent ? static_cast<uint32_t>(group->m_parent->m_materialsCount) : 0;
    }

    bool QueryGroundType(const client::CMapObjGroup* group, uint32_t face, int32_t& groundType)
    {
        if (PolySize(group) != wmo::kWidePolySize || face >= static_cast<uint32_t>(group->m_polyListSize))
            return false;
        const auto* p = reinterpret_cast<const uint8_t*>(group->m_polyList) + face * wmo::kWidePolySize;
        if (!((p[0] | p[1] << 8) & wmo::kWidePolyFlagQueryGroundType))
            return false;
        uint8_t* begin;
        uint8_t* end;
        if (!MogpData(static_cast<uint8_t*>(group->m_filePtr), static_cast<uint32_t>(group->m_fileSize), begin, end))
            return false;
        GroupChunks g;
        IndexGroup(begin, end, g);
        if (!g.mogx || g.mogx.size < 4 || !g.moqg)
            return false;
        uint32_t first;
        std::memcpy(&first, g.mogx.data, sizeof first);
        if (face < first || face - first >= g.moqg.size / 4)
            return false;
        std::memcpy(&groundType, g.moqg.data + 4 * (face - first), sizeof groundType);
        return true;
    }
}
