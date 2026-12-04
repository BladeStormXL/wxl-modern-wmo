// SPDX-License-Identifier: GPL-3.0-or-later
// The environment of the level store.

#include "lod/Environment.hpp"

namespace wxl_modern_wmo::lod
{
    namespace
    {
        Environment* g_environment = nullptr;
    }

    void SetEnvironment(Environment* environment) { g_environment = environment; }

    Environment* GetEnvironment() { return g_environment; }
}
