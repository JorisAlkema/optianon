#include "algorithms.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace optianon {

namespace {

// Cached exact search. FastTracking and CT differ only in candidate priority.
Result cachedSearch(GraphState &graph,
                    std::size_t budget_value,
                    SelectionRule rule,
                    bool verify_best = false,
                    std::vector<EdgeId> *selection_trace = nullptr) {
    const std::size_t budget = checkedBudget(graph, budget_value);
    const int edge_count = graph.edgeCount();
    EdgeMask current = currentMask(graph);
    EdgeMask best = current;
    int best_uniqueness = graph.uniqueness();

    std::vector<CandidatePriority> priorities(
        static_cast<std::size_t>(edge_count));
    std::vector<std::vector<StateKey>> dependencies(
        static_cast<std::size_t>(edge_count));
    std::priority_queue<CandidatePriority,
                        std::vector<CandidatePriority>,
                        std::greater<CandidatePriority>> candidates;

    const auto rescore = [&](EdgeId edge) {
        const auto preview = previewDeletion(
            graph, edge, &dependencies[edge]);
        priorities[edge] = candidatePriority(preview, edge, rule);
        candidates.push(priorities[edge]);
    };

    for (EdgeId edge = 0; edge < edge_count; ++edge) {
        if (!graph.isDeleted(edge)) {
            rescore(edge);
        }
    }

    std::vector<bool> needs_rescore(static_cast<std::size_t>(edge_count), false);
    std::vector<EdgeId> invalidated;
    std::vector<EdgeId> incident_edges;

    while (best_uniqueness > 0
           && static_cast<std::size_t>(deletedCount(graph)) < budget
           && !candidates.empty()) {
        while (!candidates.empty()
               && (graph.isDeleted(std::get<2>(candidates.top()))
                   || candidates.top()
                          != priorities[std::get<2>(candidates.top())])) {
            candidates.pop();
        }
        if (candidates.empty()) {
            break;
        }
        EdgeId selected = std::get<2>(candidates.top());
        if (verify_best) {
            CandidatePriority exact_best{
                std::numeric_limits<long long>::max(),
                std::numeric_limits<int>::max(),
                std::numeric_limits<EdgeId>::max()};
            for (EdgeId edge = 0; edge < edge_count; ++edge) {
                if (!graph.isDeleted(edge)) {
                    const auto preview = previewDeletion(graph, edge);
                    exact_best = std::min(
                        exact_best, candidatePriority(preview, edge, rule));
                }
            }
            if (priorities[selected] != exact_best) {
                throw std::logic_error("cached search selected a non-best score");
            }
        }
        candidates.pop();
        dependencies[selected].clear();

        deleteEdge(graph, selected);
        if (selection_trace != nullptr) {
            selection_trace->push_back(selected);
        }
        current[selected] = true;

        if (graph.uniqueness() < best_uniqueness) {
            best_uniqueness = graph.uniqueness();
            best = current;
        }
        if (best_uniqueness == 0
            || static_cast<std::size_t>(deletedCount(graph)) == budget) {
            break;
        }

        invalidated.clear();
        const auto markForRescore = [&](EdgeId edge) {
            if (!graph.isDeleted(edge) && !needs_rescore[edge]) {
                needs_rescore[edge] = true;
                invalidated.push_back(edge);
            }
        };

        // These candidates are closest to the changed topology.
        for (NodeId node : graph.lastChangedNodes()) {
            graph.collectLiveIncidentEdges(node, incident_edges);
            for (EdgeId edge : incident_edges) {
                markForRescore(edge);
            }
        }

        // A candidate score also changes when a class count used by its exact
        // preview changes, even when that candidate is elsewhere in the graph.
        for (EdgeId edge = 0; edge < edge_count; ++edge) {
            if (graph.isDeleted(edge) || needs_rescore[edge]) {
                continue;
            }
            for (StateKey state : graph.lastChangedStateKeys()) {
                if (std::binary_search(dependencies[edge].begin(),
                                       dependencies[edge].end(),
                                       state)) {
                    markForRescore(edge);
                    break;
                }
            }
        }

        for (EdgeId edge : invalidated) {
            rescore(edge);
            needs_rescore[edge] = false;
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace

Result fastTracking(GraphState &graph,
                    std::size_t budget_value,
                    bool verify_minimum,
                    std::vector<EdgeId> *selection_trace) {
    return cachedSearch(graph,
                        budget_value,
                        SelectionRule::greedy,
                        verify_minimum,
                        selection_trace);
}

Result classTargeted(GraphState &graph, std::size_t budget_value) {
    return cachedSearch(
        graph, budget_value, SelectionRule::class_targeted);
}

void repair(GraphState &graph,
            std::size_t budget,
            bool use_class_targeted_rule) {
    if (use_class_targeted_rule) {
        classTargeted(graph, budget);
    } else {
        fastTracking(graph, budget);
    }
}

}  // namespace optianon
