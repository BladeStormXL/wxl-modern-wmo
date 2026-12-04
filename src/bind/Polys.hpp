// SPDX-License-Identifier: GPL-3.0-or-later
// A group's faces read where the file keeps them: MOPY's 2-byte records (flags, material byte) or MPY2's 4-byte ones
// (flags u16, material u16), and MOQG's ground types; the record size of the faces a client query walks.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// A face record: MOPY's size and MPY2's.
    constexpr uint32_t kPolySize = 2, kWidePolySize = 4;
    /// The material a face without one gives: MOPY's byte, MPY2's u16 (the client's tests take MOPY's).
    constexpr uint32_t kNoMaterial = 0xFF, kNoWideMaterial = 0xFFFF;
    /// MPY2's flag: the face's ground type is MOQG's, at its index past MOGX's first face.
    constexpr uint32_t kQueryGroundType = 0x100;

    /// The face records a client query walks: their size and the material count of their root.
    struct PolyQuery
    {
        uint32_t size = kPolySize;
        uint32_t materials = 0;
    };
    inline PolyQuery g_polyQuery;

    /// A group's face record size: MPY2's when its poly list is that chunk's (the tag before it), else MOPY's.
    uint32_t PolySize(const gen::CMapObjGroup* group);

    /// One client query over a group: the face record size and its root's materials while it runs.
    class PolyScope
    {
    public:
        explicit PolyScope(const gen::CMapObjGroup* group);
        ~PolyScope() { g_polyQuery = m_saved; }
        PolyScope(const PolyScope&) = delete;
        PolyScope& operator=(const PolyScope&) = delete;

    private:
        PolyQuery m_saved;
    };

    /// A face's flags byte (the low byte of MPY2's u16), where the client also keeps its visited mark (0x80).
    inline uint8_t& FaceFlags(gen::SMOPoly* faces, uint32_t face, uint32_t size)
    {
        return reinterpret_cast<uint8_t*>(faces)[face * size];
    }

    /// The face's 16 bits the client tests ignore flags against: MOPY's flags and material bytes; MPY2's flags
    /// byte alone (its upper flag bits carry the file's own meanings, its material is no byte).
    inline uint16_t FaceBits(const gen::SMOPoly* faces, uint32_t face, uint32_t size)
    {
        const auto* p = reinterpret_cast<const uint8_t*>(faces) + face * size;
        return size == kPolySize ? static_cast<uint16_t>(p[0] | p[1] << 8) : p[0];
    }

    /// A face's material: MOPY's byte as the client reads it; MPY2's u16, kNoWideMaterial for none or past the
    /// root's materials.
    inline uint32_t FaceMaterial(const gen::SMOPoly* faces, uint32_t face, uint32_t size, uint32_t materials)
    {
        const auto* p = reinterpret_cast<const uint8_t*>(faces) + face * size;
        if (size == kPolySize)
            return p[1];
        const uint32_t m = static_cast<uint32_t>(p[2] | p[3] << 8);
        return m < materials ? m : kNoWideMaterial;
    }

    /// Whether a face's material is none, by its record size.
    inline bool NoMaterial(uint32_t material, uint32_t size)
    {
        return material == (size == kPolySize ? kNoMaterial : kNoWideMaterial);
    }

    /// The record after `face`.
    inline gen::SMOPoly* NextFace(gen::SMOPoly* face, uint32_t size)
    {
        return reinterpret_cast<gen::SMOPoly*>(reinterpret_cast<uint8_t*>(face) + size);
    }

    /// A face's ground type from MOQG when MPY2 marks it so (0x100) and MOQG holds it; false otherwise.
    bool QueryGroundType(const gen::CMapObjGroup* group, uint32_t face, int32_t& groundType);
}
