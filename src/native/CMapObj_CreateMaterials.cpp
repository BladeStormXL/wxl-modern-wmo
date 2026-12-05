// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterials, wrapped: a newer root's runtime area, shader ids and the texture ids past the second kept
// beside it before the client writes its handles there; then the client's own.


#include "client/Types.hpp"
#include "bind/RootSide.hpp"
#include "native/Natives.hpp"

#include <algorithm>
#include <cstring>

#include "wxl/offsets/CMapObj.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    decltype(&native::CMapObj_CreateMaterials) original::CMapObj_CreateMaterials =
        reinterpret_cast<decltype(&native::CMapObj_CreateMaterials)>(::wxl::offsets::CMapObj::CreateMaterials);

    namespace
    {
        /// The runtime words the client sets to its texture handles: the last two of the material.
        constexpr size_t kHandleWords = 2;
        constexpr size_t kFirstHandleWord = sizeof(SMOMaterial::m_runTimeData) / sizeof(uint32_t) - kHandleWords;
        static_assert(sizeof(bind::MaterialSide::runtime) == kHandleWords * sizeof(uint32_t));

        /// What a newer root's material holds in the words the client overwrites, kept once a root.
        void KeepMaterials(CMapObj* root)
        {
            bind::RootSide* side = bind::SideOf(root);
            if (!side || side->savedMaterials)
                return;
            const uint32_t n = std::min(side->materialCount, static_cast<uint32_t>(root->m_materialsCount));
            for (uint32_t i = 0; i < n; i++) {
                const SMOMaterial& material = root->m_materialList[i];
                bind::MaterialSide& kept = side->materials[i];
                std::memcpy(kept.runtime, &material.m_runTimeData[kFirstHandleWord], sizeof kept.runtime);
                kept.shader = material.m_shader;
                // The ids the newer shaders read past texture_2: texture_3, color_2, flags_2, then the runtime words
                // (the last two are the ones just kept).
                const uint32_t ids[bind::kExtraIds] = {material.m_texture3, material.m_color2, material.m_flags2, material.m_runTimeData[0],
                                                       material.m_runTimeData[1], kept.runtime[0], kept.runtime[1]};
                std::memcpy(kept.extra, ids, sizeof ids);
                kept.extraCount = bind::kExtraIds;
            }
            side->savedMaterials = true;
        }
    }

    // CMapObj::CreateMaterials (wxl::offsets::CMapObj::CreateMaterials, thiscall).
    void __fastcall CMapObj_CreateMaterials(CMapObj* self, void* edx)
    {
        KeepMaterials(self);
        original::CMapObj_CreateMaterials(self, edx);
    }
}
