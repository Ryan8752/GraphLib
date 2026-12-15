#pragma once

#include <limits>

namespace graphlib {

/// @brief 全库统一的边权类型。
using Weight = long long;

/// @brief 表示“不可达”的无穷大。取值 MAX/4，避免两次相加时溢出。
inline constexpr Weight INF = std::numeric_limits<Weight>::max() / 4;

}  // namespace graphlib
