// SPDX-License-Identifier: GPL-3.0-or-later
// The group file walk: the top chunks for MOGP, then its sub-chunks by tag.

#include "bind/GroupChunks.hpp"

namespace wxl_modern_wmo::bind
{
    namespace
    {
        using wxl::formats::Tag;

        alignas(16) uint8_t g_empty[64] = {};
    }

    uint8_t* EmptySlot() { return g_empty; }

    bool MogpData(uint8_t* file, uint32_t size, uint8_t*& begin, uint8_t*& end)
    {
        for (const wxl::formats::Chunk& c : wxl::formats::Chunks({file, size}))
        {
            if (c.tag != Tag("MOGP"))
                continue;
            if (c.Size() < 0x44)
                return false;
            begin = const_cast<uint8_t*>(c.data.data()) + 0x44;
            end = const_cast<uint8_t*>(c.data.data()) + c.Size();
            return true;
        }
        return false;
    }

    void IndexGroup(uint8_t* begin, uint8_t* end, GroupChunks& out)
    {
        out = {};
        const wxl::formats::Chunks inside({begin, static_cast<size_t>(end - begin)});
        for (const wxl::formats::Chunk& c : inside)
        {
            const Slot slot{const_cast<uint8_t*>(c.data.data()), c.Size()};
            switch (c.tag)
            {
            case Tag("MOPY"): out.mopy = slot; break;
            case Tag("MPY2"): out.mpy2 = slot; break;
            case Tag("MOVI"): out.movi = slot; break;
            case Tag("MOVX"): out.movx = slot; break;
            case Tag("MOVT"): out.movt = slot; break;
            case Tag("MONR"): out.monr = slot; break;
            case Tag("MOBA"): out.moba = slot; break;
            case Tag("MOLR"): out.molr = slot; break;
            case Tag("MODR"): out.modr = slot; break;
            case Tag("MOBN"): out.mobn = slot; break;
            case Tag("MOBR"): out.mobr = slot; break;
            case Tag("MLIQ"): out.mliq = slot; break;
            case Tag("MORI"): out.mori = slot; break;
            case Tag("MORB"): out.morb = slot; break;
            case Tag("MOGX"): out.mogx = slot; break;
            case Tag("MOQG"): out.moqg = slot; break;
            case Tag("MOC2"): out.moc2 = slot; break;
            case Tag("MOTV"):
                if (out.motvCount < 4)
                    out.motv[out.motvCount++] = slot;
                break;
            case Tag("MOCV"):
                if (out.mocvCount < 2)
                    out.mocv[out.mocvCount++] = slot;
                break;
            default:
                break;
            }
        }
        out.cut = inside.Error() != wxl::formats::ChunkError::None;
    }
}
