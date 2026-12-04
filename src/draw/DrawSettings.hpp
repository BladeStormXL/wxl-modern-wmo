// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the group draw: the decal depth bias, the empty group skip, the green placeholder guard and the four-layer shader's fade colour.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoDrawSettings
{
    /// The batches of a map object group that lie on another batch's surface (a crack or stain laid a hair over a floor, two
    /// floor layers a centimetre apart, found from the group's geometry when it is first drawn: flat triangles within 2 cm of
    /// another batch's, same normal) are drawn with this constant depth bias, toward the camera, in D3D units of the 24-bit
    /// depth range (3e-7 is about 5 steps: a millimetre at 100 yards, a hair nearer). Without it they flicker, show lines or
    /// appear and vanish with the camera's slightest move (z-fighting). 0: none.
    WXL_SETTING(range(0, 0.00001), step = 0.0000001) float DecalDepthBias = 0.0000003f;
    /// And this slope-scaled bias (D3DRS_SLOPESCALEDEPTHBIAS: that many times the triangle's depth slope), which keeps the
    /// offset a pixel's worth at grazing angles where the constant one is not enough. 0: none. Needs DecalDepthBias.
    WXL_SETTING(range(0, 4), step = 0.1) float DecalSlopeBias = 1.0f;
    /// The groups whose geometry is read for such batches a frame at most (2 to 5 ms for a large group, at its first
    /// draw): a new district no longer reads sixteen in one frame. A group waiting its turn is drawn without the bias
    /// until then (a few frames: its decals may flicker that long). 2 is a guess. 0: every group at its first draw.
    /// Followed at once.
    WXL_SETTING(range(0, 64), step = 1) int DecalsPerFrame = 2;
    /// A draw of a group none of whose batches is left to draw (all drawn already this frame through another portal, or
    /// outside the view: the batch cull, the client's own test) is given back before the group's buffers, and states
    /// are set: the batch tests read the frustum alone and are made first. Off: the buffers and states set, then
    /// no batch drawn, as the client does. Nothing drawn changes. Followed at once; the line "batch cull" counts them.
    WXL_SETTING() bool SkipEmptyGroups = true;
    /// A newer material whose first texture the file leaves at 0 gets the client's green placeholder from CreateMaterial
    /// (createcrappygreentexture.blp); at each draw of the colour pass a stage still holding it for a newer material is
    /// emptied (it reads at most an environment map there, which then adds nothing), and the
    /// draw is logged once for each root and material. Off: logged only.
    WXL_SETTING() bool GreenGuard = true;
    /// The grey (0 black, 1 white) that the four-layer shader (23) fades its layers to by the second colour's alpha (MOC2):
    /// lerp(layers, grey, alpha). The value retail uses is not known; 0.5843 is the diffuse colour of the shader 23
    /// materials seen (0xFF959595), 0 would darken the layers by the alpha. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float Layer23FadeTint = 0.5843f;
};
