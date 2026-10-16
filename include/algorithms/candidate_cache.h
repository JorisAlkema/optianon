#pragma once

#include "algorithms/common.h"

#include <functional>
#include <queue>
#include <unordered_map>
#include <vector>

namespace optianon {

// Exact deletion scores of all live edges under a selection rule. After each
// deleteEdge() or restoreEdge(), update() rescores only the edges whose
// score can have changed:
//   - edges incident to a changed node, or closing a triangle through one;
//   - edges whose preview reads a class count that moved from a to b, when
//     a or b is 1 or 1 - change (the preview only tests c == 1 and
//     c + change == 1). These are found through a class -> edge index.
class CandidateCache {
  public:
    CandidateCache(GraphState &graph, SelectionRule rule);

    // Best live candidate, or -1 when no edge is left.
    EdgeId best();

    // Call with the edge just deleted or restored.
    void update(EdgeId edge);

    const CandidatePriority &priority(EdgeId edge) const {
        return priorities_[edge];
    }

  private:
    void rescore(EdgeId edge);
    void markForRescore(EdgeId edge);
    const ClassChange *findDependency(EdgeId edge, StateKey key) const;

    GraphState &graph_;
    SelectionRule rule_;
    std::vector<CandidatePriority> priorities_;
    // Per edge, the classes its preview reads, sorted by key.
    std::vector<std::vector<ClassChange>> dependencies_;
    // Per class, edges that may read it; stale entries are dropped on visit.
    std::unordered_map<StateKey, std::vector<EdgeId>> dependents_;
    // Largest number of nodes any preview moves out of one class.
    int max_leaving_ = 0;
    // Min-heap of priorities; entries go stale when an edge is rescored or
    // deleted and are skipped in best().
    std::priority_queue<CandidatePriority,
                        std::vector<CandidatePriority>,
                        std::greater<CandidatePriority>> candidates_;

    std::vector<bool> needs_rescore_;
    std::vector<EdgeId> invalidated_;
    std::vector<EdgeId> nearby_edges_;
    std::vector<ClassChange> previous_;
};

}  // namespace optianon
