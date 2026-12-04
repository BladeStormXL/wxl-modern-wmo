// SPDX-License-Identifier: GPL-3.0-or-later
// Our map object programs, made once a family through the client's ShaderCreate, their code the bytecode compiled at start.

#include "draw/Programs.hpp"

#include "draw/Gx.hpp"
#include "draw/PassTrace.hpp"
#include "draw/ProgramFamilies.hpp"

#include "wxl/Log.hpp"
#include "wxl/game/Mem.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxShader.hpp"

#include <cstring>
#include <utility>
#include <vector>

namespace wxl_modern_wmo::draw::programs
{
    using namespace wxl_modern_wmo::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        /// One family of ours on the device: its programs once made, and whether its refusal was logged.
        struct Made
        {
            CGxShader* programs[kVertexPermutations] = {};
            bool made = false, logged = false;
        };

        Library g_library;
        std::vector<Made> g_made;
        Counters g_counters;

        /// A folder under which ShaderCreate finds no container.
        constexpr const char* kNoFolder = "\\\\wxl-modern-wmo-embedded";

        /// A program's code, as CGxShader::Load reads it from a container: its sampler mask and its bytes, in the client's
        /// own array (allocated from its heap, TSFixedArray's count and allocation); a program already filled is left.
        void Fill(CGxShader* shader, const Blob& blob)
        {
            namespace f = off::CGxShader::fields;
            auto* bytes = reinterpret_cast<uint8_t*>(shader);
            auto field = [&](size_t at) -> uint32_t& { return *reinterpret_cast<uint32_t*>(bytes + at); };
            if (field(f::m_code_m_count))
                return;
            const auto size = static_cast<uint32_t>(blob.code.size());
            void* code = ::wxl::game::mem::Alloc(size, "WmoPrograms", 0, 0);
            if (!code)
                return;
            std::memcpy(code, blob.code.data(), size);
            field(0x3C) = 0;
            field(0x40) = 0;
            field(0x44) = blob.samplers; // the low half: the sampler mask; the high half (0x46): 0
            field(f::m_code_m_data) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(code));
            field(f::m_code_m_count) = size;
            field(f::m_code_m_count - 4) = size; // m_alloc
        }

        CGxShader* Get(uint32_t index, uint32_t permutation)
        {
            CGxDevice* device = gx::Device();
            if (!device || index >= FamilyCount() || !g_library.Ready(index))
                return nullptr;
            const Family& family = FamilyAt(index);
            const uint32_t count = Permutations(family);
            if (permutation >= count)
                return nullptr;
            if (g_made.size() < FamilyCount())
                g_made.resize(FamilyCount());
            Made& made = g_made[index];
            if (!made.made) {
                const trace::Scope timed(trace::Part::kPrograms);
                made.made = true;
                // The folder names nothing on disk: ShaderCreate makes the programs and finds no container; the code is ours.
                reinterpret_cast<off::CGxDevice::ShaderCreateFn>(off::CGxDevice::ShaderCreate)(
                    device, nullptr, made.programs, family.vertex ? GxSh_Vertex : GxSh_Pixel, kNoFolder, family.name, count);
                ++g_counters.families;
                const std::vector<uint32_t>& blobs = g_library.blobOf[index];
                for (uint32_t k = 0; k < count; ++k)
                    if (made.programs[k])
                        Fill(made.programs[k], g_library.blobs[blobs[k]]);
            }
            CGxShader* program = made.programs[permutation];
            if (program && reinterpret_cast<off::CGxShader::ValidFn>(off::CGxShader::Valid)(program, nullptr))
                return program;
            if (!made.logged) {
                made.logged = true;
                ++g_counters.refused;
                wxl::Log::Warn("map object programs: {}:{} refused by the device: the material keeps the client's program", family.name,
                               permutation);
            }
            return nullptr;
        }
    }

    void Adopt(Library&& library)
    {
        g_library = std::move(library);
        g_made.clear();
        g_counters = {};
    }

    bool Active() { return g_library.Any(); }

    bool FadeReady()
    {
        bool any = false;
        for (uint32_t i = 0; i < FamilyCount(); ++i)
            if (FamilyAt(i).fade) {
                if (!g_library.Ready(i))
                    return false;
                any = true;
            }
        return any;
    }

    bool Usable(uint32_t shader)
    {
        const limits::Retail retail = limits::RetailOf(shader);
        return retail.drawn && g_library.Ready(VertexFamily(retail.effect.kind)) && g_library.Ready(PixelFamily(shader, false));
    }

    CGxShader* Vertex(limits::Kind kind, uint32_t permutation) { return Get(VertexFamily(kind), permutation); }

    CGxShader* Pixel(uint32_t shader, uint32_t permutation, bool fade) { return Get(PixelFamily(shader, fade), permutation); }

    Counters Now() { return g_counters; }

    void Forget()
    {
        g_made.clear();
        g_counters = {};
    }
}
