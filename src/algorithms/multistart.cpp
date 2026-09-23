#include "algorithms.h"

#include <random>

namespace optianon {

Result multistart(GraphState &graph,
                  std::size_t budget_value,
                  bool use_class_targeted_rule) {
    constexpr int restarts = 16;
    constexpr std::uint64_t base_seed = 1;

    const std::size_t budget = checkedBudget(graph, budget_value);
    const EdgeMask initial = currentMask(graph);
    repair(graph, budget, use_class_targeted_rule);
    EdgeMask best = currentMask(graph);
    int best_uniqueness = graph.uniqueness();
    int best_deleted = deletedCount(graph);

    for (int restart = 1;
         restart < restarts && best_uniqueness > 0;
         ++restart) {
        setGraphTo(graph, initial);
        std::mt19937_64 random(base_seed + static_cast<std::uint64_t>(restart));
        Result candidate;
        if (use_class_targeted_rule) {
            candidate = classTargetedRandomTies(graph, budget, random);
        } else {
            candidate = fastTracking(graph, budget);
        }

        const int candidate_deleted = static_cast<int>(
            candidate.deleted_edges.size());
        if (candidate.uniqueness < best_uniqueness
            || (candidate.uniqueness == best_uniqueness
                && candidate_deleted < best_deleted)) {
            best = currentMask(graph);
            best_uniqueness = candidate.uniqueness;
            best_deleted = candidate_deleted;
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace optianon
