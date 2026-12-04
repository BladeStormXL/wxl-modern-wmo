// SPDX-License-Identifier: GPL-3.0-or-later
// The lighting of a point on one face of a group: the face's vertex colours (MOCV) blended by the point's barycentric
// weights in the plane of the face's two minor axes (weights out of 256, negative ones handed to the other two), the
// colour doubled and saturated (plus the root's ambient colour when its header asks for it, bit 0x2), alpha as blended;
// and the face's flag 0x01. A face past the group's faces, or a group without vertex colours, gives the root's ambient
// colour and flag 0.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"

#include "wxl/offsets/C3Vector.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace wxl_modern_wmo::native
{
    namespace
    {
        constexpr uint16_t kRootAddsAmbient = 0x2;   ///< SMOHeader::m_flags: the ambient colour added to the blend
        constexpr uint8_t kFaceLightFlag = 0x01;     ///< the face flag handed back beside the colour
        constexpr int32_t kWeightScale = 256;

        /// C3Vector::MajorAxis (thiscall): the axis of the vector's largest component, the client's tie-breaking.
        using MajorAxisFn = client::C3Vector_EAxis(__fastcall*)(const client::C3Vector* self, void* edx);

        // Integer steps on the weights. In-range values behave as plain int32_t arithmetic; out-of-range ones (a
        // degenerate face or a point far off it) wrap instead of being undefined.
        int32_t Add(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)); }
        int32_t Sub(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b)); }
        int32_t Mul(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b)); }

        /// A weight (determinant over the face's projected determinant) in 256ths, truncated toward zero. A weight
        /// int32_t cannot hold (zero determinant, NaN, infinite, too large) gives INT32_MIN, what x86's truncating
        /// conversion yields for such a value.
        int32_t Weight(float determinant, float area)
        {
            if (area == 0.0f)
                return std::numeric_limits<int32_t>::min();
            const float scaled = determinant / area * static_cast<float>(kWeightScale);
            if (!(scaled > -2147483648.0f && scaled < 2147483648.0f))
                return std::numeric_limits<int32_t>::min();
            return static_cast<int32_t>(scaled);
        }

        /// A negative weight set to zero, its value handed to the two others: `share` gets its proportional part,
        /// `rest` what remains. A part that int32_t division cannot give (zero divisor, INT32_MIN / -1) leaves the
        /// three weights as they are.
        void Redistribute(int32_t& negative, int32_t& share, int32_t& rest)
        {
            if (negative >= 0)
                return;
            const int32_t divisor = Add(share, rest);
            const int32_t dividend = Mul(negative, share);
            if (divisor == 0 || (divisor == -1 && dividend == std::numeric_limits<int32_t>::min()))
                return;
            const int32_t part = dividend / divisor;
            share = Add(share, part);
            rest = Add(rest, Sub(negative, part));
            negative = 0;
        }

        /// One channel blended from the three vertex colours: the weighted sum shifted down by 8 bits, its low byte.
        uint8_t Blend(int32_t wa, int32_t wb, int32_t wc, uint8_t ca, uint8_t cb, uint8_t cc)
        {
            const int32_t sum = Add(Add(Mul(wa, ca), Mul(wb, cb)), Mul(wc, cc));
            return static_cast<uint8_t>(sum >> 8);
        }

        /// A blended colour channel doubled, plus the ambient channel when asked, saturated at 255.
        uint8_t Brighten(uint8_t blended, uint8_t ambient, bool addAmbient)
        {
            const uint32_t value = 2u * blended + (addAmbient ? ambient : 0u);
            return static_cast<uint8_t>(std::min<uint32_t>(value, 255u));
        }

        float Axis(const client::C3Vector& v, uint32_t axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }
    }

    bool __fastcall CMapObjGroup_QueryLighting(client::CMapObjGroup* self, void*, const client::C3Vector& point, uint16_t face,
                                               client::CImVector* color, uint8_t* flag)
    {
        const client::CMapObj* root = self->m_parent;
        if (face >= static_cast<uint32_t>(self->m_polyListSize) || !self->m_colorVertexList)
        {
            *color = root->m_argbColor;
            *flag = 0;
            return true;
        }

        const uint16_t* corners = &self->m_indices[3u * face];
        const client::C3Vector& a = self->m_vertexList[corners[0]];
        const client::C3Vector& b = self->m_vertexList[corners[1]];
        const client::C3Vector& c = self->m_vertexList[corners[2]];

        // The face's normal picks the projection plane: the two axes other than its major one.
        const client::C3Vector ab{b.x - a.x, b.y - a.y, b.z - a.z};
        const client::C3Vector ac{c.x - a.x, c.y - a.y, c.z - a.z};
        const client::C3Vector normal{ab.y * ac.z - ab.z * ac.y, ab.z * ac.x - ab.x * ac.z, ab.x * ac.y - ab.y * ac.x};
        const auto majorAxis = reinterpret_cast<MajorAxisFn>(wxl::offsets::C3Vector::MajorAxis);
        const uint32_t major = static_cast<uint32_t>(majorAxis(&normal, nullptr));
        const uint32_t u = (major + 1) % 3, v = (major + 2) % 3;

        // Barycentric weights of the point in the projected triangle, by determinants.
        const float abU = Axis(b, u) - Axis(a, u), abV = Axis(b, v) - Axis(a, v);
        const float acU = Axis(c, u) - Axis(a, u), acV = Axis(c, v) - Axis(a, v);
        const float apU = Axis(point, u) - Axis(a, u), apV = Axis(point, v) - Axis(a, v);
        const float area = abU * acV - abV * acU;
        int32_t wb = Weight(apU * acV - apV * acU, area);
        int32_t wc = Weight(abU * apV - abV * apU, area);
        int32_t wa = Sub(Sub(kWeightScale, wb), wc);

        // A point outside the face: each negative weight handed to the other two, in this order.
        Redistribute(wb, wc, wa);
        Redistribute(wc, wb, wa);
        Redistribute(wa, wb, wc);

        const client::CImVector& ca = self->m_colorVertexList[corners[0]];
        const client::CImVector& cb = self->m_colorVertexList[corners[1]];
        const client::CImVector& cc = self->m_colorVertexList[corners[2]];
        const client::CImVector ambient = root->m_argbColor;
        const bool addAmbient = (root->m_header->m_flags & kRootAddsAmbient) != 0;

        client::CImVector lit;
        lit.a = Blend(wa, wb, wc, ca.a, cb.a, cc.a);
        lit.r = Brighten(Blend(wa, wb, wc, ca.r, cb.r, cc.r), ambient.r, addAmbient);
        lit.g = Brighten(Blend(wa, wb, wc, ca.g, cb.g, cc.g), ambient.g, addAmbient);
        lit.b = Brighten(Blend(wa, wb, wc, ca.b, cb.b, cc.b), ambient.b, addAmbient);
        *color = lit;
        *flag = static_cast<uint8_t>(bind::FaceFlags(self->m_polyList, face, bind::PolySize(self)) & kFaceLightFlag);
        return true;
    }
}
