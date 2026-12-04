// SPDX-License-Identifier: GPL-3.0-or-later
// What the parts of the level store share: the level table, the counters, the pacing state and the group routines.

#pragma once

#include "client/Types.hpp"
#include "lod/Store.hpp"

#include <cstdint>
#include <map>
#include <tuple>
#include <unordered_map>

namespace wxl_modern_wmo::lod::store
{
    constexpr float kVertexBufferSeconds = 5.0f, kFreeSeconds = 10.0f;
    /// An open of a level file past this many milliseconds waited (the archives are busy with the loader's reads: the
    /// open itself takes 0.2 ms of processor). The value is guessed.
    constexpr double kWaitedOpenMs = 1.0;

    using Key = std::tuple<const client::CMapObj*, uint32_t, uint32_t>;

    /// The entry of each level group and its key, for the async read's callback (Postload).
    struct ByGroup
    {
        Level* level = nullptr;
        Key key{};
    };

    /// The last minute's level file opens and frees (the line "map object LOD levels").
    struct Minute
    {
        uint64_t made = 0, again30 = 0, again60 = 0, again120 = 0, againLater = 0, freed = 0, waited = 0;
        uint64_t slowOpens = 0, backedOff = 0, evicted = 0, capped = 0, cappedUnopened = 0;
        double openMs = 0.0, slowOpenMs = 0.0;
    };

    inline std::map<Key, Level> g_levels;
    inline std::unordered_map<const client::CMapObjGroup*, ByGroup> g_byGroup;
    /// The size of the files the memory cap refused, by level: asked again, such a level is refused without its file
    /// opened again while the cap still holds (the levels no one holds would not free enough room).
    inline std::map<Key, uint32_t> g_refusedSize;
    inline Counters g_counters;
    inline bool g_toldBudget = false;
    inline uint32_t g_toldNotDrawable = 0;

    // LodOpensPerFrame: the level files opened this frame, and the minute's count of the levels that waited.
    inline uint32_t g_openedThisFrame = 0;
    inline int g_toldOpens = -1;
    // The levels freed for standing idle, by the time they went: a level made again soon after is the same file read
    // twice (the minute's line says how many and how soon).
    inline std::map<Key, uint64_t> g_freedAt;
    inline Minute g_minute;
    inline uint64_t g_minuteAt = 0;
    inline uint64_t g_backoffUntil = 0;   // GetTickCount64: no paced open before (an open waited, LodOpenBackoffMs)

    // StorePacing.cpp
    /// LodKeepSeconds: how long a level without a hold stays resident (kFreeSeconds in the tests).
    float KeepSeconds();
    /// LodOpensPerFrame as it is now (followed at once); 0: no limit.
    uint32_t OpensLimit();
    /// A level made: counted, and counted as read again when it was freed shortly before.
    void NoteMade(const Key& key);
    /// The minute's line, once a minute.
    void MinuteLine();

    // StoreGroup.cpp
    /// Starts reading the level's file (at once with `now`); false when it cannot be had.
    bool Load(Level& l, client::CMapObj* root, uint32_t index, uint32_t level, bool now);
    /// The group object back to the client's heap, its vertex buffers first.
    void FreeGroup(Level& l);
    /// The group's vertex buffers freed (they are made again at its next draw).
    void FreeVertexBuffers(client::CMapObjGroup* group);
}
