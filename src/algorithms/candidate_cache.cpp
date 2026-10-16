#include "algorithms/candidate_cache.h"

#include <algorithm>
#include <tuple>

namespace optianon {

CandidateCache::CandidateCache(GraphState &graph, SelectionRule rule)
    : graph_(graph),
      rule_(rule),
      priorities_(static_cast<std::size_t>(graph.edgeCount())),
      dependencies_(static_cast<std::size_t>(graph.edgeCount())),
      needs_rescore_(static_cast<std::size_t>(graph.edgeCount()), false) {
    for (EdgeId edge = 0; edge < graph_.edgeCount(); ++edge) {
        if (!graph_.isDeleted(edge)) {
            rescore(edge);
        }
    }
}

EdgeId CandidateCache::best() {
    while (!candidates_.empty()) {
        const EdgeId edge = std::get<2>(candidates_.top());
        if (!graph_.isDeleted(edge) && candidates_.top() == priorities_[edge]) {
            return edge;
        }
        candidates_.pop();
    }
    return -1;
}

void CandidateCache::update(EdgeId edge) {
    if (graph_.isDeleted(edge)) {
        // A later restore must index all its classes again.
        dependencies_[edge].clear();
    }
    invalidated_.clear();

    for (NodeId node : graph_.lastChangedNodes()) {
        graph_.collectLiveIncidentEdges(node, nearby_edges_);
        for (EdgeId nearby : nearby_edges_) {
            markForRescore(nearby);
        }
        graph_.collectLiveTriangleEdges(node, nearby_edges_);
        for (EdgeId nearby : nearby_edges_) {
            markForRescore(nearby);
        }
    }

    for (const ClassCountChange &change : graph_.lastClassCountChanges()) {
        const int a = change.before;
        const int b = change.after;
        if (std::min(a, b) > max_leaving_ + 1) {
            continue;
        }
        const auto found = dependents_.find(change.key);
        if (found == dependents_.end()) {
            continue;
        }
        auto &edges = found->second;
        std::size_t kept = 0;
        for (EdgeId dependent : edges) {
            const ClassChange *dependency = findDependency(dependent, change.key);
            if (dependency == nullptr) {
                continue;
            }
            edges[kept++] = dependent;
            const int critical = 1 - dependency->change;
            if (a == 1 || b == 1 || a == critical || b == critical) {
                markForRescore(dependent);
            }
        }
        edges.resize(kept);
    }

    for (EdgeId stale : invalidated_) {
        rescore(stale);
        needs_rescore_[stale] = false;
    }

    // Drop stale heap entries once they outnumber the live edges.
    if (candidates_.size()
            > 2 * static_cast<std::size_t>(graph_.liveEdgeCount())) {
        std::vector<CandidatePriority> live;
        for (EdgeId candidate = 0; candidate < graph_.edgeCount(); ++candidate) {
            if (!graph_.isDeleted(candidate)) {
                live.push_back(priorities_[candidate]);
            }
        }
        candidates_ = decltype(candidates_)(std::greater<CandidatePriority>(),
                                            std::move(live));
    }
}

void CandidateCache::rescore(EdgeId edge) {
    previous_.swap(dependencies_[edge]);
    const auto preview = previewDeletion(graph_, edge, &dependencies_[edge]);
    priorities_[edge] = candidatePriority(preview, edge, rule_);
    candidates_.push(priorities_[edge]);

    // Index the classes this edge did not read before.
    std::size_t j = 0;
    for (const ClassChange &dependency : dependencies_[edge]) {
        max_leaving_ = std::max(max_leaving_, -dependency.change);
        while (j < previous_.size() && previous_[j].key < dependency.key) {
            ++j;
        }
        if (j == previous_.size() || previous_[j].key != dependency.key) {
            dependents_[dependency.key].push_back(edge);
        }
    }
}

void CandidateCache::markForRescore(EdgeId edge) {
    if (!graph_.isDeleted(edge) && !needs_rescore_[edge]) {
        needs_rescore_[edge] = true;
        invalidated_.push_back(edge);
    }
}

const ClassChange *CandidateCache::findDependency(EdgeId edge,
                                                  StateKey key) const {
    if (graph_.isDeleted(edge)) {
        return nullptr;
    }
    const auto &list = dependencies_[edge];
    const auto found = std::lower_bound(
        list.begin(), list.end(), key,
        [](const ClassChange &dependency, StateKey value) {
            return dependency.key < value;
        });
    return found != list.end() && found->key == key ? &*found : nullptr;
}

}  // namespace optianon
