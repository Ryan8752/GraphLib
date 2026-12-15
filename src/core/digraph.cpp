#include "graphlib/core/digraph.hpp"

#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace graphlib {
namespace {

[[noreturn]] void throwVertexOutOfRange(int v) {
    throw std::out_of_range("Digraph: vertex index out of range: " + std::to_string(v));
}

[[noreturn]] void throwArcOutOfRange(int arcId) {
    throw std::out_of_range("Digraph: arc index out of range: " + std::to_string(arcId));
}

}  // namespace

Digraph::Digraph(int n) {
    if (n < 0) {
        throw std::invalid_argument("Digraph: vertex count must be non-negative");
    }
    out_.resize(static_cast<std::size_t>(n));
    in_.resize(static_cast<std::size_t>(n));
}

int Digraph::addVertex() {
    out_.emplace_back();
    in_.emplace_back();
    return static_cast<int>(out_.size()) - 1;
}

int Digraph::addArc(int u, int v, Weight w) {
    checkVertex(u);
    checkVertex(v);

    const int id = static_cast<int>(arcs_.size());
    arcs_.push_back(Arc{u, v, w});
    out_[static_cast<std::size_t>(u)].push_back(ArcRef{v, id});
    in_[static_cast<std::size_t>(v)].push_back(InArcRef{u, id});
    return id;
}

int Digraph::outDegree(int v) const {
    checkVertex(v);
    return static_cast<int>(out_[static_cast<std::size_t>(v)].size());
}

int Digraph::inDegree(int v) const {
    checkVertex(v);
    return static_cast<int>(in_[static_cast<std::size_t>(v)].size());
}

const std::vector<ArcRef>& Digraph::outArcs(int v) const {
    checkVertex(v);
    return out_[static_cast<std::size_t>(v)];
}

const std::vector<InArcRef>& Digraph::inArcs(int v) const {
    checkVertex(v);
    return in_[static_cast<std::size_t>(v)];
}

const Arc& Digraph::arc(int arcId) const {
    checkArc(arcId);
    return arcs_[static_cast<std::size_t>(arcId)];
}

bool Digraph::isSimple() const {
    std::set<std::pair<int, int>> seen;
    for (const Arc& a : arcs_) {
        if (a.from == a.to) {
            return false;
        }
        if (!seen.emplace(a.from, a.to).second) {
            return false;
        }
    }
    return true;
}

Digraph Digraph::vertexInduced(const std::vector<int>& vertices) const {
    std::vector<int> newId(out_.size(), -1);
    int nextId = 0;
    for (int v : vertices) {
        checkVertex(v);
        if (newId[static_cast<std::size_t>(v)] == -1) {
            newId[static_cast<std::size_t>(v)] = nextId++;
        }
    }

    Digraph sub(nextId);
    for (const Arc& a : arcs_) {
        const int nu = newId[static_cast<std::size_t>(a.from)];
        const int nv = newId[static_cast<std::size_t>(a.to)];
        if (nu != -1 && nv != -1) {
            sub.addArc(nu, nv, a.w);
        }
    }
    return sub;
}

Digraph Digraph::arcInduced(const std::vector<int>& arcIds) const {
    std::vector<char> selected(arcs_.size(), 0);
    for (int id : arcIds) {
        checkArc(id);
        const std::size_t index = static_cast<std::size_t>(id);
        if (selected[index] != 0) {
            throw std::invalid_argument("Digraph::arcInduced: duplicate arc id: " + std::to_string(id));
        }
        selected[index] = 1;
    }

    std::vector<char> used(out_.size(), 0);
    for (int id : arcIds) {
        const Arc& a = arcs_[static_cast<std::size_t>(id)];
        used[static_cast<std::size_t>(a.from)] = 1;
        used[static_cast<std::size_t>(a.to)] = 1;
    }

    std::vector<int> newId(out_.size(), -1);
    int nextId = 0;
    for (std::size_t v = 0; v < out_.size(); ++v) {
        if (used[v] != 0) {
            newId[v] = nextId++;
        }
    }

    Digraph sub(nextId);
    for (int id : arcIds) {
        const Arc& a = arcs_[static_cast<std::size_t>(id)];
        sub.addArc(newId[static_cast<std::size_t>(a.from)], newId[static_cast<std::size_t>(a.to)], a.w);
    }
    return sub;
}

void Digraph::checkVertex(int v) const {
    if (v < 0 || v >= vertexCount()) {
        throwVertexOutOfRange(v);
    }
}

void Digraph::checkArc(int arcId) const {
    if (arcId < 0 || arcId >= arcCount()) {
        throwArcOutOfRange(arcId);
    }
}

}  // namespace graphlib
