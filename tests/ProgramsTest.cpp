// SPDX-License-Identifier: GPL-3.0-or-later
// Our map object programs: the families and the shader ids they cover, the container's form of a compiled program, the
// cache on disk, and every program of every family compiled through the SDK's helper (skipped, 77, without
// d3dcompiler_47.dll once the parts that need no compiler have passed).

#include "Check.hpp"
#include "draw/ProgramBuild.hpp"
#include "draw/ProgramCache.hpp"
#include "draw/ProgramCode.hpp"
#include "draw/ProgramFamilies.hpp"
#include "limits/Shaders.hpp"

#include <wxl/d3d9/Programs.hpp>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <vector>

namespace
{
    using namespace wxl_modern_wmo;
    using namespace wxl_modern_wmo::draw::programs;
    using test::Check;
    namespace fs = std::filesystem;

    /// The shader ids our programs draw, and the ones that keep their stock family.
    constexpr uint32_t kDrawn[] = {7, 8, 9, 11, 12, 13, 15, 17, 18, 19, 20, 21, 23};
    constexpr uint32_t kStock[] = {10, 14, 16, 22};

    void Families()
    {
        const uint32_t count = FamilyCount();
        std::set<std::string> names;
        bool unique = count > 0;
        for (uint32_t i = 0; i < count; ++i)
            unique = unique && names.insert(FamilyAt(i).name).second;
        Check(unique, "every family has its own name");

        bool covered = true;
        for (uint32_t id : kDrawn)
        {
            const limits::Retail retail = limits::RetailOf(id);
            covered = covered && retail.drawn && PixelFamily(id, false) < count && PixelFamily(id, true) < count &&
                      VertexFamily(retail.effect.kind) < count;
        }
        Check(covered, "each shader id our programs draw (7 to 9, 11 to 13, 15, 17 to 21, 23) has its pixel family, its fade variant and its vertex family");
        bool stock = true;
        for (uint32_t id : kStock)
            stock = stock && !limits::RetailOf(id).drawn && PixelFamily(id, false) == count;
        Check(stock, "the ids 10, 14, 16 and 22 have no program of ours: they keep their stock family");
        bool own = true;
        for (uint32_t id : {0u, 3u, 4u, 5u, 6u})
            own = own && PixelFamily(id, true) < count && PixelFamily(id, false) == count;
        Check(own, "the client's own shader ids 0, 3 to 6 have a cross-fade variant only");

        // The permutations: the client's 90 vertex ones repeat the light slots of the bones (18 programs a kind), the 16
        // pixel ones fold the filtering where no shadow map is read (14 programs a form).
        bool counts = true;
        for (uint32_t i = 0; i < count; ++i)
        {
            std::set<std::string> distinct;
            for (uint32_t p = 0; p < Permutations(FamilyAt(i)); ++p)
                distinct.insert(Macros(FamilyAt(i), p));
            counts = counts && distinct.size() == (FamilyAt(i).vertex ? 18u : 14u);
        }
        Check(counts, "a vertex family holds 18 distinct programs, a pixel family 14");
        Check(Macros(FamilyAt(VertexFamily(limits::Kind::Four)), 0) != Macros(FamilyAt(VertexFamily(limits::Kind::Comp)), 0) &&
                  Macros(FamilyAt(PixelFamily(23, false)), 0) != Macros(FamilyAt(PixelFamily(23, true)), 0),
              "a kind and a cross-fade variant change the macros");
    }

    void Code()
    {
        // A small ps_3_0 program: a comment, a sampler declaration (s3), a projected read, the end.
        const uint32_t words[] = {
            0xFFFF0300u,
            0x0000FFFEu | (2u << 16), 0x11111111u, 0x22222222u,
            31u | (2u << 24), 0x90000000u, 0xA0000803u,
            66u | (1u << 16) | (3u << 24), 0x80000000u, 0x90E40000u, 0xA0E40003u,
            0x0000FFFFu,
        };
        Blob blob;
        const bool done = Finish(words, sizeof words / sizeof words[0], blob);
        Check(done && Valid(blob), "a program in the container's form is whole");
        uint32_t read[16] = {};
        if (blob.code.size() <= sizeof read)
            std::memcpy(read, blob.code.data(), blob.code.size());
        Check(done && blob.code.size() == 9 * 4 && read[0] == 0xFFFF0300u && read[1] == (31u | (2u << 24)) && read[4] == (95u | (3u << 24)) &&
                  read[8] == 0x0000FFFFu,
              "the comment is dropped and the projected read made an explicit level read");
        Check(done && blob.samplers == (1u << 3), "the declared samplers are the mask");
        Blob cut;
        Check(!Finish(words, 6, cut) && !Valid(cut), "a program cut short is refused");
        uint32_t wrong[] = {0xFFFF0200u, 0x0000FFFFu};
        Check(!Finish(wrong, 2, cut), "a version other than 3.0 is refused");
    }

    void Cache()
    {
        std::error_code error;
        const fs::path folder = fs::temp_directory_path() / "wxl-modern-wmo-programs-test-cache";
        fs::remove_all(folder, error);
        Blob blob;
        blob.code.assign({0x00, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00});
        blob.samplers = 0x1F0F;
        Check(Valid(blob) && cache::Store(folder, 0x1234567890ABCDEFull, blob), "a program is kept in the cache");
        Blob back;
        Check(cache::Load(folder, 0x1234567890ABCDEFull, back) && back.code == blob.code && back.samplers == blob.samplers,
              "and read back as it was");
        Check(!cache::Load(folder, 0x1111111111111111ull, back), "another key is a miss");
        // A damaged file is a miss, and goes.
        const fs::path file = folder / "1234567890abcdef.wpc";
        Check(fs::exists(file, error), "the cache file is named by its key");
        {
            std::FILE* f = _wfopen(file.c_str(), L"r+b");
            if (f)
            {
                std::fseek(f, 30, SEEK_SET);
                std::fputc(0x55, f);
                std::fclose(f);
            }
        }
        Check(!cache::Load(folder, 0x1234567890ABCDEFull, back) && !fs::exists(file, error), "a damaged file is a miss and is deleted");
        cache::Store(folder, 1, blob);
        cache::Store(folder, 2, blob);
        Check(cache::Prune(folder, {1}) == 1 && cache::Load(folder, 1, back) && !cache::Load(folder, 2, back),
              "the files whose program is no longer wanted are pruned");
        fs::remove_all(folder, error);
    }

    /// The first cache file of a folder, damaged.
    bool Damage(const fs::path& folder)
    {
        std::error_code error;
        for (const fs::directory_entry& entry : fs::directory_iterator(folder, error))
            if (entry.path().extension() == ".wpc")
            {
                std::FILE* f = _wfopen(entry.path().c_str(), L"r+b");
                if (!f)
                    return false;
                std::fseek(f, 0, SEEK_END);
                const long size = std::ftell(f);
                std::fseek(f, size - 12, SEEK_SET);
                std::fputc(0x7F, f);
                std::fclose(f);
                return true;
            }
        return false;
    }

    void Compiled()
    {
        // A source that cannot compile fails with its reason.
        wxl::d3d9::Program broken = wxl::d3d9::CompileProgram("float4 main( : COLOR { return 0; }", "main", "ps_3_0", {}, "broken");
        Check(!broken, "a program that does not compile is refused by the helper");

        std::error_code error;
        Options options;
        options.folder = fs::temp_directory_path() / "wxl-modern-wmo-programs-test-compile";
        options.progress = false;
        fs::remove_all(options.folder, error);
        BuildStats first;
        const Library library = Build(options, &first);
        Check(first.compiler && first.failed == 0 && first.compiled == first.programs && first.cached == 0 && first.familiesReady == first.families,
              "every program of every family compiles");

        bool whole = true, vertex = true, pixels = true, fades = true;
        for (uint32_t i = 0; i < FamilyCount(); ++i)
        {
            const Family& family = FamilyAt(i);
            whole = whole && library.Ready(i) && library.blobOf[i].size() == Permutations(family);
            if (!library.Ready(i))
                continue;
            for (uint32_t p = 0; p < Permutations(family); ++p)
            {
                const Blob& blob = library.blobs[library.blobOf[i][p]];
                whole = whole && Valid(blob);
                const uint32_t version = blob.code.size() >= 4 ? *reinterpret_cast<const uint32_t*>(blob.code.data()) : 0;
                vertex = vertex && (!family.vertex || version == 0xFFFE0300u);
                pixels = pixels && (family.vertex || version == 0xFFFF0300u);
            }
            if (!family.vertex && family.fade && PixelFamily(family.form, false) < FamilyCount() && library.Ready(PixelFamily(family.form, false)))
                fades = fades && library.blobs[library.blobOf[i][0]].code != library.blobs[library.blobOf[PixelFamily(family.form, false)][0]].code;
        }
        Check(whole, "each family holds a whole shader model 3.0 program for every permutation");
        Check(vertex && pixels, "vertex families are vs_3_0, pixel families ps_3_0");
        Check(fades, "a cross-fade variant is another program than its plain form");

        // The material forms' textures: the first of every pixel program, the four layers' nine.
        const uint32_t four = PixelFamily(23, false);
        const Blob& form23 = library.blobs[library.blobOf[four][0]];
        Check((form23.samplers & 0x1F0Fu) == 0x1F0Fu && (form23.samplers & 0xF0u) == 0,
              "shader 23 declares s0 to s3 and s8 to s12, and no shadow map without a shadow permutation");
        const Blob& shadowed = library.blobs[library.blobOf[four][3]];
        Check((shadowed.samplers & 0x10u) != 0, "a shadow permutation declares a shadow map");

        // The cache: a second start reads every program back, a damaged file is compiled again.
        BuildStats second;
        const Library again = Build(options, &second);
        Check(second.compiled == 0 && second.cached == first.programs && again.blobs.size() == library.blobs.size(),
              "a second start reads every program from the cache and compiles none");
        bool same = again.blobs.size() == library.blobs.size();
        for (size_t k = 0; same && k < again.blobs.size(); ++k)
            same = again.blobs[k].code == library.blobs[k].code && again.blobs[k].samplers == library.blobs[k].samplers;
        Check(same, "the programs read back are the compiled ones");
        Check(Damage(options.folder), "a cache file is damaged");
        BuildStats third;
        Build(options, &third);
        Check(third.compiled == 1 && third.cached + 1 == first.programs && third.failed == 0, "a damaged cache file is compiled again, the others are read");
        fs::remove_all(options.folder, error);
    }
}

int main()
{
    Families();
    Code();
    Cache();
    if (test::g_failures)
        return test::Result();
    if (!wxl::d3d9::CompilerAvailable())
    {
        std::printf("no shader compiler (d3dcompiler_47.dll): skipped\n");
        return 77;
    }
    Compiled();
    return test::Result();
}
