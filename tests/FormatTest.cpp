// SPDX-License-Identifier: GPL-3.0-or-later
// The handler tables, file kinds and the chunk walk on made-up files.

#include "Check.hpp"
#include "format/Walk.hpp"

#include <set>
#include <tuple>
#include <vector>

namespace
{
    using namespace wxl_modern_wmo::format;
    using test::Check;
    using wxl::formats::Tag;

    void Put(std::vector<uint8_t>& out, const char (&tag)[5], const std::vector<uint8_t>& data)
    {
        const uint32_t head[2] = {Tag(tag), static_cast<uint32_t>(data.size())};
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), data.begin(), data.end());
    }

    void Tables()
    {
        std::set<std::tuple<FileKind, Scope, uint32_t, uint32_t>> keys;
        size_t count = 0, client = 0;
        bool unique = true, named = true, lodsTheExtensions = true;
        EachHandler([&](const Handler& h) {
            ++count;
            client += h.destination == Destination::Client ? 1 : 0;
            unique = keys.insert({h.kind, h.scope, h.tag, h.version}).second && unique;
            named = named && h.name && h.name[0];
            lodsTheExtensions = lodsTheExtensions && (h.kind != FileKind::Lod || h.destination == Destination::Extension);
        });
        Check(count == 105 && unique && named, "105 handlers, one per file kind, scope, chunk id and version, named");
        Check(client == 41, "41 of them go to the client's structures");
        Check(lodsTheExtensions, "a distance group's chunks are all the extension's");
        Check(Find(FileKind::Group, Scope::Mogp, Tag("MOVT"), 17) != nullptr, "a group's vertices have a handler");
        Check(Find(FileKind::Root, Scope::Top, Tag("MOVT"), 17) == nullptr, "vertices are not a root's chunk");
        Check(Find(FileKind::Group, Scope::Top, Tag("MOVT"), 17) == nullptr, "nor a group's top chunk");
        Check(Find(FileKind::Root, Scope::Top, Tag("MOHD"), 14) == nullptr, "another version has its own table");
        const Handler* moba = Find(FileKind::Group, Scope::Mogp, Tag("MOBA"), 17);
        Check(moba && !LayoutProblem(*moba, 48) && LayoutProblem(*moba, 50), "records of 24 bytes: 48 fits, 50 does not");
        const Handler* mohd = Find(FileKind::Root, Scope::Top, Tag("MOHD"), 17);
        Check(mohd && !LayoutProblem(*mohd, 64) && LayoutProblem(*mohd, 60), "a fixed 64-byte header");
    }

    void Kinds()
    {
        FileKind k;
        Check(KindOf("Stormwind.wmo", k) && k == FileKind::Root, "a plain .wmo is a root");
        Check(KindOf("stormwind_012.wmo", k) && k == FileKind::Group, "_NNN.wmo is a group");
        Check(KindOf("stormwind_012_LOD1.WMO", k) && k == FileKind::Lod, "_NNN_lodN.wmo is a distance group, any case");
        Check(KindOf("8hu_lod1.wmo", k) && k == FileKind::Root, "_lodN without a group number is a root's name");
        Check(!KindOf("stormwind.blp", k), "not a map object file");
    }

    void Walking()
    {
        std::vector<uint8_t> mogp(kGroupHeader, 0);
        Put(mogp, "MOVT", std::vector<uint8_t>(36));
        Put(mogp, "MOBA", std::vector<uint8_t>(25));
        Put(mogp, "MZZZ", {1, 2});
        std::vector<uint8_t> group;
        Put(group, "MVER", {17, 0, 0, 0});
        Put(group, "MOGP", mogp);
        int top = 0, sub = 0, missing = 0, wrong = 0;
        const WalkResult r = Walk(FileKind::Group, group, [&](const Visit& v) {
            (v.scope == Scope::Top ? top : sub)++;
            missing += v.handler ? 0 : 1;
            wrong += v.problem ? 1 : 0;
        });
        Check(r.version == 17 && top == 2 && sub == 3 && !r.error, "version, top chunks and MOGP sub-chunks walked");
        Check(missing == 1 && wrong == 1, "an unknown sub-chunk has no handler; a cut record is a layout problem");
        Check(Sniff(FileKind::Root, group) == FileKind::Group && Sniff(FileKind::Lod, group) == FileKind::Lod,
              "a group under a root's name is read as one; a named distance group stays one");
        std::vector<uint8_t> root;
        Put(root, "MVER", {17, 0, 0, 0});
        Put(root, "MOHD", std::vector<uint8_t>(64));
        Check(Sniff(FileKind::Group, root) == FileKind::Root, "a root under a group's name is read as one");
        group.resize(group.size() - 1);
        Check(Walk(FileKind::Group, group, [](const Visit&) {}).error != nullptr, "a file cut short is an error");
        std::vector<uint8_t> shortHeader;
        Put(shortHeader, "MVER", {17, 0, 0, 0});
        Put(shortHeader, "MOGP", std::vector<uint8_t>(16));
        Check(Walk(FileKind::Group, shortHeader, [](const Visit&) {}).error != nullptr, "an MOGP shorter than its header");
    }
}

int main()
{
    Tables();
    Kinds();
    Walking();
    return test::Result();
}
