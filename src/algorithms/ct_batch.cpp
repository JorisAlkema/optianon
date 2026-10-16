#include "algorithms.h"

#include <omp.h>

#include <algorithm>
#include <queue>
#include <functional>
#include <chrono>
#include <cstdlib>
#include <ostream>
#include <tuple>
#include <vector>

namespace optianon {

namespace {

long long numberFromEnvironment(const char *name, long long fallback) {
    const char *value = std::getenv(name);
    return value == nullptr ? fallback : std::strtoll(value, nullptr, 10);
}

}  // namespace

// Class-targeted search for very large graphs. Every OPTIANON_BATCH
// deletions (default 1) all live edges are rescored in parallel; in between,
// only the candidates next to the changed nodes are refreshed, and the top
// candidate is always rescored exactly before it is deleted.
//
// OPTIANON_APPROX=g (default 0) replaces the exact refresh by a guess of g
// per unique endpoint, which avoids the common-neighbour intersection; guessed
// candidates are scored exactly, in parallel batches, once they reach the
// top. With OPTIANON_BATCH=1 and OPTIANON_APPROX=0 the result equals
// classTargeted().
Result classTargetedBatch(GraphState &graph,
                          std::size_t budget_value,
                          std::ostream *progress) {
    const SelectionRule rule = SelectionRule::class_targeted;
    const std::size_t budget = checkedBudget(graph, budget_value);
    const std::size_t batch = static_cast<std::size_t>(
        std::max<long long>(1, numberFromEnvironment("OPTIANON_BATCH", 1)));
    const long long guess = numberFromEnvironment("OPTIANON_APPROX", 0);
    const int edge_count = graph.edgeCount();
    const EdgeMask initial = currentMask(graph);
    std::vector<EdgeId> sequence;
    std::size_t best_length = 0;
    int best_uniqueness = graph.uniqueness();

    std::vector<PreviewScratch> scratch(
        static_cast<std::size_t>(omp_get_max_threads()));
    std::vector<CandidatePriority> priorities(
        static_cast<std::size_t>(edge_count));
    std::vector<char> guessed(static_cast<std::size_t>(edge_count), 0);
    using Heap = std::priority_queue<CandidatePriority,
                                     std::vector<CandidatePriority>,
                                     std::greater<CandidatePriority>>;
    Heap candidates;
    std::vector<CandidatePriority> order;
    std::vector<EdgeId> live;
    std::vector<EdgeId> local;
    std::vector<EdgeId> nearby;
    std::vector<EdgeId> exact_batch;

    const auto scoreExactly = [&](const std::vector<EdgeId> &edges) {
        const auto count = static_cast<std::ptrdiff_t>(edges.size());
#pragma omp parallel for schedule(dynamic, 16) if (count > 256)
        for (std::ptrdiff_t index = 0; index < count; ++index) {
            const EdgeId edge = edges[static_cast<std::size_t>(index)];
            priorities[edge] = candidatePriority(
                previewDeletion(graph, edge, scratch[omp_get_thread_num()]),
                edge,
                rule);
            guessed[edge] = 0;
        }
    };

    const auto started = std::chrono::steady_clock::now();
    auto last_report = started;
    const auto elapsed = [&] {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now() - started).count();
    };
    if (progress != nullptr) {
        *progress << "IMPROVE\t0\t" << best_uniqueness << "\t0" << std::endl;
    }

    while (best_uniqueness > 0
           && static_cast<std::size_t>(deletedCount(graph)) < budget) {
        live.clear();
        for (EdgeId edge = 0; edge < edge_count; ++edge) {
            if (!graph.isDeleted(edge)) {
                live.push_back(edge);
            }
        }
        if (live.empty()) {
            break;
        }
        scoreExactly(live);
        order.clear();
        for (EdgeId edge : live) {
            order.push_back(priorities[edge]);
        }
        candidates = Heap(std::greater<CandidatePriority>(), std::move(order));
        order = std::vector<CandidatePriority>();

        const std::size_t take = std::min(batch, budget - deletedCount(graph));
        std::size_t applied = 0;
        while (applied < take && !candidates.empty()) {
            const CandidatePriority stored = candidates.top();
            candidates.pop();
            const EdgeId edge = std::get<2>(stored);
            if (graph.isDeleted(edge) || stored != priorities[edge]) {
                continue;
            }
            if (guessed[edge]) {
                // Score the guessed candidates at the top exactly, together.
                exact_batch.assign(1, edge);
                while (exact_batch.size() < 256 && !candidates.empty()) {
                    const CandidatePriority next = candidates.top();
                    const EdgeId next_edge = std::get<2>(next);
                    if (graph.isDeleted(next_edge) || next != priorities[next_edge]) {
                        candidates.pop();
                    } else if (guessed[next_edge]) {
                        candidates.pop();
                        exact_batch.push_back(next_edge);
                    } else {
                        break;
                    }
                }
                scoreExactly(exact_batch);
                for (EdgeId exact : exact_batch) {
                    candidates.push(priorities[exact]);
                }
                continue;
            }
            // Class counts elsewhere may have changed since this score was
            // computed; recheck it and requeue it if it is no longer the best.
            const auto fresh = candidatePriority(
                previewDeletion(graph, edge, scratch[0]), edge, rule);
            if (fresh != stored) {
                priorities[edge] = fresh;
                candidates.push(fresh);
                continue;
            }

            deleteEdge(graph, edge);
            sequence.push_back(edge);
            ++applied;
            if (graph.uniqueness() < best_uniqueness) {
                best_uniqueness = graph.uniqueness();
                best_length = sequence.size();
                if (progress != nullptr) {
                    *progress << "IMPROVE\t" << best_length << '\t'
                              << best_uniqueness << '\t' << elapsed()
                              << std::endl;
                }
            }
            if (best_uniqueness == 0) {
                break;
            }

            // Refresh the candidates whose own neighbourhood just changed.
            local.clear();
            for (NodeId node : graph.lastChangedNodes()) {
                graph.collectLiveIncidentEdges(node, nearby);
                local.insert(local.end(), nearby.begin(), nearby.end());
                if (guess == 0) {
                    graph.collectLiveTriangleEdges(node, nearby);
                    local.insert(local.end(), nearby.begin(), nearby.end());
                }
            }
            std::sort(local.begin(), local.end());
            local.erase(std::unique(local.begin(), local.end()), local.end());
            if (guess == 0) {
                scoreExactly(local);
            } else {
                for (EdgeId near : local) {
                    const Edge ends = graph.edgeEndpoints(near);
                    const int unique = (graph.nodeIsUnique(ends.u) ? 1 : 0)
                                     + (graph.nodeIsUnique(ends.v) ? 1 : 0);
                    priorities[near] = {-guess * unique, 0, near};
                    guessed[near] = 1;
                }
            }
            for (EdgeId near : local) {
                candidates.push(priorities[near]);
            }

            const auto now = std::chrono::steady_clock::now();
            if (progress != nullptr
                && now - last_report >= std::chrono::seconds(10)) {
                last_report = now;
                *progress << "PROGRESS\t" << elapsed() << " s\tdeleted "
                          << deletedCount(graph) << "\tuniqueness "
                          << graph.uniqueness() << "\tbest " << best_uniqueness
                          << std::endl;
            }
        }
    }

    EdgeMask best = initial;
    for (std::size_t step = 0; step < best_length; ++step) {
        best[sequence[step]] = true;
    }
    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace optianon
