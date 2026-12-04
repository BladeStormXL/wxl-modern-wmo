// SPDX-License-Identifier: GPL-3.0-or-later
// The client's device calls of the map object draw: a texture bound through its RsSet, the Direct3D device's depth bias.

#pragma once

#include "gen/Types.gen.hpp"

#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw::gx
{
    using namespace wxl_modern_wmo::gen;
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
}
