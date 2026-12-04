// SPDX-License-Identifier: GPL-3.0-or-later
// A group's batches drawn into a shadow map: consecutive batches that cut no texel and follow each other in the index
// buffer drawn as one. Depth only: the order and the texture do not change what such a batch writes.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// One batch as the shadow pass draws it.
    struct ShadowBatch
    {
        uint32_t start;     ///< first index
        uint32_t count;     ///< indices
        uint16_t minVertex;
        uint16_t maxVertex;
        bool     cuts;      ///< alpha-tested (blend mode 1): its texture cuts texels, it is drawn alone
    };

    /// Batches drawn together, the first one's state (its texture) bound.
    struct ShadowRun
    {
        uint32_t first;     ///< the first batch's index in the group
        uint32_t batches;   ///< how many
        uint32_t start;
        uint32_t count;
        uint16_t minVertex;
        uint16_t maxVertex;
        bool     cuts;
    };

    /// What Add did with a batch.
    enum class Step
    {
        Joined,  ///< added to the run under way
        Started, ///< began a run, none was under way
        Closed,  ///< began a run, and the one under way is in `done`, to draw
    };

    /// Gathers runs batch by batch; Finish gives the last one.
    class ShadowRuns
    {
    public:
        /// merge false: each batch a run of its own, as the client draws them.
        explicit ShadowRuns(bool merge) : m_merge(merge) {}

        Step Add(uint32_t index, const ShadowBatch& b, ShadowRun& done)
        {
            if (m_open && m_merge && !b.cuts && !m_run.cuts && b.start == m_run.start + m_run.count)
            {
                m_run.count += b.count;
                ++m_run.batches;
                if (b.minVertex < m_run.minVertex) m_run.minVertex = b.minVertex;
                if (b.maxVertex > m_run.maxVertex) m_run.maxVertex = b.maxVertex;
                return Step::Joined;
            }
            const bool closed = m_open;
            if (closed) done = m_run;
            m_run  = { index, 1, b.start, b.count, b.minVertex, b.maxVertex, b.cuts };
            m_open = true;
            return closed ? Step::Closed : Step::Started;
        }

        bool Finish(ShadowRun& done)
        {
            if (!m_open) return false;
            done   = m_run;
            m_open = false;
            return true;
        }

    private:
        ShadowRun m_run{};
        bool      m_open = false;
        bool      m_merge;
    };
}
