#pragma once

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace graphlib {

/// @brief 并查集：路径压缩 + 按秩合并，所有操作近似 O(alpha(n))。
///
/// 本类属于基础设施，不对应具体算法编号。
class DSU {
public:
    /// @brief 构造 n 个单点集合。
    /// @throws std::invalid_argument n < 0。
    explicit DSU(int n = 0)
        : parent_(checkedSize(n)),
          rank_(checkedSize(n), 0),
          setSize_(checkedSize(n), 1),
          components_(n) {
        for (int i = 0; i < n; ++i) {
            parent_[static_cast<std::size_t>(i)] = i;
        }
    }

    /// @brief 查找所在集合的代表元，同时做路径压缩。
    /// @throws std::out_of_range x 越界。
    int find(int x) {
        checkElement(x);
        int root = x;
        while (parent_[static_cast<std::size_t>(root)] != root) {
            root = parent_[static_cast<std::size_t>(root)];
        }
        while (parent_[static_cast<std::size_t>(x)] != x) {
            const int next = parent_[static_cast<std::size_t>(x)];
            parent_[static_cast<std::size_t>(x)] = root;
            x = next;
        }
        return root;
    }

    /// @brief 合并 a、b 所在集合。
    /// @return true 表示原本不在同一集合、本次发生合并；false 表示已同属一个集合。
    /// @throws std::out_of_range a 或 b 越界。
    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) {
            return false;
        }
        if (rank_[static_cast<std::size_t>(ra)] < rank_[static_cast<std::size_t>(rb)]) {
            std::swap(ra, rb);
        }
        parent_[static_cast<std::size_t>(rb)] = ra;
        setSize_[static_cast<std::size_t>(ra)] += setSize_[static_cast<std::size_t>(rb)];
        if (rank_[static_cast<std::size_t>(ra)] == rank_[static_cast<std::size_t>(rb)]) {
            ++rank_[static_cast<std::size_t>(ra)];
        }
        --components_;
        return true;
    }

    /// @brief 判断 a、b 是否同属一个集合。
    /// @throws std::out_of_range a 或 b 越界。
    bool same(int a, int b) { return find(a) == find(b); }

    /// @brief 所在集合的大小。
    /// @throws std::out_of_range x 越界。
    int componentSize(int x) { return setSize_[static_cast<std::size_t>(find(x))]; }

    /// @brief 当前集合个数。
    int componentCount() const noexcept { return components_; }

    /// @brief 元素总数。
    int size() const noexcept { return static_cast<int>(parent_.size()); }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
    std::vector<int> setSize_;
    int components_ = 0;

    static std::size_t checkedSize(int n) {
        if (n < 0) {
            throw std::invalid_argument("DSU: element count must be non-negative");
        }
        return static_cast<std::size_t>(n);
    }

    void checkElement(int x) const {
        if (x < 0 || x >= size()) {
            throw std::out_of_range("DSU: element index out of range: " + std::to_string(x));
        }
    }
};

}  // namespace graphlib
