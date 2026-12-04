// SPDX-License-Identifier: GPL-3.0-or-later
// Every chunk of every map object file of a corpus: each must have a named handler and fit its layout.

#include "format/Walk.hpp"

#include "wxl/corpus/Corpus.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace
{
    using namespace wxl_modern_wmo::format;
    namespace wmo = wxl::formats::wmo;

    constexpr size_t kKinds = static_cast<size_t>(wmo::FileKind::Count);
    constexpr int kSkipped = 77;

    struct Totals
    {
        uint64_t files = 0, bytes = 0, empty = 0, problems = 0, errors = 0;
        std::array<uint64_t, kKinds> kindFiles{}, kindBytes{}, kindMax{};
    };

    std::string Base(const std::string& path)
    {
        const size_t slash = path.find_last_of('/');
        return path.substr(slash == std::string::npos ? 0 : slash + 1);
    }

    void Read(const wxl::corpus::File& file, wmo::FileKind kind, wxl::corpus::Census& census, Totals& t)
    {
        ++t.files;
        t.bytes += file.bytes.size();
        if (file.bytes.empty())
        {
            ++t.empty;      // an archive's empty entry: no chunks to read
            return;
        }
        const std::string top = wmo::KindName(kind), inner = top + "/MOGP";
        const WalkResult r = Walk(kind, file.bytes, [&](const Visit& v) {
            const std::string& where = v.scope == wmo::Scope::Top ? top : inner;
            census.Count(where, v.chunk.tag, v.chunk.Size());
            if (v.handler)
                census.Handled(where, v.chunk.tag, v.handler->name);
            if (v.problem && t.problems++ < 10)
                std::printf("LAYOUT %s: %s\n", file.path.c_str(), v.problem);
        });
        census.EndFile();
        if (r.error && t.errors++ < 10)
            std::printf("ERROR %s: %s\n", file.path.c_str(), r.error);
        const size_t k = static_cast<size_t>(kind);
        ++t.kindFiles[k];
        t.kindBytes[k] += file.bytes.size();
        t.kindMax[k] = std::max<uint64_t>(t.kindMax[k], file.bytes.size());
    }

    void Report(const Totals& t)
    {
        std::printf("\n%llu files, %.2f GB, %llu empty\n", static_cast<unsigned long long>(t.files),
                    static_cast<double>(t.bytes) / 1e9, static_cast<unsigned long long>(t.empty));
        for (size_t k = 0; k < kKinds; ++k)
            if (t.kindFiles[k])
                std::printf("  %-5s %7llu files, average %8.1f KB, largest %8.1f KB\n", wmo::KindName(static_cast<wmo::FileKind>(k)),
                            static_cast<unsigned long long>(t.kindFiles[k]),
                            static_cast<double>(t.kindBytes[k]) / static_cast<double>(t.kindFiles[k]) / 1024.0,
                            static_cast<double>(t.kindMax[k]) / 1024.0);
    }
}

/// argv[1]: one folder, or several separated by ';'.
int main(int argc, char** argv)
{
    if (argc < 2 || !argv[1][0])
    {
        std::printf("no corpus (WXL_CORPUS_DIR, folders of .wmo files separated by ';'): skipped\n");
        return kSkipped;
    }
    wxl::corpus::Census census;
    Totals totals;
    const std::string list = argv[1];
    for (size_t at = 0; at <= list.size();)
    {
        const size_t end = std::min(list.find(';', at), list.size());
        const std::string root = list.substr(at, end - at);
        at = end + 1;
        if (root.empty())
            continue;
        const long read = wxl::corpus::Walk(
            root, [](const std::string& path) { wmo::FileKind k; return wmo::KindOf(Base(path), k); },
            [&](const wxl::corpus::File& file) {
                wmo::FileKind kind;
                wmo::KindOf(Base(file.path), kind);
                Read(file, wmo::Sniff(kind, file.bytes), census, totals);
            });
        if (read < 0)
        {
            std::printf("FAIL %s cannot be read\n", root.c_str());
            return 1;
        }
        std::printf("%s: %ld files\n", root.c_str(), read);
    }
    census.Print(stdout);
    Report(totals);
    const int unhandled = census.Unhandled(stdout);
    std::printf("\n%d chunk ids without a handler, %llu layout problems, %llu walk errors\n", unhandled,
                static_cast<unsigned long long>(totals.problems), static_cast<unsigned long long>(totals.errors));
    return unhandled || totals.problems || totals.errors ? 1 : 0;
}
