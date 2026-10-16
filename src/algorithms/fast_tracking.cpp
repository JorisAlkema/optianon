#include "algorithms.h"
#include "algorithms/candidate_cache.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <vector>

namespace optianon {

namespace {

// Cached exact search. FastTracking and CT differ only in candidate priority.
// With progress set, it logs "IMPROVE deletions uniqueness seconds" on each
// new best and a PROGRESS line every five seconds.
Result cachedSearch(GraphState &graph,
                    std::size_t budget_value,
                    SelectionRule rule,
                    bool verify_best,
                    std::vector<EdgeId> *selection_trace,
                    std::ostream *progress) {
    const std::size_t budget = checkedBudget(graph, budget_value);
    const EdgeMask initial = currentMask(graph);
    // Every best solution is a prefix of the deletion sequence.
    std::vector<EdgeId> sequence;
    std::size_t best_length = 0;
    int best_uniqueness = graph.uniqueness();

    const auto started = std::chrono::steady_clock::now();
    auto last_report = started;
    const auto elapsed = [&] {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now() - started).count();
    };

    CandidateCache cache(graph, rule);
    if (progress != nullptr) {
        *progress << "IMPROVE\t0\t" << best_uniqueness << '\t' << elapsed()
                  << std::endl;
    }

    while (best_uniqueness > 0
           && static_cast<std::size_t>(deletedCount(graph)) < budget) {
        const EdgeId selected = cache.best();
        if (selected < 0) {
            break;
        }
        if (verify_best) {
            CandidatePriority exact_best{
                std::numeric_limits<long long>::max(),
                std::numeric_limits<int>::max(),
                std::numeric_limits<EdgeId>::max()};
            for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
                if (!graph.isDeleted(edge)) {
                    const auto preview = previewDeletion(graph, edge);
                    exact_best = std::min(
                        exact_best, candidatePriority(preview, edge, rule));
                }
            }
            if (cache.priority(selected) != exact_best) {
                throw std::logic_error("cached search selected a non-best score");
            }
        }

        deleteEdge(graph, selected);
        sequence.push_back(selected);
        if (selection_trace != nullptr) {
            selection_trace->push_back(selected);
        }

        if (graph.uniqueness() < best_uniqueness) {
            best_uniqueness = graph.uniqueness();
            best_length = sequence.size();
            if (progress != nullptr) {
                *progress << "IMPROVE\t" << best_length << '\t'
                          << best_uniqueness << '\t' << elapsed() << std::endl;
            }
        }
        if (best_uniqueness == 0
            || static_cast<std::size_t>(deletedCount(graph)) == budget) {
            break;
        }

        cache.update(selected);

        if (progress != nullptr
            && std::chrono::steady_clock::now() - last_report
                   >= std::chrono::seconds(5)) {
            last_report = std::chrono::steady_clock::now();
            *progress << "PROGRESS\t" << elapsed() << " s\tdeleted "
                      << sequence.size() << "\tbest " << best_uniqueness
                      << std::endl;
        }
    }

    EdgeMask best = initial;
    for (std::size_t step = 0; step < best_length; ++step) {
        best[sequence[step]] = true;
    }
    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace

Result fastTracking(GraphState &graph,
                    std::size_t budget_value,
                    bool verify_minimum,
                    std::vector<EdgeId> *selection_trace,
                    std::ostream *progress) {
    return cachedSearch(graph,
                        budget_value,
                        SelectionRule::greedy,
                        verify_minimum,
                        selection_trace,
                        progress);
}

Result classTargeted(GraphState &graph,
                     std::size_t budget_value,
                     std::ostream *progress) {
    return cachedSearch(graph,
                        budget_value,
                        SelectionRule::class_targeted,
                        false,
                        nullptr,
                        progress);
}

Result classTargetedRandomTies(GraphState &graph,
                               std::size_t budget_value,
                               std::mt19937_64 &random_ties) {
    const std::size_t budget = checkedBudget(graph, budget_value);
    EdgeMask current = currentMask(graph);
    EdgeMask best = current;
    int best_uniqueness = graph.uniqueness();

    while (best_uniqueness > 0
           && static_cast<std::size_t>(deletedCount(graph)) < budget) {
        EdgeId selected = -1;
        long long selected_score = std::numeric_limits<long long>::min();
        int selected_delta = std::numeric_limits<int>::max();
        int tied_count = 0;

        for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
            if (graph.isDeleted(edge)) {
                continue;
            }
            const auto preview = previewDeletion(graph, edge);
            const long long score = classTargetedScore(preview);
            const bool better = score > selected_score
                || (score == selected_score
                    && preview.uniqueness_delta < selected_delta);
            const bool tied = score == selected_score
                && preview.uniqueness_delta == selected_delta;
            if (better) {
                selected = edge;
                selected_score = score;
                selected_delta = preview.uniqueness_delta;
                tied_count = 1;
            } else if (tied) {
                ++tied_count;
                if (std::uniform_int_distribution<int>(1, tied_count)(
                        random_ties) == 1) {
                    selected = edge;
                }
            }
        }
        if (selected < 0) {
            break;
        }

        deleteEdge(graph, selected);
        current[selected] = true;

        if (graph.uniqueness() < best_uniqueness) {
            best_uniqueness = graph.uniqueness();
            best = current;
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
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
