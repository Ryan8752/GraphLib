#include "graphlib/core/graph.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace graphlib {
namespace {

[[noreturn]] void throwVertexOutOfRange(int v) {
    throw std::out_of_range("Graph: vertex index out of range: " + std::to_string(v));
}

[[noreturn]] void throwEdgeOutOfRange(int edgeId) {
    throw std::out_of_range("Graph: edge index out of range: " + std::to_string(edgeId));
}

}  // namespace

Graph::Graph(int n) {
    if (n < 0) {
        throw std::invalid_argument("Graph: vertex count must be non-negative");
    }
    adj_.resize(static_cast<std::size_t>(n));
}

int Graph::addVertex() {
    adj_.emplace_back();
    return static_cast<int>(adj_.size()) - 1;
}

int Graph::addEdge(int u, int v, Weight w) {
    checkVertex(u);
    checkVertex(v);

    const int id = static_cast<int>(edges_.size());
    edges_.push_back(Edge{u, v, w});
    adj_[static_cast<std::size_t>(u)].push_back(EdgeRef{v, id});
    adj_[static_cast<std::size_t>(v)].push_back(EdgeRef{u, id});
    return id;
}

int Graph::degree(int v) const {
    checkVertex(v);
    return static_cast<int>(adj_[static_cast<std::size_t>(v)].size());
}

const std::vector<EdgeRef>& Graph::adjacent(int v) const {
    checkVertex(v);
    return adj_[static_cast<std::size_t>(v)];
}

const Edge& Graph::edge(int edgeId) const {
    checkEdge(edgeId);
    return edges_[static_cast<std::size_t>(edgeId)];
}

bool Graph::isSimple() const {
    std::set<std::pair<int, int>> seen;
    for (const Edge& e : edges_) {
        if (e.u == e.v) {
            return false;
        }
        const int lo = std::min(e.u, e.v);
        const int hi = std::max(e.u, e.v);
        if (!seen.emplace(lo, hi).second) {
            return false;
        }
    }
    return true;
}

Graph Graph::vertexInduced(const std::vector<int>& vertices) const {
    std::vector<int> newId(adj_.size(), -1);
    int nextId = 0;
    for (int v : vertices) {
        checkVertex(v);
        if (newId[static_cast<std::size_t>(v)] == -1) {
            newId[static_cast<std::size_t>(v)] = nextId++;
        }
    }

    Graph sub(nextId);
    for (const Edge& e : edges_) {
        const int nu = newId[static_cast<std::size_t>(e.u)];
        const int nv = newId[static_cast<std::size_t>(e.v)];
        if (nu != -1 && nv != -1) {
            sub.addEdge(nu, nv, e.w);
        }
    }
    return sub;
}

Graph Graph::edgeInduced(const std::vector<int>& edgeIds) const {
    std::vector<char> selected(edges_.size(), 0);
    for (int id : edgeIds) {
        checkEdge(id);
        const std::size_t index = static_cast<std::size_t>(id);
        if (selected[index] != 0) {
            throw std::invalid_argument("Graph::edgeInduced: duplicate edge id: " + std::to_string(id));
        }
        selected[index] = 1;
    }

    std::vector<char> used(adj_.size(), 0);
    for (int id : edgeIds) {
        const Edge& e = edges_[static_cast<std::size_t>(id)];
        used[static_cast<std::size_t>(e.u)] = 1;
        used[static_cast<std::size_t>(e.v)] = 1;
    }

    std::vector<int> newId(adj_.size(), -1);
    int nextId = 0;
    for (std::size_t v = 0; v < adj_.size(); ++v) {
        if (used[v] != 0) {
            newId[v] = nextId++;
        }
    }

    Graph sub(nextId);
    for (int id : edgeIds) {
        const Edge& e = edges_[static_cast<std::size_t>(id)];
        sub.addEdge(newId[static_cast<std::size_t>(e.u)], newId[static_cast<std::size_t>(e.v)], e.w);
    }
    return sub;
}

void Graph::checkVertex(int v) const {
    if (v < 0 || v >= vertexCount()) {
        throwVertexOutOfRange(v);
    }
}

void Graph::checkEdge(int edgeId) const {
    if (edgeId < 0 || edgeId >= edgeCount()) {
        throwEdgeOutOfRange(edgeId);
    }
}

}  // namespace graphlib
