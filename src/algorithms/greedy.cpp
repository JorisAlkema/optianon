#include "algorithms.h"

#include <limits>
#include <vector>

namespace optianon {

Result greedy(GraphState &graph,
              std::size_t budget_value,
              std::vector<EdgeId> *selection_trace) {
    const std::size_t budget = checkedBudget(graph, budget_value);
    EdgeMask current = currentMask(graph);
    EdgeMask best = current;
    int best_uniqueness = graph.uniqueness();

    while (best_uniqueness > 0
           && static_cast<std::size_t>(deletedCount(graph)) < budget) {
        EdgeId selected = -1;
        int selected_delta = std::numeric_limits<int>::max();

        for (EdgeId edge = 0; edge < graph.edgeCount(); ++edge) {
            if (graph.isDeleted(edge)) {
                continue;
            }
            const auto preview = previewDeletion(graph, edge);
            if (preview.uniqueness_delta < selected_delta) {
                selected = edge;
                selected_delta = preview.uniqueness_delta;
            }
        }
        if (selected < 0) {
            break;
        }

        deleteEdge(graph, selected);
        if (selection_trace != nullptr) {
            selection_trace->push_back(selected);
        }
        current[selected] = true;

        if (graph.uniqueness() < best_uniqueness) {
            best_uniqueness = graph.uniqueness();
            best = current;
        }
    }

    setGraphTo(graph, best);
    return result(best, best_uniqueness);
}

}  // namespace optianon
