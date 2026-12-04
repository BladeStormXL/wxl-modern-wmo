// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group's map lights (draw/MapLightRows.hpp): the placement into the group's space and the rows kept. No
// client code: linked by the tests.

#include "draw/MapLightRows.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace wxl_modern_wmo::draw::maplight
{
    void Point(const float* m, const float* p, float* out)
    {
        for (int j = 0; j < 3; ++j)
            out[j] = p[0] * m[j] + p[1] * m[4 + j] + p[2] * m[8 + j] + m[12 + j];
    }

    void Direction(const float* m, const float* d, float* out)
    {
        for (int j = 0; j < 3; ++j)
            out[j] = d[0] * m[j] + d[1] * m[4 + j] + d[2] * m[8 + j];
    }

    bool InvertAffine(const float* m, float* inverse)
    {
        // The 3 x 3 R (rows 0-2) inverted by its adjugate; then the row t' = -t R^-1.
        const double a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], i = m[10];
        const double det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
        if (!std::isfinite(det) || !(std::fabs(det) > 1e-12))
            return false;
        const double k = 1.0 / det;
        const double r[9] = {(e * i - f * h) * k, (c * h - b * i) * k, (b * f - c * e) * k,
                             (f * g - d * i) * k, (a * i - c * g) * k, (c * d - a * f) * k,
                             (d * h - e * g) * k, (b * g - a * h) * k, (a * e - b * d) * k};
        std::memset(inverse, 0, 16 * sizeof(float));
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                inverse[row * 4 + col] = static_cast<float>(r[row * 3 + col]);
        for (int col = 0; col < 3; ++col)
            inverse[12 + col] = static_cast<float>(-(m[12] * r[col] + m[13] * r[3 + col] + m[14] * r[6 + col]));
        inverse[15] = 1.0f;
        return true;
    }

    void PlaceBox(const float* m, const float* low, const float* high, const float* offset, float* box)
    {
        for (int a = 0; a < 3; ++a)
        {
            box[a] = INFINITY;
            box[3 + a] = -INFINITY;
        }
        for (int corner = 0; corner < 8; ++corner)
        {
            const float p[3] = {(corner & 1) ? high[0] : low[0], (corner & 2) ? high[1] : low[1], (corner & 4) ? high[2] : low[2]};
            float q[3];
            Point(m, p, q);
            for (int a = 0; a < 3; ++a)
            {
                box[a] = std::min(box[a], q[a] + offset[a]);
                box[3 + a] = std::max(box[3 + a], q[a] + offset[a]);
            }
        }
    }

    void ToModel(const float* inverse, WXL_MapLightRows& light)
    {
        float p[3];
        Point(inverse, light.position, p);
        std::memcpy(light.position, p, sizeof p);
        if (light.direction[0] != 0.0f || light.direction[1] != 0.0f || light.direction[2] != 0.0f)
        {
            float d[3];
            Direction(inverse, light.direction, d);
            std::memcpy(light.direction, d, sizeof d);
        }
    }

    bool CanKeep(const WXL_MapLightApi* table)
    {
        if (!table)
            return false;
        const size_t covered = table->structSize;
        return covered >= offsetof(WXL_MapLightApi, ColourStamp) + sizeof table->ColourStamp &&
               covered >= offsetof(WXL_MapLightApi, Generation) + sizeof table->Generation && table->Generation &&
               table->ColourStamp;
    }

    bool Keeper::Same(const Entry& entry, const float* box, const float* world)
    {
        for (int k = 0; k < 6; ++k)
            if (!(std::fabs(entry.box[k] - box[k]) <= kSameBox))
                return false;
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                if (!(std::fabs(entry.rotation[row * 3 + col] - world[row * 4 + col]) <= kSameRotation))
                    return false;
        return true;
    }

    Keeper::Entry& Keeper::Find(Placements& placements, const float* box, const float* world, bool& found)
    {
        for (Entry& entry : placements.entries)
            if (entry.filled && Same(entry, box, world))
            {
                found = true;
                return entry;
            }
        found = false;
        if (placements.entries.size() < kMaxPlacements)
        {
            ++_kept;
            return placements.entries.emplace_back();
        }
        Entry& oldest = placements.entries[placements.next];
        placements.next = (placements.next + 1) % kMaxPlacements;
        oldest = Entry{};
        return oldest;
    }

    bool Keeper::Move(const float* world, const float* camera, const WXL_MapLightRows* from, uint32_t count, WXL_MapLightRows* to)
    {
        float inverse[16];
        if (!InvertAffine(world, inverse))
            return false;
        for (uint32_t i = 0; i < count; ++i)
        {
            to[i] = from[i];
            // The rows' positions are the world's (asked with the camera at 0): less the camera's, as the transform
            // takes them.
            for (int a = 0; a < 3; ++a)
                to[i].position[a] -= camera[a];
            ToModel(inverse, to[i]);
        }
        return true;
    }

    Placed Keeper::Place(const wxl::MapLight& service, const void* group, const float* world, const float* low, const float* high,
                         const float* camera, Options options)
    {
        Placed placed;
        float box[6];
        PlaceBox(world, low, high, camera, box);
        const float origin[3] = {0.0f, 0.0f, 0.0f};

        if (!options.keep || !CanKeep(service.Table()))
        {
            const uint32_t got = std::min(service.InBox(box, origin, _scratch.data(), kMaxLights, &placed.reached), kMaxLights);
            ++_counts.asked;
            if (!got)
                return placed;
            if (!Move(world, camera, _scratch.data(), got, _scratch.data()))
            {
                ++_counts.singular;
                placed.singular = true;
                return placed;
            }
            placed.rows = _scratch.data();
            placed.count = got;
            return placed;
        }

        // Read before the question: a change during it leaves the rows stale by the next draw, never the other way.
        const uint32_t generation = service.Generation();
        const uint32_t stamp = service.ColourStamp();
        if (_kept > kMaxKept)
            Clear();
        bool found = false;
        Entry& entry = Find(_groups[group], box, world, found);
        if (found && entry.generation == generation && entry.stamp == stamp)
        {
            ++_counts.kept;
        }
        else
        {
            ++_counts.asked;
            ++(found ? _counts.askedLights : _counts.askedNew);
            const uint32_t got = std::min(service.InBox(box, origin, _scratch.data(), kMaxLights, &entry.reached), kMaxLights);
            entry.rows.assign(_scratch.begin(), _scratch.begin() + got);
            std::memcpy(entry.box, box, sizeof box);
            for (int row = 0; row < 3; ++row)
                for (int col = 0; col < 3; ++col)
                    entry.rotation[row * 3 + col] = world[row * 4 + col];
            entry.generation = generation;
            entry.stamp = stamp;
            entry.filled = true;
            entry.modelMade = false;
            entry.model.clear();
        }
        placed.reached = entry.reached;
        const uint32_t count = static_cast<uint32_t>(entry.rows.size());
        if (!count)
            return placed;

        if (options.modelRows)
        {
            if (!entry.modelMade)
            {
                entry.model.resize(count);
                if (!Move(world, camera, entry.rows.data(), count, entry.model.data()))
                {
                    ++_counts.singular;
                    placed.singular = true;
                    return placed;
                }
                entry.modelMade = true;
                ++_counts.modelMade;
            }
            else
            {
                ++_counts.modelKept;
            }
            placed.rows = entry.model.data();
        }
        else
        {
            if (!Move(world, camera, entry.rows.data(), count, _scratch.data()))
            {
                ++_counts.singular;
                placed.singular = true;
                return placed;
            }
            placed.rows = _scratch.data();
        }
        placed.count = count;
        return placed;
    }

    void Keeper::Forget(const void* group)
    {
        const auto it = _groups.find(group);
        if (it == _groups.end())
            return;
        _kept -= it->second.entries.size();
        _counts.forgotten += it->second.entries.size();
        _groups.erase(it);
    }

    void Keeper::Clear()
    {
        _groups.clear();
        _kept = 0;
    }

    Counts Keeper::TakeCounts()
    {
        const Counts counts = _counts;
        _counts = {};
        return counts;
    }
}
