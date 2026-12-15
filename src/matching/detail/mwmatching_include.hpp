#pragma once

// 以系统头方式引入第三方加权带花树，避免其内部告警污染本库的 -Wall -Wextra 构建。
// MSVC 的告警抑制在包含处用 #pragma warning(push, 0) 完成。
#if defined(__GNUC__)
#pragma GCC system_header
#endif

#include "mwmatching/mwmatching.hpp"
