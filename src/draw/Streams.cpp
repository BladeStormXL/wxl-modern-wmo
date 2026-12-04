// SPDX-License-Identifier: GPL-3.0-or-later
// Our second vertex stream: MOTV 3, MOTV 4 and MOC2 of a group, in a block of the client's vertex buffer list.

#include "draw/Streams.hpp"

#include "draw/Gx.hpp"
#include "draw/PassTrace.hpp"

#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/VBBList.hpp"

#include <cstring>
#include <unordered_map>

namespace wxl_modern_wmo::draw::streams
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        struct Stream
        {
            const C2Vector* uv[2] = {};
            uint32_t uvCount[2] = {};
            const CImVector* layers = nullptr;
            uint32_t layerCount = 0;
            VBBList_Block* block = nullptr;   ///< the client's list writes null here when it takes the block back
        };

        std::unordered_map<const CMapObjGroup*, Stream> g_streams;
        Counters g_counters;

        VBBList& List() { return *reinterpret_cast<VBBList*>(off::CMapObjGroup::vertexVBList); }

        void Free(Stream& s)
        {
            if (s.block)
                reinterpret_cast<off::VBBList::FreeVBBFn>(off::VBBList::FreeVBB)(&List(), nullptr, s.block);
            s.block = nullptr;
        }

        void Fill(const CMapObjGroup* group, const Stream& s, CGxBuf* buf)
        {
            uint8_t* out = gx::Lock(buf);
            if (!out)
                return;
            const bool rgba = gx::RgbaColors();
            const auto count = static_cast<uint32_t>(group->m_vertexListCount);
            for (uint32_t i = 0; i < count; ++i, out += kVertexBytes) {
                C2Vector uv[2] = {};
                for (int k = 0; k < 2; ++k)
                    if (s.uv[k] && i < s.uvCount[k])
                        uv[k] = s.uv[k][i];
                CImVector c{};
                if (s.layers && i < s.layerCount) {
                    c = s.layers[i];
                    if (rgba)
                        c = CImVector{s.layers[i].r, s.layers[i].g, s.layers[i].b, s.layers[i].a};
                }
                std::memcpy(out, uv, 16);
                std::memcpy(out + 16, &c, 4);
            }
            gx::Unlock(buf, static_cast<uint32_t>(group->m_vertexListCount) * kVertexBytes);
            ++g_counters.filled;
        }

        // Our attributes: the third and fourth coordinates (float2) and the layer weights (the client's colour type).
        const CGxVertexAttrib kAttribs[3] = {
            {GxVA_TexCoord2, 3, 0, kVertexBytes},
            {GxVA_TexCoord3, 3, 8, kVertexBytes},
            {GxVA_TexCoord4, 0, 16, kVertexBytes},
        };
    }

    void Record(const CMapObjGroup* group, const bind::GroupChunks& g)
    {
        Drop(group);
        Stream s;
        for (uint32_t k = 0; k < 2; ++k)
            if (g.motvCount > 2 + k) {
                s.uv[k] = reinterpret_cast<const C2Vector*>(g.motv[2 + k].data);
                s.uvCount[k] = g.motv[2 + k].size / 8;
            }
        if (g.moc2) {
            s.layers = reinterpret_cast<const CImVector*>(g.moc2.data);
            s.layerCount = g.moc2.size / 4;
        }
        if (!s.uv[0] && !s.uv[1] && !s.layers)
            return;
        g_streams.emplace(group, s);
        ++g_counters.groups;
    }

    void Drop(const CMapObjGroup* group)
    {
        const auto it = g_streams.find(group);
        if (it == g_streams.end())
            return;
        Free(it->second);
        g_streams.erase(it);
    }

    void FreeBlock(const CMapObjGroup* group)
    {
        const auto it = g_streams.find(group);
        if (it != g_streams.end())
            Free(it->second);
    }

    bool Bind(CMapObjGroup* group)
    {
        // A group whose file has none of the sets reads zeros (its own entry: the block follows the group's size).
        Stream& s = g_streams[group];
        if (!s.block) {
            const trace::Scope timed(trace::Part::kStream);
            reinterpret_cast<off::VBBList::AllocVBBFn>(off::VBBList::AllocVBB)(&List(), nullptr, &s.block, kVertexBytes,
                                                                             static_cast<uint32_t>(group->m_vertexListCount));
        }
        if (!s.block || !s.block->m_buffer)
            return false;
        CGxBuf* buf = s.block->m_buffer;
        if (!buf->m_hasData || !buf->m_valid) {
            const trace::Scope timed(trace::Part::kStream);
            Fill(group, s, buf);
        }
        gx::VertexFormat(buf, kAttribs, 3);
        // The client's two-layer attributes (position, normal, two colours, two coordinates), then ours.
        gx::VertexMask(0xF9u | 1u << GxVA_TexCoord2 | 1u << GxVA_TexCoord3 | 1u << GxVA_TexCoord4);
        return true;
    }

    Counters Now() { return g_counters; }
}
