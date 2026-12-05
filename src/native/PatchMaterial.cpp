// SPDX-License-Identifier: GPL-3.0-or-later
// A batch's material read by its wide id in the client's classic draws: each draw's read of the material byte replaced
// by a call to an adapter, which hands the batch and the root to BatchMaterial and leaves the index where the client
// reads it next. The adapters only move registers and call BatchMaterial.

#include "native/ClientPatches.hpp"

#include "bind/Batches.hpp"
#include "client/Types.hpp"

#include "wxl/offsets/CMapObj.hpp"

extern "C"
{
    /// The material a batch draws with (bind::BatchMaterial), for the adapters (cdecl).
    uint32_t __cdecl WxlModernWmoBatchMaterial(const wxl_modern_wmo::client::SMOBatch* batch,
                                               const wxl_modern_wmo::client::CMapObj* root)
    {
        return wxl_modern_wmo::bind::BatchMaterial(*batch, root);
    }
}

namespace wxl_modern_wmo::patch
{
    namespace
    {
        // CMapObj::InteriorRender: the batch in edi, the root in ebx. The index to esi, the batch marked drawn this frame
        // (the high nibble of its flags, as the client marks it).
        __declspec(naked) void InteriorMaterial()
        {
            __asm {
                push ebx
                push edi
                call WxlModernWmoBatchMaterial
                add esp, 8
                mov esi, eax
                or byte ptr [edi + 0x16], 0xF0
                ret
            }
        }

        // CMapObj::ExteriorRender: the batch in edi, the root in its frame at -0x1C. The index to esi, the batch marked.
        __declspec(naked) void ExteriorMaterial()
        {
            __asm {
                push dword ptr [ebp - 0x1C]
                push edi
                call WxlModernWmoBatchMaterial
                add esp, 8
                mov esi, eax
                or byte ptr [edi + 0x16], 0xF0
                ret
            }
        }

        // CMapObj::RenderGroupColorTex: the batch in esi, the root in its frame at -8. The index to edi, the batch marked.
        __declspec(naked) void ColorTexMaterial()
        {
            __asm {
                push dword ptr [ebp - 8]
                push esi
                call WxlModernWmoBatchMaterial
                add esp, 8
                mov edi, eax
                or byte ptr [esi + 0x16], 0xF0
                ret
            }
        }

        // CMapObj::RenderMapObjGroupsColor: edi 0xC past the batch, the root in its frame at -8. The index to eax, the
        // root to ecx (the client marks nothing here).
        __declspec(naked) void GroupsColorMaterial()
        {
            __asm {
                push dword ptr [ebp - 8]
                lea eax, [edi - 0xC]
                push eax
                call WxlModernWmoBatchMaterial
                add esp, 8
                mov ecx, dword ptr [ebp - 8]
                ret
            }
        }

        uintptr_t At(void (*adapter)()) { return reinterpret_cast<uintptr_t>(adapter); }
    }

    std::vector<Site> BatchMaterialSites()
    {
        namespace off = ::wxl::offsets;
        // Each: the material byte read (movzx) and the instruction after it, two whole instructions no branch lands inside
        // (the loop head of RenderMapObjGroupsColor is the first byte of its site). The client then scales the index
        // (shl 6) and adds the root's material list, as it did with the byte.
        return {
            // 0x007ACAE8: movzx esi, byte [edi+0x17]; or byte [edi+0x16], 0xF0
            CallOver("CMapObj::InteriorRender: batch material", off::CMapObj::InteriorRender + 0xF8,
                     {0x0F, 0xB6, 0x77, 0x17, 0x80, 0x4F, 0x16, 0xF0}, At(&InteriorMaterial)),
            // 0x007AC768: movzx esi, byte [edi+0x17]; or byte [edi+0x16], 0xF0
            CallOver("CMapObj::ExteriorRender: batch material", off::CMapObj::ExteriorRender + 0xC8,
                     {0x0F, 0xB6, 0x77, 0x17, 0x80, 0x4F, 0x16, 0xF0}, At(&ExteriorMaterial)),
            // 0x007A9E16: movzx edi, byte [esi+0x17]; or byte [esi+0x16], 0xF0
            CallOver("CMapObj::RenderGroupColorTex: batch material", off::CMapObj::RenderGroupColorTex + 0xE6,
                     {0x0F, 0xB6, 0x7E, 0x17, 0x80, 0x4E, 0x16, 0xF0}, At(&ColorTexMaterial)),
            // 0x007ABE30, the loop head: movzx eax, byte [edi+0xB]; mov ecx, [ebp-8]
            CallOver("CMapObj::RenderMapObjGroupsColor: batch material", off::CMapObj::RenderMapObjGroupsColor + 0x370,
                     {0x0F, 0xB6, 0x47, 0x0B, 0x8B, 0x4D, 0xF8}, At(&GroupsColorMaterial)),
        };
    }
}
