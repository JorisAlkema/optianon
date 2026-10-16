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

namespace {

int contribution(int count) {
    return count == 1 ? 1 : 0;
}

}  // namespace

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
    return ego_[node];
}

int GraphState::classSize(NodeId node) const {
    return classCount(stateOf(node));
}

bool GraphState::isUnique(NodeId node) const {
    return classSize(node) == 1;
}

int GraphState::uniqueness() const {
    return unique_nodes_;
}

int GraphState::classCount(StateKey state_key) const {
    return class_counts_.find(state_key);
}

void GraphState::collectCommonNeighbors(NodeId u, NodeId v) {
    commonNeighbors(u, v, common_buffer_);
}

void GraphState::commonNeighbors(NodeId u,
                                 NodeId v,
                                 std::vector<NodeId> &output) const {
    // The adjacency order is fixed after construction. Unlike a static graph
    // intersection, this query must skip edges deleted by the search.
    output.clear();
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
                output.push_back(left[i].node);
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
    for (const Neighbor &left : center) {
        if (isDeleted(left.edge)) {
            continue;
        }
        const auto &outer = adjacency_[left.node];
        std::size_t i = 0;
        std::size_t j = 0;
        while (i < outer.size() && j < center.size()) {
            if (outer[i].node < center[j].node) {
                ++i;
            } else if (center[j].node < outer[i].node) {
                ++j;
            } else {
                if (outer[i].node > left.node
                    && !isDeleted(outer[i].edge)
                    && !isDeleted(center[j].edge)) {
                    output.push_back(outer[i].edge);
                }
                ++i;
                ++j;
            }
        }
    }
}

void GraphState::rebuildEgoStates() {
    ego_.assign(node_count_, EgoState{});

    for (NodeId node = 0; node < node_count_; ++node) {
        for (const Neighbor &neighbor : adjacency_[node]) {
            ego_[node].degree += isDeleted(neighbor.edge) ? 0 : 1;
        }
    }

    for (EdgeId edge_id = 0; edge_id < edgeCount(); ++edge_id) {
        if (isDeleted(edge_id)) {
            continue;
        }
        const Edge candidate = edges_[edge_id];
        collectCommonNeighbors(candidate.u, candidate.v);
        const int common = static_cast<int>(common_buffer_.size());
        ego_[candidate.u].triangles += common;
        ego_[candidate.v].triangles += common;
    }
    for (NodeId node = 0; node < node_count_; ++node) {
        ego_[node].triangles /= 2;
    }
}

void GraphState::rebuildClasses() {
    class_counts_.clear();
    unique_nodes_ = 0;

    for (NodeId node = 0; node < node_count_; ++node) {
        ++class_counts_[stateOf(node)];
    }
    class_counts_.forEach([&](StateKey, int count) {
        unique_nodes_ += contribution(count);
    });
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
                                std::vector<ClassChange> *class_changes) {
    return previewDeletion(
        static_cast<const GraphState &>(graph), edge_id,
        graph.preview_scratch_, class_changes);
}

DeletionPreview previewDeletion(const GraphState &graph,
                                EdgeId edge_id,
                                PreviewScratch &scratch,
                                std::vector<ClassChange> *class_changes) {
    const Edge candidate = graph.edges_[edge_id];
    graph.commonNeighbors(candidate.u, candidate.v, scratch.common);
    const int common_neighbors = static_cast<int>(scratch.common.size());

    DeletionPreview preview;
    preview.touched_unique_nodes = (graph.isUnique(candidate.u) ? 1 : 0)
                                 + (graph.isUnique(candidate.v) ? 1 : 0);
    for (NodeId node : scratch.common) {
        preview.touched_unique_nodes += graph.isUnique(node) ? 1 : 0;
    }

    auto &updates = scratch.updates;
    updates.clear();
    if (class_changes != nullptr) {
        class_changes->clear();
    }
    const auto add = [&](NodeId node, int degree, int triangles) {
        const StateKey old_state = graph.stateOf(node);
        const StateKey new_state = GraphState::packState(degree, triangles);
        if (old_state != new_state) {
            updates.push_back({old_state, -1});
            updates.push_back({new_state, 1});
        }
    };

    add(candidate.u,
        graph.ego_[candidate.u].degree - 1,
        graph.ego_[candidate.u].triangles - common_neighbors);
    add(candidate.v,
        graph.ego_[candidate.v].degree - 1,
        graph.ego_[candidate.v].triangles - common_neighbors);
    for (NodeId node : scratch.common) {
        add(node, graph.ego_[node].degree, graph.ego_[node].triangles - 1);
    }

    std::sort(updates.begin(), updates.end());
    for (std::size_t index = 0; index < updates.size();) {
        const StateKey key = updates[index].first;
        int change = 0;
        while (index < updates.size() && updates[index].first == key) {
            change += updates[index].second;
            ++index;
        }
        if (class_changes != nullptr) {
            class_changes->push_back({key, change});
        }
        if (change == 0) {
            continue;
        }
        const int before = graph.classCount(key);
        const int after = before + change;
        assert(after >= 0);
        preview.uniqueness_delta += contribution(after) - contribution(before);
    }
    return preview;
}

void GraphState::changeEdge(EdgeId edge_id, bool restore) {
    const Edge candidate = edges_[edge_id];
    collectCommonNeighbors(candidate.u, candidate.v);
    const int common_neighbors = static_cast<int>(common_buffer_.size());
    last_changed_nodes_ = common_buffer_;
    last_changed_nodes_.push_back(candidate.u);
    last_changed_nodes_.push_back(candidate.v);
    count_deltas_.clear();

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
        const StateKey old_state = stateOf(node);
        ego_[node].degree += degree_delta;
        ego_[node].triangles += triangle_delta;
        const StateKey new_state = stateOf(node);
        if (old_state == new_state) {
            return;
        }

        int &old_count = class_counts_[old_state];
        unique_nodes_ -= contribution(old_count);
        --old_count;
        unique_nodes_ += contribution(old_count);

        int &new_count = class_counts_[new_state];
        unique_nodes_ -= contribution(new_count);
        ++new_count;
        unique_nodes_ += contribution(new_count);

        count_deltas_.push_back({old_state, -1});
        count_deltas_.push_back({new_state, 1});
    };

    transition(candidate.u, direction, direction * common_neighbors);
    transition(candidate.v, direction, direction * common_neighbors);
    for (NodeId node : common_buffer_) {
        transition(node, 0, direction);
    }

    std::sort(count_deltas_.begin(), count_deltas_.end());
    last_class_count_changes_.clear();
    for (std::size_t index = 0; index < count_deltas_.size();) {
        const StateKey key = count_deltas_[index].first;
        int change = 0;
        while (index < count_deltas_.size()
               && count_deltas_[index].first == key) {
            change += count_deltas_[index].second;
            ++index;
        }
        if (change != 0) {
            const int after = classCount(key);
            last_class_count_changes_.push_back({key, after - change, after});
        }
    }
}

void deleteEdge(GraphState &graph, EdgeId edge) {
    graph.changeEdge(edge, false);
}

void restoreEdge(GraphState &graph, EdgeId edge) {
    graph.changeEdge(edge, true);
}

}  // namespace optianon
