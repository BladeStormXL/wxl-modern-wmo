// SPDX-License-Identifier: GPL-3.0-or-later
// A group's blended batches set aside for after its others, in their file's order; opaque and alpha-keyed ones, the
// setting off or the list full keep the client's draw in place.

#include "Check.hpp"
#include "draw/BlendOrder.hpp"

#include <vector>

namespace
{
    using namespace wxl_modern_wmo::draw::blend;
    using test::Check;

    /// The order a group's batches are drawn in, by blend mode.
    std::vector<uint32_t> Order(const std::vector<uint32_t>& modes, bool on)
    {
        std::vector<uint32_t> out;
        Later later(on);
        for (uint32_t i = 0; i < modes.size(); ++i)
            if (!later.Defer(i, modes[i]))
                out.push_back(i);
        for (uint32_t k = 0; k < later.Count(); ++k)
            out.push_back(later.At(k));
        return out;
    }
}

int main()
{
    Check(!Mixes(0) && !Mixes(1), "opaque and alpha key do not mix");
    Check(Mixes(2) && Mixes(3) && Mixes(4) && Mixes(11), "alpha, add, mod and the others past alpha key mix");

    // The neon sign of the Bilgewater headquarters, group 2: tubes (0), halo (add, 3), then the wall behind (0).
    Check(Order({0, 3, 0}, true) == std::vector<uint32_t>{0, 2, 1}, "a halo stored before its wall drawn after it");
    Check(Order({0, 3, 0}, false) == std::vector<uint32_t>{0, 1, 2}, "off: the file's order");
    Check(Order({2, 0, 3, 1, 4}, true) == std::vector<uint32_t>{1, 3, 0, 2, 4}, "blended ones keep their own order");
    Check(Order({0, 1, 0}, true) == std::vector<uint32_t>{0, 1, 2}, "nothing blended: the file's order");

    std::vector<uint32_t> many(Later::kMax + 2, 3);
    many.push_back(0);
    const std::vector<uint32_t> order = Order(many, true);
    Check(order.size() == many.size(), "every batch drawn once");
    Check(order[0] == Later::kMax && order[1] == Later::kMax + 1 && order[2] == Later::kMax + 2 && order[3] == 0,
          "past the list's room a blended batch drawn in place");
    return test::Result();
}
