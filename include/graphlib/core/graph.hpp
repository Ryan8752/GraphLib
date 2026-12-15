#pragma once

#include <vector>

#include "graphlib/core/types.hpp"

namespace graphlib {

/// @brief 无向边。端点按 addEdge(u, v, w) 传入的顺序保存（不做大小交换）。
struct Edge {
    int u = 0;
    int v = 0;
    Weight w = 1;
};

/// @brief 邻接表中的一条关联边记录：邻居顶点 + 边编号。
struct EdgeRef {
    int to = 0;
    int edgeId = 0;
};

/// @brief 无向多重图：允许重边与自环，0-based 顶点编号与边编号。
///
/// 约定：
/// - 顶点编号 [0, vertexCount())，边编号 [0, edgeCount())，均由本类分配。
/// - addEdge 返回新边的编号；边编号在图的整个生命周期内稳定。
/// - 自环在邻接表中出现两次，因此 degree(v) 把自环计为 2 度。
/// - 不提供删点/删边；需要子图时使用 vertexInduced / edgeInduced 构造新图。
/// - 图对象为值语义：拷贝/移动后两个对象状态独立。
///
/// 本类属于基础设施，不对应具体算法编号。
class Graph {
public:
    /// @brief 构造 n 个孤立点的图。
    /// @param n 顶点数，必须非负。
    /// @throws std::invalid_argument n < 0。
    explicit Graph(int n = 0);

    /// @brief 追加一个孤立点。
    /// @return 新顶点编号（原 vertexCount()）。
    int addVertex();

    /// @brief 加一条无向边（允许重边与自环）。
    /// @param u 端点，0-based。
    /// @param v 端点，0-based。
    /// @param w 边权，可为负；无权算法可忽略。
    /// @return 新边编号（原 edgeCount()）。
    /// @throws std::out_of_range u 或 v 越界。
    int addEdge(int u, int v, Weight w = 1);

    /// @brief 顶点数。
    int vertexCount() const noexcept { return static_cast<int>(adj_.size()); }

    /// @brief 边数。
    int edgeCount() const noexcept { return static_cast<int>(edges_.size()); }

    /// @brief 顶点度数；自环贡献 2。
    /// @throws std::out_of_range v 越界。
    int degree(int v) const;

    /// @brief 顶点 v 的邻接表（按加边顺序；自环出现两次）。
    /// @throws std::out_of_range v 越界。
    /// @note 返回的引用在后续 addVertex/addEdge 后可能失效。
    const std::vector<EdgeRef>& adjacent(int v) const;

    /// @brief 按编号取边。
    /// @throws std::out_of_range edgeId 越界。
    /// @note 返回的引用在后续 addEdge 后可能失效。
    const Edge& edge(int edgeId) const;

    /// @brief 全部边（按加边顺序）。
    /// @note 返回的引用在后续 addEdge 后可能失效。
    const std::vector<Edge>& edges() const noexcept { return edges_; }

    /// @brief 是否为简单图：无自环且无重边。O(m log m)。
    bool isSimple() const;

    /// @brief 点导出子图：保留给定顶点（重复项忽略，顺序按首次出现）及两端都在其中的边。
    /// @param vertices 顶点编号列表，可含重复。
    /// @return 新图；新编号按 vertices 中首次出现顺序重排。
    /// @throws std::out_of_range 任一顶点越界。
    Graph vertexInduced(const std::vector<int>& vertices) const;

    /// @brief 边导出子图：只保留给定边，顶点集为这些边的端点（按旧编号升序重排）。
    /// @param edgeIds 边编号列表，不允许重复。
    /// @return 新图；边顺序与 edgeIds 一致。
    /// @throws std::out_of_range 任一边编号越界。
    /// @throws std::invalid_argument edgeIds 中有重复编号。
    Graph edgeInduced(const std::vector<int>& edgeIds) const;

private:
    std::vector<Edge> edges_;
    std::vector<std::vector<EdgeRef>> adj_;

    void checkVertex(int v) const;
    void checkEdge(int edgeId) const;
};

}  // namespace graphlib
