// SPDX-License-Identifier: GPL-3.0-or-later
// The client's device calls of the map object draw: a texture or a program bound through its RsSet, its shader constants,
// its vertex buffer locks and vertex format, the Direct3D device's depth bias.

#pragma once

#include "client/Types.hpp"

#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw::gx
{
    using namespace wxl_modern_wmo::client;
    namespace off = ::wxl::offsets;

    inline CGxDevice* Device() { return *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr); }

    /// A texture bound through the device's own RsSet (null empties the stage).
    inline void Bind(EGxRenderState which, void* value)
    {
        reinterpret_cast<off::CGxDevice::RsSetFn>(off::CGxDevice::RsSet)(Device(), nullptr, which, value);
    }

    inline CGxTex* GxTex(CTexture* texture)
    {
        return texture ? reinterpret_cast<CGxTex*(__cdecl*)(CTexture*, int32_t, CStatus*)>(off::TextureGetGxTex)(texture, 0, nullptr) : nullptr;
    }

    /// D3DRS_SLOPESCALEDEPTHBIAS of the D3D device behind the client's (its own render states do not reach it): the bias
    /// grows with the triangle's depth slope, so that it stays a pixel's worth at any angle and distance. Negative: nearer.
    /// Nothing without the depth bias the client probes.
    inline void SlopeScaleDepthBias(float value)
    {
        CGxDevice* device = Device();
        if (!device || !device->m_caps.m_depthBias)
            return;
        void* d3d = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(device) + 0x397C);
        if (!d3d)
            return;
        // IDirect3DDevice9::SetRenderState, slot 57 (the client calls the same slot, 0xE4 bytes into the vtable).
        reinterpret_cast<int32_t(__stdcall*)(void*, uint32_t, uint32_t)>((*reinterpret_cast<void* const* const*>(d3d))[57])(
            d3d, 175, *reinterpret_cast<uint32_t*>(&value));
    }

    /// A virtual of the device, by its slot (the client's Gx wrappers call the same slots through g_theGxDevicePtr).
    template <class Fn>
    Fn Slot(uint32_t index)
    {
        return reinterpret_cast<Fn>((*reinterpret_cast<void* const* const*>(Device()))[index]);
    }

    /// GxShaderConstantsSet for the pixel programs: `count` rows of four floats from register `first`.
    inline void PixelConstants(uint32_t first, const float* rows, uint32_t count)
    {
        if (Device())
            Slot<void(__fastcall*)(void*, void*, int32_t, uint32_t, const float*, uint32_t)>(off::CGxDeviceD3d::vftable_slot::ShaderConstantsSet)(Device(), nullptr, GxSh_Pixel, first, rows, count);
    }

    /// The same for the vertex programs.
    inline void VertexConstants(uint32_t first, const float* rows, uint32_t count)
    {
        if (Device())
            Slot<void(__fastcall*)(void*, void*, int32_t, uint32_t, const float*, uint32_t)>(off::CGxDeviceD3d::vftable_slot::ShaderConstantsSet)(Device(), nullptr, GxSh_Vertex, first, rows, count);
    }

    /// GxBufLock: the buffer's bytes, null when it cannot be locked.
    inline uint8_t* Lock(CGxBuf* buf)
    {
        return Device() ? reinterpret_cast<uint8_t*>(Slot<char*(__fastcall*)(void*, void*, CGxBuf*)>(off::CGxDeviceD3d::vftable_slot::BufLock)(Device(), nullptr, buf)) : nullptr;
    }

    /// GxBufUnlock with the bytes written; the buffer then holds data.
    inline void Unlock(CGxBuf* buf, uint32_t size)
    {
        Slot<int32_t(__fastcall*)(void*, void*, CGxBuf*, uint32_t)>(off::CGxDeviceD3d::vftable_slot::BufUnlock)(Device(), nullptr, buf, size);
        buf->m_hasData = 1;
    }

    /// The device's vertex format for the buffer (CGxDevice::PrimVertexFormat) and its attribute mask (PrimVertexMask).
    inline void VertexFormat(CGxBuf* buf, const CGxVertexAttrib* attribs, uint32_t count)
    {
        reinterpret_cast<void(__fastcall*)(void*, void*, CGxBuf*, const CGxVertexAttrib*, uint32_t)>(off::CGxDevice::PrimVertexFormat)(
            Device(), nullptr, buf, attribs, count);
    }
    inline void VertexMask(uint32_t mask)
    {
        reinterpret_cast<void(__fastcall*)(void*, void*, uint32_t)>(off::CGxDevice::PrimVertexMask)(Device(), nullptr, mask);
    }

    /// Whether the device's colours are in the byte order of rgba rather than the client's argb.
    inline bool RgbaColors() { return Device() && Device()->m_caps.m_colorFormat == GxCF_rgba; }

    /// A texture's wrap modes: clamped or repeated on each axis (GxTexSetWrap).
    inline void Wrap(CGxTex* tex, bool clampS, bool clampT)
    {
        reinterpret_cast<void(__cdecl*)(CGxTex*, EGxTexWrapMode, EGxTexWrapMode)>(off::GxTexSetWrap)(
            tex, static_cast<EGxTexWrapMode>(!clampS), static_cast<EGxTexWrapMode>(!clampT));
    }
}
