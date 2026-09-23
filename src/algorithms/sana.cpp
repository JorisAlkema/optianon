#include "algorithms.h"

#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace optianon {

Result sana(GraphState &graph, std::size_t budget_value) {
    constexpr std::uint64_t seed = 1;
    constexpr double initial_temperature = 0.1;
    constexpr double cooling_rate = 0.75;
    constexpr double noise_standard_deviation = 0.0001;
    constexpr std::size_t proposals_per_budget_edge = 2000;

    const std::size_t budget = checkedBudget(graph, budget_value);
    EdgeMask current = currentMask(graph);
    EdgeMask best = current;
    int current_deleted = deletedCount(graph);
    int current_uniqueness = graph.uniqueness();
    int best_deleted = current_deleted;
    int best_uniqueness = current_uniqueness;

    if (graph.edgeCount() == 0 || budget == 0) {
        return result(best, best_uniqueness);
    }
    if (budget > std::numeric_limits<std::size_t>::max()
                     / proposals_per_budget_edge) {
        throw std::overflow_error("SANA proposal count is too large");
    }

    std::mt19937_64 random(seed);
    std::uniform_int_distribution<EdgeId> choose_edge(
        0, graph.edgeCount() - 1);
    std::uniform_real_distribution<double> probability(0.0, 1.0);
    std::normal_distribution<double> noise(
        0.0, noise_standard_deviation);

    const std::size_t proposal_limit =
        proposals_per_budget_edge * budget;
    for (std::size_t proposal = 1; proposal <= proposal_limit; ++proposal) {
        const EdgeId edge = choose_edge(random);
        const bool was_deleted = graph.isDeleted(edge);
        if (!was_deleted
            && static_cast<std::size_t>(current_deleted) >= budget) {
            continue;
        }

        const int previous_uniqueness = current_uniqueness;
        if (was_deleted) {
            restoreEdge(graph, edge);
        } else {
            deleteEdge(graph, edge);
        }

        const int candidate_uniqueness = graph.uniqueness();
        const double delta =
            (candidate_uniqueness - previous_uniqueness)
            / static_cast<double>(graph.nodeCount());
        const double noisy_delta = delta + noise(random);
        const double temperature = std::max(
            initial_temperature
                * std::pow(cooling_rate, static_cast<double>(proposal + 1)),
            1e-8);
        const bool accept = noisy_delta < 0.0
            || probability(random) < std::exp(-noisy_delta / temperature);

        if (!accept) {
            if (was_deleted) {
                deleteEdge(graph, edge);
            } else {
                restoreEdge(graph, edge);
            }
            continue;
        }

        current[edge] = !was_deleted;
        current_deleted += was_deleted ? -1 : 1;
        current_uniqueness = candidate_uniqueness;
        if (current_uniqueness < best_uniqueness
            || (current_uniqueness == best_uniqueness
                && current_deleted < best_deleted)) {
            best = current;
            best_deleted = current_deleted;
            best_uniqueness = current_uniqueness;
        }
        if (best_uniqueness == 0) {
            break;
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace optianon
