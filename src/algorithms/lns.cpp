#include "algorithms.h"

#include <algorithm>
#include <random>
#include <vector>

namespace optianon {

Result lns(GraphState &graph,
           std::size_t budget_value,
           bool use_class_targeted_rule,
           std::uint64_t seed) {
    constexpr int iterations = 16;
    constexpr int destroy_percent = 80;

    const std::size_t budget = checkedBudget(graph, budget_value);
    repair(graph, budget, use_class_targeted_rule);

    EdgeMask current = currentMask(graph);
    EdgeMask best = current;
    int current_uniqueness = graph.uniqueness();
    int best_uniqueness = current_uniqueness;
    int best_deleted = deletedCount(graph);

    std::mt19937_64 random(seed);
    std::vector<EdgeId> deleted_edges;

    for (int iteration = 0;
         iteration < iterations && best_uniqueness > 0;
         ++iteration) {
        deleted_edges.clear();
        for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
            if (graph.isDeleted(edge)) {
                deleted_edges.push_back(edge);
            }
        }
        if (deleted_edges.empty()) {
            break;
        }

        std::shuffle(deleted_edges.begin(), deleted_edges.end(), random);
        const std::size_t restore_count =
            (deleted_edges.size() * destroy_percent + 99U) / 100U;
        for (std::size_t index = 0; index < restore_count; ++index) {
            restoreEdge(graph, deleted_edges[index]);
        }

        repair(graph, budget, use_class_targeted_rule);

        const int candidate_uniqueness = graph.uniqueness();
        const int candidate_deleted = deletedCount(graph);
        const EdgeMask candidate = currentMask(graph);

        if (candidate_uniqueness < best_uniqueness
            || (candidate_uniqueness == best_uniqueness
                && candidate_deleted < best_deleted)) {
            best = candidate;
            best_uniqueness = candidate_uniqueness;
            best_deleted = candidate_deleted;
        }

        // Equal-quality moves are accepted so later iterations can explore a
        // different part of the search space.
        if (candidate_uniqueness <= current_uniqueness) {
            current = candidate;
            current_uniqueness = candidate_uniqueness;
        } else {
            setGraphTo(graph, current);
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace optianon
