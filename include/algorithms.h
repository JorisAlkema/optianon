#pragma once

#include "algorithms/common.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <random>
#include <vector>

namespace optianon {

Result greedy(GraphState &graph,
              std::size_t budget_value,
              std::vector<EdgeId> *selection_trace = nullptr);

Result fastTracking(GraphState &graph,
                    std::size_t budget_value,
                    bool verify_minimum = false,
                    std::vector<EdgeId> *selection_trace = nullptr);

Result classTargeted(GraphState &graph, std::size_t budget_value);

Result classTargetedRandomTies(GraphState &graph,
                               std::size_t budget_value,
                               std::mt19937_64 &random_ties);

void repair(GraphState &graph,
            std::size_t budget,
            bool use_class_targeted_rule);

Result lns(GraphState &graph,
           std::size_t budget_value,
           bool use_class_targeted_rule,
           std::uint64_t seed);

Result multistart(GraphState &graph,
                  std::size_t budget_value,
                  bool use_class_targeted_rule);

Result sana(GraphState &graph, std::size_t budget_value);

// Deletes around the node at risk with the highest ego state first: its own
// ties or ties between two of its neighbours. Ranked by the rule, then the
// change in the number at risk, then the larger drop of the node.
//   make_safe (TB)   prefer a deletion after which the node is safe
//   stay_below (UP)  prefer a deletion that moves no node above it
enum class SweepRule {
    make_safe,
    stay_below,
};
Result topDownSweep(GraphState &graph,
                    std::size_t budget_value,
                    SweepRule rule = SweepRule::make_safe,
                    std::ostream *progress = nullptr);

void printResult(const GraphState &graph,
                 const Result &answer,
                 double seconds);

}  // namespace optianon
