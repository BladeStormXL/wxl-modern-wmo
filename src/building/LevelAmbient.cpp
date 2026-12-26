// SPDX-License-Identifier: GPL-3.0-or-later
// The far levels by group, the colour of each room asked for.

#include "building/LevelAmbient.hpp"

#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "building/Message.hpp"
#include "lod/Levels.hpp"

#include "wxl/formats/Chunks.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstring>
#include <iterator>
#include <map>
#include <unordered_map>
#include <utility>

namespace wxl_modern_wmo::building::levels
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace stock
        {
            inline const auto SFileReadFile = reinterpret_cast<off::SFileReadFileFn>(off::SFileReadFile);
            inline const auto SFileCloseFile = reinterpret_cast<off::SFileCloseFileFn>(off::SFileCloseFile);
            inline const auto SFileGetFileSize = reinterpret_cast<off::SFileGetFileSizeFn>(off::SFileGetFileSize);
            inline const auto SFileSetFilePointer = reinterpret_cast<off::SFile::SetFilePointerFn>(off::SFile::SetFilePointer);
        }

        constexpr uint32_t kGroupMade = 0x1;       ///< CMapObjGroup::m_unkLoadedFlag
        constexpr uint32_t kLitOutside = 0x48;     ///< MOGP
        constexpr uint32_t kMostChunks = 256;      ///< of a file or of its MOGP: past it the file is no group's

        struct Colour
        {
            bool there = false;
            uint8_t bytes[4] = {};
        };
        std::unordered_map<const CMapObjGroup*, uint32_t> g_levels;             // by far level, the index it stands at
        std::map<std::pair<const CMapObj*, uint32_t>, Colour> g_rooms;          // by group index, once looked up
        uint32_t g_opened = 0;

        bool ReadAt(void* file, uint32_t at, void* to, uint32_t size)
        {
            uint32_t read = 0;
            return stock::SFileSetFilePointer(file, static_cast<int32_t>(at), nullptr, 0) == at &&
                   stock::SFileReadFile(file, to, size, &read, nullptr, 0) && read == size;
        }

        /// Where the first chunk of this tag is in [at, end) of an open file, its data and its size.
        bool Find(void* file, uint32_t at, uint32_t end, uint32_t tag, uint32_t& data, uint32_t& size)
        {
            uint32_t head[2];
            for (uint32_t i = 0; i < kMostChunks && at <= end && end - at >= sizeof head && ReadAt(file, at, head, sizeof head); ++i)
            {
                data = at + sizeof head, size = head[1];
                if (size > end - data)
                    return false;
                if (head[0] == tag)
                    return true;
                at = data + size;
            }
            return false;
        }

        Colour FromFile(void* file)
        {
            Colour colour;
            uint32_t data = 0, size = 0;
            if (Find(file, 0, stock::SFileGetFileSize(file, nullptr), wxl::formats::Tag("MOGP"), data, size) && size >= sizeof(SMOGroupHeader) &&
                Find(file, data + sizeof(SMOGroupHeader), data + size, wxl::formats::Tag("MDAL"), data, size) && size >= sizeof colour.bytes)
                colour.there = ReadAt(file, data, colour.bytes, sizeof colour.bytes);
            return colour;
        }
    }

    void Made(const CMapObjGroup* level, uint32_t index) { g_levels[level] = index; }

    void GroupFreed(const CMapObjGroup* group) { g_levels.erase(group); }

    void RootFreed(const CMapObj* root)
    {
        g_rooms.erase(g_rooms.lower_bound({root, 0}), g_rooms.upper_bound({root, ~0u}));
    }

    void NewFrame() { g_opened = 0; }

    const uint8_t* AmbientOf(const CMapObjGroup* group, const CMapObj* root, bool& later)
    {
        const auto level = g_levels.find(group);
        const bind::RootSide* side = bind::SideOf(root);
        if (level == g_levels.end() || !side || (static_cast<uint32_t>(group->m_flags) & kLitOutside))
            return nullptr;
        const uint32_t index = level->second;
        auto room = g_rooms.find({root, index});
        if (room == g_rooms.end())
        {
            Colour colour;
            // The root's slot may hold a far level too, in place of a group that is not read (lod/Bases.hpp).
            const CMapObjGroup* base = index < std::size(root->m_mapObjGroupArray) ? root->m_mapObjGroupArray[index] : nullptr;
            if (base && (base->m_unkLoadedFlag & kGroupMade) && base->m_filePtr && !g_levels.count(base))
            {
                if (const uint8_t* own = OwnAmbient(base))
                    colour.there = true, std::memcpy(colour.bytes, own, sizeof colour.bytes);
            }
            else
            {
                char name[bind::kNameSize];
                void* file = nullptr;
                if (const uint32_t id = lod::FileId(*side, index, 0); id && bind::NameOf(id, "wmo", name))
                {
                    if (g_opened >= kOpens)
                    {
                        later = true;
                        return nullptr;
                    }
                    ++g_opened;
                    if (bind::OpenIfThere(name, &file))
                    {
                        colour = FromFile(file);
                        stock::SFileCloseFile(file);
                    }
                }
            }
            room = g_rooms.emplace(std::pair{root, index}, colour).first;
        }
        return room->second.there ? room->second.bytes : nullptr;
    }
}
