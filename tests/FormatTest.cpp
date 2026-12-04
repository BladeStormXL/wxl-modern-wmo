// SPDX-License-Identifier: GPL-3.0-or-later
// The handler tables (the SDK's rows with their destinations) and the chunk walk on made-up files.

#include "Check.hpp"
#include "format/Walk.hpp"

#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_wmo::format;
    using test::Check;
    using wxl::formats::Tag;
    namespace wmo = wxl::formats::wmo;

    void Put(std::vector<uint8_t>& out, const char (&tag)[5], const std::vector<uint8_t>& data)
    {
        const uint32_t head[2] = {Tag(tag), static_cast<uint32_t>(data.size())};
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), data.begin(), data.end());
    }

    void Tables()
    {
        size_t count = 0, client = 0;
        bool lodsTheExtensions = true, ownRows = true;
        EachHandler([&](const Handler& h) {
            ++count;
            client += h.destination == Destination::Client ? 1 : 0;
            lodsTheExtensions = lodsTheExtensions && (h.kind != wmo::FileKind::Lod || h.destination == Destination::Extension);
            const wmo::ChunkInfo* row = wmo::Find(h.kind, h.scope, h.tag, h.version);
            ownRows = ownRows && row && row->recordSize == h.recordSize && row->fixedSize == h.fixedSize && std::strcmp(row->name, h.name) == 0;
        });
        Check(count == 105, "105 handlers: the SDK's rows of a root, a group and a distance group");
        Check(client == 41, "41 of them go to the client's structures");
        Check(lodsTheExtensions, "a distance group's chunks are all the extension's");
        Check(ownRows, "each handler carries its SDK row's layout and name");
        const Handler* movt = FindHandler(wmo::FileKind::Group, wmo::Scope::Mogp, Tag("MOVT"), 17);
        Check(movt && movt->destination == Destination::Client, "a group's vertices go to the client");
        const Handler* lodMovt = FindHandler(wmo::FileKind::Lod, wmo::Scope::Mogp, Tag("MOVT"), 17);
        Check(lodMovt && lodMovt->destination == Destination::Extension, "a distance group's vertices go to the extension");
        const Handler* moc2 = FindHandler(wmo::FileKind::Group, wmo::Scope::Mogp, Tag("MOC2"), 17);
        Check(moc2 && moc2->destination == Destination::Extension, "a group's layer colours are the extension's");
        const Handler* mavd = FindHandler(wmo::FileKind::Root, wmo::Scope::Top, Tag("MAVD"), 17);
        const Handler* mohd = FindHandler(wmo::FileKind::Root, wmo::Scope::Top, Tag("MOHD"), 17);
        Check(mavd && mavd->destination == Destination::Extension && mohd && mohd->destination == Destination::Client,
              "a root's ambient volumes are the extension's, its header the client's");
        Check(FindHandler(wmo::FileKind::Root, wmo::Scope::Top, Tag("MOVT"), 17) == nullptr, "vertices are not a root's chunk");
        Check(FindHandler(wmo::FileKind::Group, wmo::Scope::Top, Tag("MOVT"), 17) == nullptr, "nor a group's top chunk");
        Check(FindHandler(wmo::FileKind::Root, wmo::Scope::Top, Tag("MOHD"), 14) == nullptr, "another version has its own table");
        const Handler* moba = FindHandler(wmo::FileKind::Group, wmo::Scope::Mogp, Tag("MOBA"), 17);
        Check(moba && !wmo::LayoutProblem(*moba, 48) && wmo::LayoutProblem(*moba, 50), "records of 24 bytes: 48 fits, 50 does not");
    }

    void Walking()
    {
        std::vector<uint8_t> mogp(wmo::kMogpHeaderSize, 0);
        Put(mogp, "MOVT", std::vector<uint8_t>(36));
        Put(mogp, "MOBA", std::vector<uint8_t>(25));
        Put(mogp, "MZZZ", {1, 2});
        std::vector<uint8_t> group;
        Put(group, "MVER", {17, 0, 0, 0});
        Put(group, "MOGP", mogp);
        int top = 0, sub = 0, missing = 0, wrong = 0;
        const WalkResult r = Walk(wmo::FileKind::Group, group, [&](const Visit& v) {
            (v.scope == wmo::Scope::Top ? top : sub)++;
            missing += v.handler ? 0 : 1;
            wrong += v.problem ? 1 : 0;
        });
        Check(r.version == 17 && top == 2 && sub == 3 && !r.error, "version, top chunks and MOGP sub-chunks walked");
        Check(missing == 1 && wrong == 1, "an unknown sub-chunk has no handler; a cut record is a layout problem");
        group.resize(group.size() - 1);
        Check(Walk(wmo::FileKind::Group, group, [](const Visit&) {}).error != nullptr, "a file cut short is an error");
        std::vector<uint8_t> shortHeader;
        Put(shortHeader, "MVER", {17, 0, 0, 0});
        Put(shortHeader, "MOGP", std::vector<uint8_t>(16));
        Check(Walk(wmo::FileKind::Group, shortHeader, [](const Visit&) {}).error != nullptr, "an MOGP shorter than its header");
    }
}

int main()
{
    Tables();
    Walking();
    return test::Result();
}
