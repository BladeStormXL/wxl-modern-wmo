// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::CreateMaterial replaced whole: a material's textures loaded the first time a group draws it, by the
// client's rules (an empty first name loads the client's placeholder, a two-texture shader without a second texture
// is made opaque). A newer root names its textures by FileDataID, has a shader the client cannot draw take its stock
// family, and loads the extra textures our programs read for the file's shader.

#include "client/Types.hpp"
#include "bind/Counts.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "draw/GreenWatch.hpp"
#include "draw/Programs.hpp"
#include "limits/Shaders.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <cstdint>

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CShaderEffect.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        /// The runtime words where the client keeps a material's two texture handles (+0x38, +0x3C).
        constexpr size_t kFirstHandle = 2, kSecondHandle = 3;

        /// The client's placeholder for a material without a first texture; known by its address once substituted.
        constexpr char kPlaceholder[] = "createcrappygreentexture.blp";
        constexpr char kNoName[] = "";

        /// MOHD's flag of a root drawn on the unified path (the stock families then include the composite).
        constexpr uint16_t kHeaderUnifiedFlag = 0x2;

        /// The texture slots a material side holds (slot 0 is the client's first texture).
        constexpr uint32_t kProgramSlots = sizeof(bind::MaterialSide::textures) / sizeof(bind::MaterialSide::textures[0]);

        uint32_t g_toldAbsent = 0, g_toldMapped = 0;

        CTexture* LoadTexture(const char* name)
        {
            return reinterpret_cast<CTexture*(__cdecl*)(const char*)>(::wxl::offsets::CMap::LoadTexture)(name);
        }

        uint32_t HandleWord(const CTexture* texture) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(texture)); }

        bool ShadersEnabled() { return *reinterpret_cast<const int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders) != 0; }

        /// The name a texture FileDataID opens under, written in `out`; null for id 0 or a file the archives lack
        /// (counted, the first ones logged). An id nothing names keeps its fallback name, counted.
        const char* TextureById(uint32_t id, char (&out)[bind::kNameSize])
        {
            if (!id)
                return nullptr;
            bind::Counts& counts = bind::GetCounts();
            if (!bind::NameOf(id, "blp", out))
                ++counts.unnamed;
            bool firstMiss = false;
            if (bind::FileThere(out, firstMiss))
                return out;
            ++counts.absentTextures;
            if (firstMiss && bind::LogFew(g_toldAbsent))
                wxl::Log::Warn("texture {} ({}) is not in the archives", out, id);
            return nullptr;
        }

        /// A name in the root's MOTX at a byte offset the material gives, unchecked (as the client reads it). The
        /// address is formed as an integer: the offset may point past the chunk.
        const char* NameInList(const CMapObj* self, uint32_t offset)
        {
            return reinterpret_cast<const char*>(reinterpret_cast<uintptr_t>(self->m_textureNameList) + offset);
        }

        /// The textures our programs read past the client's two, for a newer material whose file shader they draw:
        /// slot k from 1 to the shader's texture count, each loaded once, slot 1 only when the client did not load it.
        void LoadProgramTextures(bind::MaterialSide& kept, const SMOMaterial& material, uint32_t fileShader)
        {
            const uint32_t slots = std::min<uint32_t>(limits::RetailOf(fileShader).effect.textures, kProgramSlots);
            for (uint32_t k = 1; k < slots; ++k) {
                if (kept.textures[k] || (k == 1 && material.m_runTimeData[kSecondHandle]))
                    continue;
                uint32_t id = 0;
                if (k == 1)
                    id = material.m_texture2;
                else if (k - 2 < kept.extraCount)
                    id = kept.extra[k - 2];
                char name[bind::kNameSize];
                if (const char* found = TextureById(id, name))
                    kept.textures[k] = LoadTexture(found);
            }
        }
    }

    // CMapObj::CreateMaterial (wxl::offsets::CMapObj::CreateMaterial, thiscall): the material index read whole (all 32
    // bits of its stack slot, as the client reads it), bounded by the root's materials when the root has a side.
    void __fastcall CMapObj_CreateMaterial(CMapObj* self, void* /*edx*/, uint32_t texture)
    {
        bind::RootSide* side = bind::SideOf(self);
        if (side && static_cast<int64_t>(texture) >= self->m_materialsCount)
            return;
        SMOMaterial& material = self->m_materialList[texture];
        if (material.m_runTimeData[kFirstHandle])
            return;   // made already

        const bool kept = side && side->savedMaterials && texture < side->materialCount;
        const uint32_t fileShader = kept ? side->materials[texture].shader : material.m_shader;

        const char* first = nullptr;
        const char* second = nullptr;
        char firstName[bind::kNameSize];
        char secondName[bind::kNameSize];
        if (side && side->textureIds) {
            first = TextureById(material.m_texture1, firstName);
            second = TextureById(material.m_texture2, secondName);
            if (!first)
                first = kNoName;
            if (!second)
                second = kNoName;
            if (material.m_shader >= limits::kStockShaders) {
                const uint32_t shader = material.m_shader;
                const uint32_t family = limits::StockFamily(shader, (self->m_header->m_flags & kHeaderUnifiedFlag) != 0);
                material.m_shader = family;
                ++bind::GetCounts().shadersMapped;
                if (bind::LogFew(g_toldMapped))
                    wxl::Log::Info("{} shader {} drawn by the client's shader {}", self->m_wmoName, shader, family);
            }
        } else {
            first = NameInList(self, material.m_texture1);
            second = NameInList(self, material.m_texture2);
        }

        // The client's rules.
        if (!*first)
            first = kPlaceholder;
        if (!ShadersEnabled())
            second = kNoName;
        bool loadSecond = true;
        switch (material.m_shader) {
        case 3:
        case 5:
        case 6:
            loadSecond = *second != '\0';
            if (!loadSecond)
                material.m_shader = 4;   // two textures without a second: opaque
            break;
        case 0:
        case 1:
        case 2:
        case 4:
            loadSecond = false;
            break;
        default:
            break;   // any other id loads its second texture, even an empty name
        }

        CTexture* firstTexture = LoadTexture(first);
        material.m_runTimeData[kFirstHandle] = HandleWord(firstTexture);
        if (first == kPlaceholder)
            draw::green::Note(firstTexture);
        material.m_runTimeData[kSecondHandle] = loadSecond ? HandleWord(LoadTexture(second)) : 0;

        if (kept && side->textureIds && fileShader >= limits::kStockShaders && draw::programs::Usable(fileShader))
            LoadProgramTextures(side->materials[texture], material, fileShader);
    }
}
