// SPDX-License-Identifier: GPL-3.0-or-later
// The shadow pass's runs: batches that cut no texel and follow each other in the index buffer drawn as one; an
// alpha-tested batch, a gap or the merge off keeps the client's draw a batch.

#include "Check.hpp"
#include "draw/ShadowMerge.hpp"

#include <vector>

namespace
{
    using namespace wxl_modern_wmo::draw;
    using test::Check;

    std::vector<ShadowRun> Runs(const std::vector<ShadowBatch>& batches, bool merge)
    {
        std::vector<ShadowRun> out;
        ShadowRuns runs(merge);
        ShadowRun  done{};
        for (uint32_t i = 0; i < batches.size(); ++i)
            if (runs.Add(i, batches[i], done) == Step::Closed) out.push_back(done);
        if (runs.Finish(done)) out.push_back(done);
        return out;
    }

    ShadowBatch Opaque(uint32_t start, uint32_t count, uint16_t lo, uint16_t hi) { return { start, count, lo, hi, false }; }
    ShadowBatch Cut(uint32_t start, uint32_t count, uint16_t lo, uint16_t hi) { return { start, count, lo, hi, true }; }

    uint32_t Indices(const std::vector<ShadowRun>& runs)
    {
        uint32_t n = 0;
        for (const ShadowRun& r : runs) n += r.count;
        return n;
    }
}

int main()
{
    {
        const auto r = Runs({ Opaque(0, 30, 0, 20), Opaque(30, 60, 15, 50), Opaque(90, 12, 4, 60) }, true);
        Check(r.size() == 1 && r[0].first == 0 && r[0].batches == 3, "three batches that follow each other: one draw");
        Check(r.size() == 1 && r[0].start == 0 && r[0].count == 102 && r[0].minVertex == 0 && r[0].maxVertex == 60 && !r[0].cuts,
              "its range covers theirs and nothing more");
    }
    {
        const auto r = Runs({ Opaque(0, 30, 0, 20), Cut(30, 30, 20, 40), Opaque(60, 30, 40, 60) }, true);
        Check(r.size() == 3 && r[1].cuts && r[1].batches == 1 && r[1].start == 30,
              "an alpha-tested batch between two drawn alone, its texture's cut kept; the others not joined across it");
    }
    {
        const auto r = Runs({ Cut(0, 30, 0, 20), Cut(30, 30, 20, 40) }, true);
        Check(r.size() == 2, "two alpha-tested batches never joined (each its own texture)");
    }
    {
        const auto r = Runs({ Opaque(0, 30, 0, 20), Opaque(36, 30, 20, 40) }, true);
        Check(r.size() == 2 && Indices(r) == 60, "a gap in the index buffer (a batch left out, or another order) splits");
    }
    {
        const auto r = Runs({ Opaque(30, 30, 0, 20), Opaque(0, 30, 20, 40) }, true);
        Check(r.size() == 2, "batches out of index order are not joined");
    }
    {
        const std::vector<ShadowBatch> group = { Opaque(0, 30, 0, 20), Opaque(30, 30, 20, 40), Cut(60, 6, 40, 44),
                                                 Opaque(66, 9, 44, 50), Opaque(75, 3, 50, 52) };
        const auto merged = Runs(group, true);
        const auto stock  = Runs(group, false);
        Check(stock.size() == 5 && merged.size() == 3, "off: a draw a batch, as the client; on: 3 draws for 5");
        Check(Indices(stock) == Indices(merged) && Indices(merged) == 78, "the same indices drawn either way");
        Check(merged[0].batches + merged[1].batches + merged[2].batches == 5, "every batch in one run");
    }
    Check(Runs({}, true).empty(), "a group with no batch drawn: no draw");
    return test::Result();
}
