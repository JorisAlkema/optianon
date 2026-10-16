#pragma once

#include "flat_count_map.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace teexgraph {
class Graph;
}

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

// Net change a deletion would make to one class count.
struct ClassChange {
    StateKey key = 0;
    int change = 0;
};

// Working buffers for previewDeletion; one per thread lets several threads
// preview deletions on the same graph at once.
struct PreviewScratch {
    std::vector<NodeId> common;
    std::vector<std::pair<StateKey, int>> updates;
};

struct ClassCountChange {
    StateKey key = 0;
    int before = 0;
    int after = 0;
};

class GraphState {
  public:
    GraphState() = default;
    explicit GraphState(const teexgraph::Graph &G);

    int nodeCount() const { return node_count_; }
    int edgeCount() const { return static_cast<int>(edges_.size()); }
    int liveEdgeCount() const { return edgeCount() - deleted_edge_count_; }

    std::pair<NodeLabel, NodeLabel> edgeLabels(EdgeId edge_id) const;
    Edge edgeEndpoints(EdgeId edge_id) const { return edges_[edge_id]; }
    bool isDeleted(EdgeId edge_id) const;

    EgoState egoState(NodeId node) const;
    int uniqueness() const;
    bool nodeIsUnique(NodeId node) const { return isUnique(node); }

    void collectLiveIncidentEdges(NodeId node, std::vector<EdgeId> &output) const;
    // Live edges whose two endpoints are both live neighbors of node.
    void collectLiveTriangleEdges(NodeId node, std::vector<EdgeId> &output) const;
    const std::vector<NodeId> &lastChangedNodes() const { return last_changed_nodes_; }
    // Class counts changed by the last delete or restore.
    const std::vector<ClassCountChange> &lastClassCountChanges() const {
        return last_class_count_changes_;
    }

  private:
    struct Neighbor {
        NodeId node = -1;
        EdgeId edge = -1;
    };

    static StateKey packState(int degree, int triangles);
    StateKey stateOf(NodeId node) const {
        return packState(ego_[node].degree, ego_[node].triangles);
    }
    int classSize(NodeId node) const;
    bool isUnique(NodeId node) const;
    int classCount(StateKey state_key) const;
    void collectCommonNeighbors(NodeId u, NodeId v);
    void commonNeighbors(NodeId u, NodeId v, std::vector<NodeId> &output) const;
    void rebuildEgoStates();
    void rebuildClasses();
    void changeEdge(EdgeId edge_id, bool restore);

    int node_count_ = 0;
    std::vector<NodeLabel> node_labels_;
    std::vector<Edge> edges_;
    std::vector<std::vector<Neighbor>> adjacency_;
    std::vector<bool> deleted_;
    int deleted_edge_count_ = 0;

    std::vector<EgoState> ego_;
    FlatCountMap class_counts_;
    int unique_nodes_ = 0;

    std::vector<NodeId> common_buffer_;
    PreviewScratch preview_scratch_;
    std::vector<NodeId> last_changed_nodes_;
    std::vector<std::pair<StateKey, int>> count_deltas_;
    std::vector<ClassCountChange> last_class_count_changes_;

    friend GraphState loadGraph(const std::string &filename);
    friend DeletionPreview previewDeletion(
        GraphState &, EdgeId, std::vector<ClassChange> *);
    friend DeletionPreview previewDeletion(
        const GraphState &, EdgeId, PreviewScratch &, std::vector<ClassChange> *);
    friend void deleteEdge(GraphState &, EdgeId);
    friend void restoreEdge(GraphState &, EdgeId);
};

GraphState loadGraph(const std::string &filename);

// class_changes receives, sorted by key, every class the deletion would move
// a node into or out of.
DeletionPreview previewDeletion(
    GraphState &graph,
    EdgeId edge,
    std::vector<ClassChange> *class_changes = nullptr);

// The same, without touching graph: thread-safe with one scratch per thread.
DeletionPreview previewDeletion(
    const GraphState &graph,
    EdgeId edge,
    PreviewScratch &scratch,
    std::vector<ClassChange> *class_changes = nullptr);

void deleteEdge(GraphState &graph, EdgeId edge);
void restoreEdge(GraphState &graph, EdgeId edge);

}  // namespace optianon
