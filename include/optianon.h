#pragma once

#include "flat_count_map.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace optianon {

using NodeId = int;
using EdgeId = int;
using NodeLabel = long;
using StateKey = std::uint64_t;

struct Edge {
    NodeId u;
    NodeId v;
};

struct EgoState {
    int degree = 0;
    int triangles = 0;
};

struct DeletionPreview {
    int uniqueness_delta = 0;
    int touched_unique_nodes = 0;
};

// Nodes in a class smaller than this are at risk (2: the unique nodes). Set
// once, before loading a graph.
inline int anonymity_k = 2;

// The nodes a class of `count` nodes puts at risk.
inline int atRisk(int count) {
    return count > 0 && count < anonymity_k ? count : 0;
}

class GraphState {
  public:
    GraphState() = default;

    int nodeCount() const { return node_count_; }
    int edgeCount() const { return static_cast<int>(edges_.size()); }
    int liveEdgeCount() const { return edgeCount() - deleted_edge_count_; }

    std::pair<NodeLabel, NodeLabel> edgeLabels(EdgeId edge_id) const;
    bool isDeleted(EdgeId edge_id) const;

    EgoState egoState(NodeId node) const;
    int uniqueness() const;
    static StateKey packState(int degree, int triangles);
    StateKey stateKey(NodeId node) const { return node_state_[node]; }
    int classCount(StateKey state_key) const;
    bool isUnique(NodeId node) const;

    void collectLiveIncidentEdges(NodeId node, std::vector<EdgeId> &output) const;
    // Live edges between two live neighbours of node.
    void collectLiveTriangleEdges(NodeId node, std::vector<EdgeId> &output) const;
    const std::vector<NodeId> &lastChangedNodes() const { return last_changed_nodes_; }
    const std::vector<StateKey> &lastChangedStateKeys() const {
        return last_changed_state_keys_;
    }

  private:
    struct Neighbor {
        NodeId node = -1;
        EdgeId edge = -1;
    };

    // Edges sorted by (u, v), u < v, without repeats.
    GraphState(std::vector<NodeLabel> labels, std::vector<Edge> edges);

    int classSize(NodeId node) const;
    void collectCommonNeighbors(NodeId u, NodeId v);
    void rebuildEgoStates();
    void rebuildClasses();
    void changeEdge(EdgeId edge_id, bool restore);

    int node_count_ = 0;
    std::vector<NodeLabel> node_labels_;
    std::vector<Edge> edges_;
    std::vector<std::vector<Neighbor>> adjacency_;
    std::vector<bool> deleted_;
    int deleted_edge_count_ = 0;

    std::vector<int> degree_;
    std::vector<int> triangles_;
    std::vector<StateKey> node_state_;
    FlatCountMap class_counts_;
    int unique_nodes_ = 0;

    std::vector<NodeId> common_buffer_;
    std::vector<std::pair<StateKey, int>> state_updates_;
    std::vector<NodeId> last_changed_nodes_;
    std::vector<StateKey> last_changed_state_keys_;

    friend GraphState loadGraph(const std::string &filename);
    friend DeletionPreview previewDeletion(
        GraphState &, EdgeId, std::vector<StateKey> *);
    friend struct NodePreview previewDeletionFor(GraphState &, EdgeId, NodeId);
    friend void deleteEdge(GraphState &, EdgeId);
    friend void restoreEdge(GraphState &, EdgeId);
};

GraphState loadGraph(const std::string &filename);

DeletionPreview previewDeletion(
    GraphState &graph,
    EdgeId edge,
    std::vector<StateKey> *dependencies = nullptr);

// previewDeletion seen from a node the deletion moves (an endpoint or a
// common neighbour): also its new state, the size of its new class, and the
// highest class any node leaves.
struct NodePreview {
    int uniqueness_delta = 0;
    StateKey new_state = 0;
    int class_after = 0;
    StateKey highest_left = 0;
};
NodePreview previewDeletionFor(GraphState &graph, EdgeId edge, NodeId node);

void deleteEdge(GraphState &graph, EdgeId edge);
void restoreEdge(GraphState &graph, EdgeId edge);

}  // namespace optianon
