// SPDX-License-Identifier: GPL-3.0-or-later
// The steps the volume queries of a group (a box or a frustum: every face touching the volume) share between their
// face by face readers and the box query's digest reader: the test limit, a face recorded as tested and marked visited
// (0x80) at the group's face record size, a face appended to the hits. Then the whole of one face read face by face:
// left alone when its flags byte shares a bit with the query's ignore flags, else tested and, unless the client's
// rejection function finds the triangle wholly outside the volume, appended to the hits.

#pragma once

#include "client/Types.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"

#include "wxl/offsets/BspQuery.hpp"

#include <cstdint>
#include <type_traits>

namespace wxl_modern_wmo::native::volume
{
    inline constexpr uint8_t kFaceVisited = 0x80;    ///< flags byte: tested by the current query
    inline constexpr int32_t kQueryOverflow = 0x1;   ///< set in *m_overflowFlags when the test limit stops a face

    /// The client's count of faces tested by the current query (testFaceSub).
    inline uint32_t& TestedCount() { return *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::testFaceSub); }

    /// The client's count of faces hit by the current query (hitFaceSub).
    inline uint32_t& HitCount() { return *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::hitFaceSub); }

    /// Whether the test limit is reached; when it is, the overflow bit is set in the word `overflow` points at (if any),
    /// its other bits kept.
    inline bool AtLimit(int32_t* overflow)
    {
        if (TestedCount() < bind::TestLimit())
            return false;
        if (overflow)
            *overflow |= kQueryOverflow;
        return true;
    }

    /// The face appended to our tested list and marked visited in `flagsByte` (its other bits kept).
    inline void MarkTested(uint8_t& flagsByte, uint16_t face)
    {
        uint32_t& tested = TestedCount();
        bind::g_testFaces[tested] = face;
        ++tested;
        flagsByte = static_cast<uint8_t>(flagsByte | kFaceVisited);
    }

    /// The face appended to the hits (ours, and the client's while it has room).
    inline void AddHit(uint16_t face)
    {
        uint32_t& hits = HitCount();
        bind::RecordHit(hits, face);
        ++hits;
    }

    /// A client rejection function (cdecl): true when the triangle of the three vertices lies wholly outside `volume`.
    template <class Volume>
    using RejectFn = bool(__cdecl*)(const Volume* volume, const client::C3Vector* a, const client::C3Vector* b,
                                    const client::C3Vector* c);

    /// One face of a leaf of a volume query, read face by face; `rejectAt` the address of the client's rejection
    /// function for the query's volume.
    template <class Volume, class Query>
    void QueryFace(Query& query, uint16_t face, uintptr_t rejectAt)
    {
        static_assert(std::is_same_v<decltype(query.m_volume), const Volume*>, "the rejection takes the query's volume");

        uint8_t& flagsByte = bind::FaceFlags(query.m_faces, face, bind::g_polyQuery.size);
        if (query.m_faceIgnoreFlags & flagsByte)
            return;
        if (AtLimit(query.m_overflowFlags))
            return;
        MarkTested(flagsByte, face);

        const uint16_t* corners = query.m_indices + 3u * face;
        const auto reject = reinterpret_cast<RejectFn<Volume>>(rejectAt);
        if (reject(query.m_volume, &query.m_vertexList[corners[0]], &query.m_vertexList[corners[1]],
                   &query.m_vertexList[corners[2]]))
            return;
        AddHit(face);
    }
}
