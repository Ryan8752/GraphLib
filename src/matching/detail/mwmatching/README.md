# Vendored: Joris van Rantwijk maximum-weight-matching (C++)

本目录是上游 C++ 实现的只读副本，供 `graphlib::BlossomMinWeightPerfectMatching` 使用。

- 上游：https://git.jorisvr.nl/joris/maximum-weight-matching
- 提交：`f652a08d438efe86af74116eb8b1fecb88493633`
- 文件：`mwmatching.hpp`、`concatenable_queue.hpp`、`priority_queue.hpp`
- 许可证：MIT（Copyright (c) 2023-2024 Joris van Rantwijk），全文见仓库根目录
  `THIRD_PARTY_NOTICES.md`。
- 约定：不要在本目录内修改算法逻辑；升级时整体替换这三个文件并更新提交号。
  对外接口与代价语义由 `include/graphlib/matching/min_weight_perfect.hpp` 中的
  `BlossomMinWeightPerfectMatching` 负责适配。
