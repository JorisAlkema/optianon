#include "algorithms.h"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace optianon {

void printResult(const GraphState &graph,
                 const Result &answer,
                 double seconds) {
    std::cout << "FINAL_STATS\t"
              << answer.deleted_edges.size() << '\t'
              << answer.uniqueness << '\t'
              << seconds << '\n';
    std::cout << "BEST_EDGE_SET";
    for (EdgeId edge : answer.deleted_edges) {
        const auto labels = graph.edgeLabels(edge);
        std::cout << '\t' << labels.first << '|' << labels.second;
    }
    std::cout << '\n';
}

}  // namespace optianon

int main(int argc, char **argv) {
    constexpr double default_budget_fraction = 0.05;
    constexpr std::uint64_t default_seed = 1;

    if (argc < 3 || argc > 5) {
        std::cerr
            << "usage: optianon_run "
               "<greedy|fasttracking|class-targeted|lns|lns-ct|"
               "multistart|multistart-ct|sana|top-down-sweep> <graph.csv> "
               "[budget-fraction] [seed]\n";
        return 1;
    }

    try {
        const std::string algorithm = argv[1];
        // OPTIANON_K: nodes in classes smaller than k are at risk (default 2: unique).
        if (const char *k = std::getenv("OPTIANON_K")) {
            optianon::anonymity_k = std::stoi(k);
            if (optianon::anonymity_k < 2) {
                throw std::invalid_argument("OPTIANON_K must be at least 2");
            }
        }
        // OPTIANON_SWEEP: TB (default) or UP, for top-down-sweep.
        auto sweep = optianon::SweepRule::make_safe;
        if (const char *name = std::getenv("OPTIANON_SWEEP")) {
            const std::string value = name;
            if (value != "TB" && value != "UP") {
                throw std::invalid_argument("OPTIANON_SWEEP must be TB or UP");
            }
            sweep = value == "TB" ? optianon::SweepRule::make_safe : optianon::SweepRule::stay_below;
        }
        optianon::GraphState graph = optianon::loadGraph(argv[2]);
        const double budget_fraction = argc >= 4
            ? std::stod(argv[3]) : default_budget_fraction;
        if (!(budget_fraction >= 0.0 && budget_fraction <= 1.0)) {
            throw std::invalid_argument("budget fraction must be in [0,1]");
        }
        const std::uint64_t seed = argc >= 5
            ? static_cast<std::uint64_t>(std::stoull(argv[4])) : default_seed;
        const std::size_t budget = static_cast<std::size_t>(
            budget_fraction * static_cast<double>(graph.edgeCount()));

        const auto started = std::chrono::steady_clock::now();
        optianon::Result answer;

        if (algorithm == "greedy") {
            answer = optianon::greedy(graph, budget);
        } else if (algorithm == "fasttracking") {
            answer = optianon::fastTracking(graph, budget);
        } else if (algorithm == "class-targeted") {
            answer = optianon::classTargeted(graph, budget);
        } else if (algorithm == "lns") {
            answer = optianon::lns(graph, budget, false, seed);
        } else if (algorithm == "lns-ct") {
            answer = optianon::lns(graph, budget, true, seed);
        } else if (algorithm == "multistart") {
            answer = optianon::multistart(graph, budget, false);
        } else if (algorithm == "multistart-ct") {
            answer = optianon::multistart(graph, budget, true);
        } else if (algorithm == "sana") {
            answer = optianon::sana(graph, budget);
        } else if (algorithm == "top-down-sweep") {
            answer = optianon::topDownSweep(graph, budget, sweep, &std::cerr);
        } else {
            std::cerr << "unknown algorithm: " << algorithm << '\n';
            return 1;
        }

        const double seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - started).count();
        optianon::printResult(graph, answer, seconds);
    } catch (const std::exception &error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
