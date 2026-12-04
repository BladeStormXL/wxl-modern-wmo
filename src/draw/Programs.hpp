// SPDX-License-Identifier: GPL-3.0-or-later
// Our map object programs on the device: made through the client's ShaderCreate once a family, their code the bytecode
// compiled at start (draw/ProgramBuild.hpp), in the client's permutations.

#pragma once

#include "draw/ProgramBuild.hpp"
#include "client/Types.hpp"
#include "limits/Shaders.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw::programs
{
    /// The programs compiled at start, kept for the device to make its shaders from (replacing any before).
    void Adopt(Library&& library);

    /// Whether any family is ready: our programs can draw something.
    bool Active();

    /// Whether every cross-fade variant of the pixel programs is ready: a level cross-fade can be dithered.
    bool FadeReady();

    /// Whether the shader id's programs are ready: its vertex kind and its pixel family.
    bool Usable(uint32_t shader);

    /// Our vertex program of a kind, or our pixel program of a shader id, at the client's permutation; null when it
    /// cannot be had (its family not made, or refused by the device: logged once a family).
    client::CGxShader* Vertex(limits::Kind kind, uint32_t permutation);
    /// `fade`: the variant that tests the level cross-fade's row (c14), for the draws of a cross-fade; the plain one carries none of it.
    client::CGxShader* Pixel(uint32_t shader, uint32_t permutation, bool fade = false);

    /// Families made on the device and refused by it so far (the log and the tests).
    struct Counters
    {
        uint32_t families = 0, refused = 0;
    };
    Counters Now();

    /// Every family made again at next need (the tests' device stand-ins change between runs). The tests' alone: in game
    /// the device is made once (GxDevDestroy 0x00682B80 runs only at the exit, DestroyGlobal, and in ConsoleDeviceInitialize
    /// before the first frame); its Reset releases only their Direct3D objects (CGxDeviceD3d::IReleaseD3dShaders 0x006A5E40:
    /// each CGxShader stays in the device's list with its code, made again at its next bind).
    void Forget();
}
