#include "optianon.h"

#include <algorithm>
#include <cassert>
#include <limits>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>
#include <stdexcept>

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
    return class_counts_.find(state_key);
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
    unique_nodes_ = 0;

    for (NodeId node = 0; node < node_count_; ++node) {
        ++class_counts_[node_state_[node]];
    }
    class_counts_.forEach([&](StateKey, int count) {
        unique_nodes_ += atRisk(count);
    });
}

GraphState::GraphState(std::vector<NodeLabel> labels, std::vector<Edge> edges)
    : node_count_(static_cast<int>(labels.size())),
      node_labels_(std::move(labels)),
      edges_(std::move(edges)),
      adjacency_(node_count_),
      deleted_(edges_.size(), false) {
    std::vector<int> degree(node_count_, 0);
    for (const Edge edge : edges_) {
        ++degree[edge.u];
        ++degree[edge.v];
    }
    for (NodeId node = 0; node < node_count_; ++node) {
        adjacency_[node].reserve(static_cast<std::size_t>(degree[node]));
    }
    // Edges are sorted by (u, v), so every adjacency list comes out sorted.
    for (EdgeId edge_id = 0; edge_id < edgeCount(); ++edge_id) {
        const Edge edge = edges_[edge_id];
        adjacency_[edge.u].push_back({edge.v, edge_id});
        adjacency_[edge.v].push_back({edge.u, edge_id});
    }
    rebuildEgoStates();
    rebuildClasses();
    common_buffer_.reserve(64);
    state_updates_.reserve(128);
}

namespace {

bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

// An integer as `stream >> long` reads it: whitespace, an optional sign, then
// digits. False without digits or on overflow.
bool readLabel(const char *&at, const char *end, NodeLabel &value) {
    while (at < end && isSpace(*at)) {
        ++at;
    }
    const bool negative = at < end && *at == '-';
    if (at < end && (*at == '-' || *at == '+')) {
        ++at;
    }
    if (at == end || *at < '0' || *at > '9') {
        return false;
    }
    const unsigned long long limit = static_cast<unsigned long long>(
        std::numeric_limits<NodeLabel>::max()) + (negative ? 1 : 0);
    unsigned long long magnitude = 0;
    for (; at < end && *at >= '0' && *at <= '9'; ++at) {
        const unsigned digit = static_cast<unsigned>(*at - '0');
        if (magnitude > (limit - digit) / 10) {
            return false;
        }
        magnitude = 10 * magnitude + digit;
    }
    value = negative ? static_cast<NodeLabel>(0ULL - magnitude) : static_cast<NodeLabel>(magnitude);
    return true;
}

}  // namespace

// Lines whose first two fields are integers are edges; other lines are
// skipped. Nodes are numbered in order of first appearance; self-loops add
// their node but no edge, and repeated edges count once.
GraphState loadGraph(const std::string &filename) {
    std::FILE *file = std::fopen(filename.c_str(), "rb");
    if (file == nullptr) {
        throw std::runtime_error("cannot open " + filename);
    }
    FlatCountMap ids;  // label -> node id + 1
    std::vector<NodeLabel> labels;
    std::vector<Edge> pairs;
    const auto node = [&](NodeLabel label) {
        if (label == -1) {
            throw std::runtime_error("node label -1 is not supported");
        }
        int &slot = ids[static_cast<std::uint64_t>(label)];
        if (slot == 0) {
            labels.push_back(label);
            slot = static_cast<int>(labels.size());
        }
        return slot - 1;
    };
    const auto parse = [&](const char *at, const char *end) {
        NodeLabel u = 0;
        NodeLabel v = 0;
        if (readLabel(at, end, u) && readLabel(at, end, v)) {
            const NodeId a = node(u);
            const NodeId b = node(v);
            if (a != b) {
                pairs.push_back({std::min(a, b), std::max(a, b)});
            }
            return true;
        }
        return false;
    };

    std::vector<char> buffer(std::size_t{1} << 24);
    std::size_t kept = 0;
    bool any = false;
    while (true) {
        const std::size_t got = std::fread(buffer.data() + kept, 1, buffer.size() - kept, file);
        const std::size_t filled = kept + got;
        const bool done = got == 0;
        std::size_t line = 0;
        for (std::size_t at = 0; at < filled; ++at) {
            if (buffer[at] == '\n') {
                any = parse(buffer.data() + line, buffer.data() + at) || any;
                line = at + 1;
            }
        }
        if (done) {
            if (line < filled) {
                any = parse(buffer.data() + line, buffer.data() + filled) || any;
            }
            break;
        }
        kept = filled - line;
        std::copy(buffer.begin() + static_cast<std::ptrdiff_t>(line),
                  buffer.begin() + static_cast<std::ptrdiff_t>(filled), buffer.begin());
        if (kept == buffer.size()) {
            buffer.resize(2 * buffer.size());
        }
    }
    const bool failed = std::ferror(file) != 0;
    std::fclose(file);
    if (failed || !any) {
        throw std::runtime_error("failed to read an edge list from " + filename);
    }

    // Sort by (u, v) and drop repeats: count per u, then sort each run of v.
    const std::size_t n = labels.size();
    std::vector<std::size_t> start(n + 1, 0);
    for (const Edge pair : pairs) {
        ++start[static_cast<std::size_t>(pair.u) + 1];
    }
    for (std::size_t u = 0; u < n; ++u) {
        start[u + 1] += start[u];
    }
    std::vector<NodeId> others(pairs.size());
    std::vector<std::size_t> next(start.begin(), start.end() - 1);
    for (const Edge pair : pairs) {
        others[next[pair.u]++] = pair.v;
    }
    pairs.clear();
    pairs.shrink_to_fit();
    std::vector<Edge> edges;
    for (std::size_t u = 0; u < n; ++u) {
        const auto first = others.begin() + static_cast<std::ptrdiff_t>(start[u]);
        const auto last = others.begin() + static_cast<std::ptrdiff_t>(start[u + 1]);
        std::sort(first, last);
        const auto unique_last = std::unique(first, last);
        for (auto v = first; v != unique_last; ++v) {
            edges.push_back({static_cast<NodeId>(u), *v});
        }
    }
    return GraphState(std::move(labels), std::move(edges));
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

        int &old_count = class_counts_[old_state];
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
