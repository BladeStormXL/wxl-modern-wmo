// SPDX-License-Identifier: GPL-3.0-or-later
// The five debug draws of a group's faces, wrapped: each walks the faces at their record size (MOPY or MPY2). The
// client's step over a face record (an immediate 2) is replaced by a call to an adapter that steps by the size the
// wrap sets around the client's draw; the wraps pass on to the client's own (native::original).

#include "native/ClientPatches.hpp"
#include "native/Natives.hpp"

#include "bind/Polys.hpp"

#include "wxl/formats/WmoFormat.hpp"
#include "wxl/offsets/CMapObj.hpp"

extern "C"
{
    /// The face record size the patched draws step by: MOPY's outside the wraps.
    uint32_t WxlModernWmoFaceStride = wxl::formats::wmo::kPolySize;
}

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;
    namespace off = ::wxl::offsets;

    decltype(&native::CMapObj_RenderGroupCollidableFaces) original::CMapObj_RenderGroupCollidableFaces =
        reinterpret_cast<decltype(&native::CMapObj_RenderGroupCollidableFaces)>(off::CMapObj::RenderGroupCollidableFaces);
    decltype(&native::CMapObj_RenderGroupCollisionFaces) original::CMapObj_RenderGroupCollisionFaces =
        reinterpret_cast<decltype(&native::CMapObj_RenderGroupCollisionFaces)>(off::CMapObj::RenderGroupCollisionFaces);
    decltype(&native::CMapObj_RenderGroupDetailFaces) original::CMapObj_RenderGroupDetailFaces =
        reinterpret_cast<decltype(&native::CMapObj_RenderGroupDetailFaces)>(off::CMapObj::RenderGroupDetailFaces);
    decltype(&native::CMapObj_RenderGroupRenderFaces) original::CMapObj_RenderGroupRenderFaces =
        reinterpret_cast<decltype(&native::CMapObj_RenderGroupRenderFaces)>(off::CMapObj::RenderGroupRenderFaces);
    decltype(&native::CMapObj_RenderGroupTransFaces) original::CMapObj_RenderGroupTransFaces =
        reinterpret_cast<decltype(&native::CMapObj_RenderGroupTransFaces)>(off::CMapObj::RenderGroupTransFaces);

    namespace
    {
        /// The group's face record size for the patched step while the client draws it, the previous one after.
        class FaceStride
        {
        public:
            explicit FaceStride(const CMapObjGroup* group) : m_saved(WxlModernWmoFaceStride)
            {
                WxlModernWmoFaceStride = bind::PolySize(group);
            }
            ~FaceStride() { WxlModernWmoFaceStride = m_saved; }
            FaceStride(const FaceStride&) = delete;
            FaceStride& operator=(const FaceStride&) = delete;

        private:
            uint32_t m_saved;
        };
    }

    void __stdcall CMapObj_RenderGroupCollidableFaces(CMapObjGroup* group)
    {
        const FaceStride stride(group);
        original::CMapObj_RenderGroupCollidableFaces(group);
    }

    void __fastcall CMapObj_RenderGroupCollisionFaces(CMapObj* self, void* edx, CMapObjGroup* group, uint32_t index)
    {
        const FaceStride stride(group);
        original::CMapObj_RenderGroupCollisionFaces(self, edx, group, index);
    }

    void __fastcall CMapObj_RenderGroupDetailFaces(CMapObj* self, void* edx, CMapObjGroup* group, uint32_t index)
    {
        const FaceStride stride(group);
        original::CMapObj_RenderGroupDetailFaces(self, edx, group, index);
    }

    void __fastcall CMapObj_RenderGroupRenderFaces(CMapObj* self, void* edx, CMapObjGroup* group, uint32_t index)
    {
        const FaceStride stride(group);
        original::CMapObj_RenderGroupRenderFaces(self, edx, group, index);
    }

    void __fastcall CMapObj_RenderGroupTransFaces(CMapObj* self, void* edx, CMapObjGroup* group, uint32_t index)
    {
        const FaceStride stride(group);
        original::CMapObj_RenderGroupTransFaces(self, edx, group, index);
    }
}

namespace wxl_modern_wmo::patch
{
    namespace
    {
        // The face pointer in the frame (at +8 in RenderGroupCollidableFaces, at +0xC in the other four) stepped by the
        // record size, and the index offset by one face's three u16 indices, as the client's two instructions do. Every
        // register kept: they all hold the loop's state.
        __declspec(naked) void FaceStepAt8()
        {
            __asm {
                push eax
                mov eax, WxlModernWmoFaceStride
                add dword ptr [ebp + 8], eax
                pop eax
                add ecx, 6
                ret
            }
        }

        __declspec(naked) void FaceStepAtC()
        {
            __asm {
                push eax
                mov eax, WxlModernWmoFaceStride
                add dword ptr [ebp + 0xC], eax
                pop eax
                add ecx, 6
                ret
            }
        }

        uintptr_t At(void (*adapter)()) { return reinterpret_cast<uintptr_t>(adapter); }
    }

    std::vector<Site> FaceStepSites()
    {
        namespace off = ::wxl::offsets;
        // Each: add dword [ebp+X], 2; add ecx, 6 (two whole instructions, before the loop's compare; no branch lands
        // inside them).
        return {
            // 0x007A78A6
            CallOver("CMapObj::RenderGroupCollidableFaces: face step", off::CMapObj::RenderGroupCollidableFaces + 0x1E6,
                     {0x83, 0x45, 0x08, 0x02, 0x83, 0xC1, 0x06}, At(&FaceStepAt8)),
            // 0x007AA606
            CallOver("CMapObj::RenderGroupCollisionFaces: face step", off::CMapObj::RenderGroupCollisionFaces + 0x326,
                     {0x83, 0x45, 0x0C, 0x02, 0x83, 0xC1, 0x06}, At(&FaceStepAtC)),
            // 0x007AA9B6
            CallOver("CMapObj::RenderGroupDetailFaces: face step", off::CMapObj::RenderGroupDetailFaces + 0x326,
                     {0x83, 0x45, 0x0C, 0x02, 0x83, 0xC1, 0x06}, At(&FaceStepAtC)),
            // 0x007AAD71
            CallOver("CMapObj::RenderGroupRenderFaces: face step", off::CMapObj::RenderGroupRenderFaces + 0x331,
                     {0x83, 0x45, 0x0C, 0x02, 0x83, 0xC1, 0x06}, At(&FaceStepAtC)),
            // 0x007AB14F
            CallOver("CMapObj::RenderGroupTransFaces: face step", off::CMapObj::RenderGroupTransFaces + 0x34F,
                     {0x83, 0x45, 0x0C, 0x02, 0x83, 0xC1, 0x06}, At(&FaceStepAtC)),
        };
    }
}
