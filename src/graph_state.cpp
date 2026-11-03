#include "optianon.h"
#include <teexgraph/Graph.h>

#include <algorithm>
#include <cassert>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace optianon {

// This is overkill for now, but we may want to revisit custom hashing for
// substantially larger graphs.
// StateKey mixStateKey(StateKey value) {
//     value ^= value >> 30U;
//     value *= 0xbf58476d1ce4e5b9ULL;
//     value ^= value >> 27U;
//     value *= 0x94d049bb133111ebULL;
//     return value ^ (value >> 31U);
// }

StateKey GraphState::packState(int degree, int triangles) {
    return (static_cast<StateKey>(static_cast<std::uint32_t>(degree)) << 32U)
         | static_cast<std::uint32_t>(triangles);
}

std::pair<NodeLabel, NodeLabel> GraphState::edgeLabels(EdgeId edge_id) const {
    const Edge value = edges_[edge_id];
    NodeLabel u = node_labels_[value.u];
    NodeLabel v = node_labels_[value.v];
    if (u > v) {
        std::swap(u, v);
    }
    return {u, v};
}

bool GraphState::isDeleted(EdgeId edge_id) const {
    return deleted_[edge_id];
}

EgoState GraphState::egoState(NodeId node) const {
    return {degree_[node], triangles_[node]};
}

int GraphState::classSize(NodeId node) const {
    return classCount(node_state_[node]);
}

bool GraphState::isUnique(NodeId node) const {
    return atRisk(classSize(node)) > 0;
}

int GraphState::uniqueness() const {
    return unique_nodes_;
}

int GraphState::classCount(StateKey state_key) const {
    const auto found = class_counts_.find(state_key);
    return found == class_counts_.end() ? 0 : found->second;
}

void GraphState::collectCommonNeighbors(NodeId u, NodeId v) {
    // The adjacency order is fixed after construction. Unlike a static graph
    // intersection, this query must skip edges deleted by the search.
    common_buffer_.clear();
    const auto &left = adjacency_[u];
    const auto &right = adjacency_[v];
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < left.size() && j < right.size()) {
        if (left[i].node < right[j].node) {
            ++i;
        } else if (right[j].node < left[i].node) {
            ++j;
        } else {
            if (!isDeleted(left[i].edge)
                && !isDeleted(right[j].edge)) {
                common_buffer_.push_back(left[i].node);
            }
            ++i;
            ++j;
        }
    }
}

void GraphState::collectLiveIncidentEdges(
        NodeId node,
        std::vector<EdgeId> &output) const {
    output.clear();
    for (const Neighbor &neighbor : adjacency_[node]) {
        if (!isDeleted(neighbor.edge)) {
            output.push_back(neighbor.edge);
        }
    }
}

void GraphState::collectLiveTriangleEdges(
        NodeId node,
        std::vector<EdgeId> &output) const {
    output.clear();
    const auto &center = adjacency_[node];
    const auto live = [&](NodeId other) {
        const auto found = std::lower_bound(
            center.begin(), center.end(), other,
            [](const Neighbor &entry, NodeId value) { return entry.node < value; });
        return found != center.end() && found->node == other && !isDeleted(found->edge);
    };
    for (const Neighbor &left : center) {
        if (isDeleted(left.edge)) {
            continue;
        }
        for (const Neighbor &right : adjacency_[left.node]) {
            if (right.node > left.node && !isDeleted(right.edge) && live(right.node)) {
                output.push_back(right.edge);
            }
        }
    }
}

void GraphState::rebuildEgoStates() {
    degree_.assign(node_count_, 0);
    triangles_.assign(node_count_, 0);
    node_state_.assign(node_count_, 0);

    for (NodeId node = 0; node < node_count_; ++node) {
        for (const Neighbor &neighbor : adjacency_[node]) {
            degree_[node] += isDeleted(neighbor.edge) ? 0 : 1;
        }
    }

    for (EdgeId edge_id = 0; edge_id < edgeCount(); ++edge_id) {
        if (isDeleted(edge_id)) {
            continue;
        }
        const Edge candidate = edges_[edge_id];
        collectCommonNeighbors(candidate.u, candidate.v);
        const int common = static_cast<int>(common_buffer_.size());
        triangles_[candidate.u] += common;
        triangles_[candidate.v] += common;
    }
    for (NodeId node = 0; node < node_count_; ++node) {
        triangles_[node] /= 2;
        node_state_[node] = packState(degree_[node], triangles_[node]);
    }
}

void GraphState::rebuildClasses() {
    class_counts_.clear();
    class_counts_.reserve(static_cast<std::size_t>(node_count_));
    unique_nodes_ = 0;

    for (NodeId node = 0; node < node_count_; ++node) {
        ++class_counts_[node_state_[node]];
    }
    for (const auto &entry : class_counts_) {
        unique_nodes_ += atRisk(entry.second);
    }
}

GraphState::GraphState(const teexgraph::Graph &G) {
    if (!G.isUndirected()) {
        throw std::invalid_argument("GraphState requires an undirected graph");
    }
    node_count_ = G.nodes(teexgraph::Scope::FULL);
    node_labels_.resize(node_count_);
    for (NodeId u = 0; u < node_count_; ++u) {
        node_labels_[u] = G.revMapNode(u);
    }

    std::vector<Edge> input_edges;
    for (NodeId u = 0; u < node_count_; ++u) {
        for (int v : G.neighbors(u)) {
            if (u < v) {
                input_edges.push_back({u, v});
            }
        }
    }
    edges_ = std::move(input_edges);

    std::sort(
        edges_.begin(),
        edges_.end(),
        [](const Edge &left, const Edge &right) {
            return left.u < right.u || (left.u == right.u && left.v < right.v);
        });
    edges_.erase(
        std::unique(
            edges_.begin(),
            edges_.end(),
            [](const Edge &left, const Edge &right) {
                return left.u == right.u && left.v == right.v;
            }),
        edges_.end());

    adjacency_.resize(node_count_);
    for (EdgeId edge_id = 0; edge_id < edgeCount(); ++edge_id) {
        const Edge edge = edges_[edge_id];
        adjacency_[edge.u].push_back({edge.v, edge_id});
        adjacency_[edge.v].push_back({edge.u, edge_id});
    }
    for (auto &neighbors : adjacency_) {
        std::sort(
            neighbors.begin(),
            neighbors.end(),
            [](const GraphState::Neighbor &left, const GraphState::Neighbor &right) {
                return left.node < right.node;
            });
    }
    deleted_.assign(edges_.size(), false);
    rebuildEgoStates();
    rebuildClasses();
    common_buffer_.reserve(64);
    state_updates_.reserve(128);
}

GraphState loadGraph(const std::string &filename) {
    teexgraph::Graph G;
    if (!G.loadUndirected(filename)) {
        throw std::runtime_error("failed to load graph via teexgraph: " + filename);
    }
    return GraphState(G);
}

DeletionPreview previewDeletion(GraphState &graph,
                                EdgeId edge_id,
                                std::vector<StateKey> *dependencies) {
    const Edge candidate = graph.edges_[edge_id];
    graph.collectCommonNeighbors(candidate.u, candidate.v);
    const int common_neighbors = static_cast<int>(graph.common_buffer_.size());

    DeletionPreview preview;
    preview.touched_unique_nodes = (graph.isUnique(candidate.u) ? 1 : 0)
                                 + (graph.isUnique(candidate.v) ? 1 : 0);
    for (NodeId node : graph.common_buffer_) {
        preview.touched_unique_nodes += graph.isUnique(node) ? 1 : 0;
    }

    graph.state_updates_.clear();
    if (dependencies != nullptr) {
        dependencies->clear();
    }
    const auto add = [&](NodeId node, int degree, int triangles) {
        const StateKey old_state = graph.node_state_[node];
        const StateKey new_state = GraphState::packState(degree, triangles);
        if (old_state != new_state) {
            graph.state_updates_.push_back({old_state, -1});
            graph.state_updates_.push_back({new_state, 1});
        }
    };

    add(candidate.u,
        graph.degree_[candidate.u] - 1,
        graph.triangles_[candidate.u] - common_neighbors);
    add(candidate.v,
        graph.degree_[candidate.v] - 1,
        graph.triangles_[candidate.v] - common_neighbors);
    for (NodeId node : graph.common_buffer_) {
        add(node, graph.degree_[node], graph.triangles_[node] - 1);
    }

    std::sort(graph.state_updates_.begin(), graph.state_updates_.end());
    for (std::size_t index = 0; index < graph.state_updates_.size();) {
        const StateKey key = graph.state_updates_[index].first;
        if (dependencies != nullptr) {
            dependencies->push_back(key);
        }
        int change = 0;
        while (index < graph.state_updates_.size()
               && graph.state_updates_[index].first == key) {
            change += graph.state_updates_[index].second;
            ++index;
        }
        if (change == 0) {
            continue;
        }
        const int before = graph.classCount(key);
        const int after = before + change;
        assert(after >= 0);
        preview.uniqueness_delta += atRisk(after) - atRisk(before);
    }
    return preview;
}

NodePreview previewDeletionFor(GraphState &graph, EdgeId edge_id, NodeId node) {
    NodePreview result;
    result.uniqueness_delta = previewDeletion(graph, edge_id).uniqueness_delta;
    const Edge candidate = graph.edges_[edge_id];
    const int common_neighbors = static_cast<int>(graph.common_buffer_.size());
    result.new_state = node == candidate.u || node == candidate.v
        ? GraphState::packState(graph.degree_[node] - 1, graph.triangles_[node] - common_neighbors)
        : GraphState::packState(graph.degree_[node], graph.triangles_[node] - 1);
    result.class_after = graph.classCount(result.new_state);
    for (const auto &[key, change] : graph.state_updates_) {
        if (key == result.new_state) {
            result.class_after += change;
        }
        if (change < 0) {
            result.highest_left = std::max(result.highest_left, key);
        }
    }
    return result;
}

void GraphState::changeEdge(EdgeId edge_id, bool restore) {
    const Edge candidate = edges_[edge_id];
    collectCommonNeighbors(candidate.u, candidate.v);
    const int common_neighbors = static_cast<int>(common_buffer_.size());
    last_changed_nodes_ = common_buffer_;
    last_changed_nodes_.push_back(candidate.u);
    last_changed_nodes_.push_back(candidate.v);
    last_changed_state_keys_.clear();

    if (restore) {
        deleted_[edge_id] = false;
        --deleted_edge_count_;
    } else {
        deleted_[edge_id] = true;
        ++deleted_edge_count_;
    }

    const int direction = restore ? 1 : -1;
    const auto transition = [&](NodeId node,
                                int degree_delta,
                                int triangle_delta) {
        const StateKey old_state = node_state_[node];
        degree_[node] += degree_delta;
        triangles_[node] += triangle_delta;
        const StateKey new_state = packState(degree_[node], triangles_[node]);
        node_state_[node] = new_state;
        if (old_state == new_state) {
            return;
        }

        int &old_count = class_counts_.at(old_state);
        unique_nodes_ -= atRisk(old_count);
        --old_count;
        unique_nodes_ += atRisk(old_count);

        int &new_count = class_counts_[new_state];
        unique_nodes_ -= atRisk(new_count);
        ++new_count;
        unique_nodes_ += atRisk(new_count);

        last_changed_state_keys_.push_back(old_state);
        last_changed_state_keys_.push_back(new_state);
    };

    transition(candidate.u, direction, direction * common_neighbors);
    transition(candidate.v, direction, direction * common_neighbors);
    for (NodeId node : common_buffer_) {
        transition(node, 0, direction);
    }

    std::sort(last_changed_state_keys_.begin(), last_changed_state_keys_.end());
    last_changed_state_keys_.erase(
        std::unique(last_changed_state_keys_.begin(),
                    last_changed_state_keys_.end()),
        last_changed_state_keys_.end());
}

void deleteEdge(GraphState &graph, EdgeId edge) {
    graph.changeEdge(edge, false);
}

void restoreEdge(GraphState &graph, EdgeId edge) {
    graph.changeEdge(edge, true);
}

}  // namespace optianon
