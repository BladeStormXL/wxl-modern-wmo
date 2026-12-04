// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterial at any material index: a newer root's textures by FileDataID (absent files as the client's
// own placeholder), a shader the client has no program for drawn by its stock family's, and the textures our programs of
// that shader read past the client's.

// baseline: gen/CMapObj_CreateMaterial.gen.cpp 0x2971a11966f3bc3b

#include "draw/GreenWatch.hpp"
#include "draw/Programs.hpp"
#include "gen/Types.gen.hpp"
#include "bind/Counts.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "limits/Shaders.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CShaderEffect.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CMap_LoadTexture = reinterpret_cast<CTexture *(__cdecl*)(const char *)>(::wxl::offsets::CMap::LoadTexture);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
        }

        uint32_t g_toldAbsent = 0, g_toldShader = 0;

        /// A texture named by FileDataID, null for id 0; a name nothing gives, or a file not in the archives, is
        /// left out (counted, the first few logged).
        const char* TextureById(uint32_t id, char (&name)[bind::kNameSize])
        {
            if (!id)
                return nullptr;
            if (!bind::NameOf(id, "blp", name))
                ++bind::GetCounts().unnamed;
            bool firstMiss = false;
            if (bind::FileThere(name, firstMiss))
                return name;
            ++bind::GetCounts().absentTextures;
            if (firstMiss && bind::LogFew(g_toldAbsent))
                wxl::Log::Warn("map objects: texture {} ({}) is not in the archives", name, id);
            return nullptr;
        }
    }

    namespace
    {
        /// The textures our programs of a newer shader read past the client's: texture_2 where the client left it out
        /// (its mapped family reads none), then the ids the file names past it. A slot at FileDataID 0 is left empty.
        void LoadProgramTextures(bind::MaterialSide& kept, SMOMaterial& material, uint32_t shader);
    }

    // SMOMaterial::Textures, inlined in Wow.exe: a function of its own here.
    static CTexture ** __cdecl SMOMaterial_Textures(SMOMaterial* self)
    {
        return reinterpret_cast<CTexture**>(&self->m_runTimeData[4 - 2 * sizeof(CTexture*) / sizeof(uint32_t)]);
    }

    // The client's placeholder for a material without its first texture (CMapObj::CreateMaterial's own string).
    static const char* const kGreen = "createcrappygreentexture.blp";

    // CMapObj::CreateMaterial (wxl::offsets::CMapObj::CreateMaterial, thiscall).
    void __fastcall CMapObj_CreateMaterial(CMapObj* self, void* edx, uint8_t texture)
    {
        CMapObj_CreateMaterialAt(self, edx, texture);
    }

    // CMapObj::CreateMaterial at any material index (a newer batch's wide id).
    void __fastcall CMapObj_CreateMaterialAt(CMapObj* self, void* /* edx */, uint32_t texture)
    {
        bind::RootSide* side = bind::SideOf(self);
        if (side && texture >= static_cast<uint32_t>(self->m_materialsCount)) {
            return;
        }

        SMOMaterial& material = self->m_materialList[texture];

        if (SMOMaterial_Textures(&(material))[0]) {
            return;
        }

        const char* texture1;
        const char* texture2;
        char name1[bind::kNameSize], name2[bind::kNameSize];

        const uint32_t fileShader = side && side->savedMaterials && texture < side->materialCount ? side->materials[texture].shader
                                                                                                  : material.m_shader;

        if (side && side->textureIds) {
            texture1 = TextureById(material.m_texture1, name1);
            texture2 = TextureById(material.m_texture2, name2);
            if (!texture1) {
                texture1 = "";
            }
            if (!texture2) {
                texture2 = "";
            }
            if (material.m_shader >= limits::kStockShaders) {
                const uint32_t retail = material.m_shader;
                material.m_shader = limits::StockFamily(retail, (self->m_header->m_flags & 0x2) != 0);
                ++bind::GetCounts().shadersMapped;
                if (bind::LogFew(g_toldShader))
                    wxl::Log::Info("map objects: {} shader {} drawn by the client's shader {}",
                                   self->m_wmoName, retail, material.m_shader);
            }
        } else {
            texture1 = &self->m_textureNameList[material.m_texture1];
            texture2 = &self->m_textureNameList[material.m_texture2];
        }

        if (!*texture1) {
            texture1 = kGreen;
        }

        if (!stock::CShaderEffect_s_enableShaders) {
            texture2 = "";
        }

        switch (material.m_shader) {
            case 3:
            case 5:
            case 6:
                if (*texture2) {
                    break;
                }

                material.m_shader = 4;
                texture2 = nullptr;
                break;

            case 0:
            case 1:
            case 2:
            case 4:
                texture2 = nullptr;
                break;

            default:
                break;
        }

        SMOMaterial_Textures(&(material))[0] = stock::CMap_LoadTexture(texture1);
        if (texture1 == kGreen)   // the placeholder kept, to know it on the device (draw/GreenWatch.hpp)
            draw::green::Note(SMOMaterial_Textures(&(material))[0]);

        if (texture2) {
            SMOMaterial_Textures(&(material))[1] = stock::CMap_LoadTexture(texture2);
        } else {
            SMOMaterial_Textures(&(material))[1] = nullptr;
        }

        if (side && side->textureIds && side->savedMaterials && texture < side->materialCount && fileShader >= limits::kStockShaders)
            LoadProgramTextures(side->materials[texture], material, fileShader);
    }

    namespace
    {
        void LoadProgramTextures(bind::MaterialSide& kept, SMOMaterial& material, uint32_t shader)
        {
            if (!draw::programs::Usable(shader))
                return;
            const limits::Retail retail = limits::RetailOf(shader);
            char name[bind::kNameSize];
            for (uint32_t slot = 1; slot < retail.effect.textures && slot < 9; ++slot) {
                if (kept.textures[slot] || (slot == 1 && SMOMaterial_Textures(&(material))[1]))
                    continue;
                const uint32_t id = slot == 1 ? material.m_texture2 : slot - 2 < kept.extraCount ? kept.extra[slot - 2] : 0;
                if (const char* file = TextureById(id, name))
                    kept.textures[slot] = stock::CMap_LoadTexture(file);
            }
        }
    }
}
