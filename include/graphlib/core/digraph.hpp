#pragma once

#include <vector>

#include "graphlib/core/types.hpp"

namespace graphlib {

/// @brief 有向弧。
struct Arc {
    int from = 0;
    int to = 0;
    Weight w = 1;
};

/// @brief 出弧表中的一条记录：弧头 + 弧编号。
struct ArcRef {
    int to = 0;
    int arcId = 0;
};

/// @brief 入弧表中的一条记录：弧尾 + 弧编号。
struct InArcRef {
    int from = 0;
    int arcId = 0;
};

/// @brief 有向多重图：允许重弧与自环，0-based 顶点编号与弧编号。
///
/// 约定：
/// - addArc 返回新弧编号；弧编号在图的整个生命周期内稳定。
/// - 同时维护出弧表与入弧表；自环在两张表中各出现一次。
/// - outDegree / inDegree 把自环分别计为 1 条出弧、1 条入弧。
/// - 不提供删点/删弧；需要子图时使用 vertexInduced / arcInduced 构造新图。
/// - 图对象为值语义：拷贝/移动后两个对象状态独立。
///
/// 本类属于基础设施，不对应具体算法编号。
class Digraph {
public:
    /// @brief 构造 n 个孤立点的有向图。
    /// @param n 顶点数，必须非负。
    /// @throws std::invalid_argument n < 0。
    explicit Digraph(int n = 0);

    /// @brief 追加一个孤立点。
    /// @return 新顶点编号（原 vertexCount()）。
    int addVertex();

    /// @brief 加一条有向弧 u -> v（允许重弧与自环）。
    /// @param u 弧尾，0-based。
    /// @param v 弧头，0-based。
    /// @param w 弧权，可为负。
    /// @return 新弧编号（原 arcCount()）。
    /// @throws std::out_of_range u 或 v 越界。
    int addArc(int u, int v, Weight w = 1);

    /// @brief 顶点数。
    int vertexCount() const noexcept { return static_cast<int>(out_.size()); }

    /// @brief 弧数。
    int arcCount() const noexcept { return static_cast<int>(arcs_.size()); }

    /// @brief 出度（自环计 1）。
    /// @throws std::out_of_range v 越界。
    int outDegree(int v) const;

    /// @brief 入度（自环计 1）。
    /// @throws std::out_of_range v 越界。
    int inDegree(int v) const;

    /// @brief 顶点 v 的出弧表（按加弧顺序）。
    /// @throws std::out_of_range v 越界。
    /// @note 返回的引用在后续 addVertex/addArc 后可能失效。
    const std::vector<ArcRef>& outArcs(int v) const;

    /// @brief 顶点 v 的入弧表（按加弧顺序）。
    /// @throws std::out_of_range v 越界。
    /// @note 返回的引用在后续 addVertex/addArc 后可能失效。
    const std::vector<InArcRef>& inArcs(int v) const;

    /// @brief 按编号取弧。
    /// @throws std::out_of_range arcId 越界。
    /// @note 返回的引用在后续 addArc 后可能失效。
    const Arc& arc(int arcId) const;

    /// @brief 全部弧（按加弧顺序）。
    /// @note 返回的引用在后续 addArc 后可能失效。
    const std::vector<Arc>& arcs() const noexcept { return arcs_; }

    /// @brief 是否为简单有向图：无自环且同一方向无重弧；反向弧不影响简单性。O(m log m)。
    bool isSimple() const;

    /// @brief 点导出子图：保留给定顶点（重复项忽略，顺序按首次出现）及两端都在其中的弧。
    /// @throws std::out_of_range 任一顶点越界。
    Digraph vertexInduced(const std::vector<int>& vertices) const;

    /// @brief 弧导出子图：只保留给定弧，顶点集为这些弧的端点（按旧编号升序重排）。
    /// @param arcIds 弧编号列表，不允许重复。
    /// @throws std::out_of_range 任一弧编号越界。
    /// @throws std::invalid_argument arcIds 中有重复编号。
    Digraph arcInduced(const std::vector<int>& arcIds) const;

private:
    std::vector<Arc> arcs_;
    std::vector<std::vector<ArcRef>> out_;
    std::vector<std::vector<InArcRef>> in_;

    void checkVertex(int v) const;
    void checkArc(int arcId) const;
};

}  // namespace graphlib
