// SPDX-License-Identifier: GPL-3.0-or-later
// A map object level's baked textures whose size is not a power of two (newer files: 1792 x 1792, 1536 x 1280,
// 1024 x 768...) made by the device. GxTexCreate (Wow.exe 0x00681D90) refuses a 2D texture of such a size; the BLP's
// load then fails (PumpBlpTextureAsync, "allocating texture failed") and TextureCreate gives the client's solid
// placeholder (FillInSolidTexture, "SolidTexture", flat green): the level is drawn green. Direct3D 9 devices of today
// make such textures with their mips. LevelTexturesNonPow2: a 2D texture named as a map object level's
// (world\wmo\..._lodN.blp, _lodN_l.blp) is made without the power-of-two test, every other test of the client kept. The
// name is known in TextureAllocGxTex (Wow.exe 0x004B6760), which reaches GxTexCreate with an empty one: the texture it is
// making is marked there.

#pragma once

namespace wxl_modern_wmo::draw::nonpow2
{
    /// The hook on GxTexCreate (on: the level textures let through); false when it cannot be put.
    bool Install(bool on);

    /// A frame passed: the minute's count logged.
    void Frame();
}
