// SPDX-License-Identifier: GPL-3.0-or-later
// The group file's sub-chunks as writable slots, and the zero block of the slots a group lacks.

#include "bind/GroupChunks.hpp"

#include <cstddef>
#include <span>

namespace wxl_modern_wmo::bind
{
    namespace
    {
        namespace wmo = wxl::formats::wmo;

        alignas(16) uint8_t g_empty[64] = {};

        /// The file's buffer is the client's own and its structures point into it for writing: the SDK's read-only
        /// view of a sub-chunk made writable again.
        Slot Writable(const wmo::SubChunk& chunk) { return {const_cast<uint8_t*>(chunk.data), chunk.size}; }
    }

    uint8_t* EmptySlot() { return g_empty; }

    bool MogpData(uint8_t* file, uint32_t size, uint8_t*& begin, uint8_t*& end)
    {
        std::span<const uint8_t> body;
        if (!wmo::MogpBody(std::span<const uint8_t>(file, size), body))
            return false;
        begin = const_cast<uint8_t*>(body.data());
        end = begin + body.size();
        return true;
    }

    void IndexGroup(uint8_t* begin, uint8_t* end, GroupChunks& out)
    {
        const wmo::GroupIndex index = wmo::IndexGroup(std::span<const uint8_t>(begin, static_cast<size_t>(end - begin)));
        out = {};
        out.mopy = Writable(index.mopy);
        out.mpy2 = Writable(index.mpy2);
        out.movi = Writable(index.movi);
        out.movx = Writable(index.movx);
        out.movt = Writable(index.movt);
        out.monr = Writable(index.monr);
        out.moba = Writable(index.moba);
        out.molr = Writable(index.molr);
        out.modr = Writable(index.modr);
        out.mobn = Writable(index.mobn);
        out.mobr = Writable(index.mobr);
        out.mliq = Writable(index.mliq);
        out.mori = Writable(index.mori);
        out.morb = Writable(index.morb);
        out.mogx = Writable(index.mogx);
        out.moqg = Writable(index.moqg);
        out.moc2 = Writable(index.moc2);
        out.motvCount = index.motvCount;
        for (uint32_t i = 0; i < index.motvCount; ++i)
            out.motv[i] = Writable(index.motv[i]);
        out.mocvCount = index.mocvCount;
        for (uint32_t i = 0; i < index.mocvCount; ++i)
            out.mocv[i] = Writable(index.mocv[i]);
        out.cut = index.cut;
    }
}
