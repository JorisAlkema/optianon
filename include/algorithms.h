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

// progress, when set, receives progress and improvement lines.
Result fastTracking(GraphState &graph,
                    std::size_t budget_value,
                    bool verify_minimum = false,
                    std::vector<EdgeId> *selection_trace = nullptr,
                    std::ostream *progress = nullptr);

Result classTargeted(GraphState &graph,
                     std::size_t budget_value,
                     std::ostream *progress = nullptr);

// Class-targeted search in parallel rounds for very large graphs; see
// ct_batch.cpp for OPTIANON_BATCH and OPTIANON_APPROX.
Result classTargetedBatch(GraphState &graph,
                          std::size_t budget_value,
                          std::ostream *progress = nullptr);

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

void printResult(const GraphState &graph,
                 const Result &answer,
                 double seconds);

}  // namespace optianon
