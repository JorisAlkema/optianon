#pragma once

#include "optianon.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace optianon {

struct Result {
    std::vector<EdgeId> deleted_edges;
    int uniqueness = 0;
};

inline long long classTargetedScore(const DeletionPreview &preview) {
    constexpr long long gain_weight = 100;
    constexpr long long unique_touch_weight = 4;
    return gain_weight * -preview.uniqueness_delta
        + unique_touch_weight * preview.touched_unique_nodes;
}

enum class SelectionRule {
    greedy,
    class_targeted,
};

using CandidatePriority = std::tuple<long long, int, EdgeId>;

inline CandidatePriority candidatePriority(
        const DeletionPreview &preview,
        EdgeId edge,
        SelectionRule rule) {
    if (rule == SelectionRule::class_targeted) {
        return {-classTargetedScore(preview), preview.uniqueness_delta, edge};
    }
    return {preview.uniqueness_delta, 0, edge};
}

using EdgeMask = std::vector<bool>;

inline EdgeMask currentMask(const GraphState &graph) {
    EdgeMask mask(static_cast<std::size_t>(graph.edgeCount()));
    for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
        mask[edge] = graph.isDeleted(edge);
    }
    return mask;
}

inline int deletedCount(const GraphState &graph) {
    return graph.edgeCount() - graph.liveEdgeCount();
}

inline std::size_t checkedBudget(const GraphState &graph, std::size_t budget) {
    budget = std::min(budget, static_cast<std::size_t>(graph.edgeCount()));
    if (static_cast<std::size_t>(deletedCount(graph)) > budget) {
        throw std::invalid_argument(
            "budget is smaller than the current deleted-edge count");
    }
    return budget;
}

inline void setGraphTo(GraphState &graph, const EdgeMask &mask) {
    for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
        if (graph.isDeleted(edge) == mask[edge]) {
            continue;
        }
        if (mask[edge]) {
            deleteEdge(graph, edge);
        } else {
            restoreEdge(graph, edge);
        }
    }
}

inline Result result(const EdgeMask &mask, int uniqueness) {
    Result answer;
    answer.uniqueness = uniqueness;
    for (EdgeId edge = 0; edge < static_cast<EdgeId>(mask.size()); ++edge) {
        if (mask[edge]) {
            answer.deleted_edges.push_back(edge);
        }
    }
    return answer;
}

}  // namespace optianon
