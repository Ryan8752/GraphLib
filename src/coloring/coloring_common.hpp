#pragma once

#include <vector>

namespace graphlib {
namespace detail {

/// @brief 把非零颜色按升序重编号为 1..k，返回实际颜色数。
inline int normalizeColors(std::vector<int>& color) {
    int maxColor = 0;
    for (int c : color) {
        if (c > maxColor) {
            maxColor = c;
        }
    }
    std::vector<int> remap(static_cast<std::size_t>(maxColor + 1), 0);
    int next = 1;
    for (int& c : color) {
        if (c <= 0) {
            continue;
        }
        if (remap[static_cast<std::size_t>(c)] == 0) {
            remap[static_cast<std::size_t>(c)] = next++;
        }
        c = remap[static_cast<std::size_t>(c)];
    }
    return next - 1;
}

}  // namespace detail
}  // namespace graphlib
