#include "algorithms.h"

#include <chrono>
#include <ostream>
#include <set>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optianon {

namespace {

// Nodes per class, to refile a class that crosses k.
class ClassMembers {
  public:
    explicit ClassMembers(const GraphState &graph)
        : key_(static_cast<std::size_t>(graph.nodeCount())),
          slot_(static_cast<std::size_t>(graph.nodeCount())) {
        for (NodeId node = 0; node < graph.nodeCount(); ++node) {
            key_[node] = graph.stateKey(node);
            add(node);
        }
    }

    void move(NodeId node, StateKey key) {
        if (key == key_[node]) {
            return;
        }
        std::vector<NodeId> &old = members_[key_[node]];
        old[slot_[node]] = old.back();
        slot_[old.back()] = slot_[node];
        old.pop_back();
        key_[node] = key;
        add(node);
    }

    const std::vector<NodeId> &of(StateKey key) { return members_[key]; }
    int count(StateKey key) { return static_cast<int>(members_[key].size()); }

  private:
    void add(NodeId node) {
        std::vector<NodeId> &list = members_[key_[node]];
        slot_[node] = static_cast<int>(list.size());
        list.push_back(node);
    }

    std::vector<StateKey> key_;
    std::vector<int> slot_;
    std::unordered_map<StateKey, std::vector<NodeId>> members_;
};

}  // namespace

Result topDownSweep(GraphState &graph, std::size_t budget_value, SweepRule rule,
                    std::ostream *progress) {
    const std::size_t budget = checkedBudget(graph, budget_value);
    const auto started = std::chrono::steady_clock::now();
    const auto elapsed = [&] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    };

    // Nodes at risk by key; the highest is at the back.
    ClassMembers members(graph);
    std::set<std::pair<StateKey, NodeId>> top;
    std::vector<StateKey> filed(static_cast<std::size_t>(graph.nodeCount()));
    std::vector<char> is_filed(static_cast<std::size_t>(graph.nodeCount()), 0);
    const auto refile = [&](NodeId node) {
        if (is_filed[node]) {
            top.erase({filed[node], node});
            is_filed[node] = 0;
        }
        if (graph.isUnique(node)) {
            filed[node] = graph.stateKey(node);
            top.insert({filed[node], node});
            is_filed[node] = 1;
        }
    };
    for (NodeId node = 0; node < graph.nodeCount(); ++node) {
        refile(node);
    }

    std::vector<EdgeId> sequence;
    std::size_t best_length = 0;
    int best_uniqueness = graph.uniqueness();
    if (progress != nullptr) {
        *progress << "IMPROVE\t0\t" << best_uniqueness << "\t0" << std::endl;
    }

    std::vector<EdgeId> own;
    std::vector<EdgeId> pairs;
    std::vector<NodeId> moved;
    std::vector<StateKey> flipped;
    while (!top.empty() && static_cast<std::size_t>(deletedCount(graph)) < budget) {
        const NodeId u = top.rbegin()->second;
        graph.collectLiveIncidentEdges(u, own);
        graph.collectLiveTriangleEdges(u, pairs);
        if (own.empty() && pairs.empty()) {
            top.erase({filed[u], u});
            is_filed[u] = 0;
            continue;
        }

        const StateKey from = graph.stateKey(u);
        std::tuple<bool, int, long long, EdgeId> best{true, 0, 0, -1};
        const auto score = [&](EdgeId edge) {
            const NodePreview preview = previewDeletionFor(graph, edge, u);
            const bool unwanted = rule == SweepRule::make_safe ? atRisk(preview.class_after) > 0
                                                               : preview.highest_left > from;
            const long long drop = static_cast<long long>(preview.new_state) - static_cast<long long>(from);
            const std::tuple<bool, int, long long, EdgeId> candidate{unwanted, preview.uniqueness_delta,
                                                                     drop, edge};
            if (std::get<3>(best) < 0 || candidate < best) {
                best = candidate;
            }
        };
        for (EdgeId edge : own) {
            score(edge);
        }
        for (EdgeId edge : pairs) {
            score(edge);
        }

        const EdgeId chosen = std::get<3>(best);
        deleteEdge(graph, chosen);
        sequence.push_back(chosen);

        flipped.clear();
        for (StateKey key : graph.lastChangedStateKeys()) {
            if ((atRisk(members.count(key)) > 0) != (atRisk(graph.classCount(key)) > 0)) {
                flipped.push_back(key);
            }
        }
        moved = graph.lastChangedNodes();
        for (NodeId node : moved) {
            members.move(node, graph.stateKey(node));
        }
        for (StateKey key : flipped) {
            for (NodeId node : members.of(key)) {
                refile(node);
            }
        }
        for (NodeId node : moved) {
            refile(node);
        }

        if (graph.uniqueness() < best_uniqueness) {
            best_uniqueness = graph.uniqueness();
            best_length = sequence.size();
            if (progress != nullptr) {
                *progress << "IMPROVE\t" << best_length << '\t' << best_uniqueness << '\t'
                          << elapsed() << std::endl;
            }
        }
    }

    while (sequence.size() > best_length) {
        restoreEdge(graph, sequence.back());
        sequence.pop_back();
    }
    return result(currentMask(graph), best_uniqueness);
}

}  // namespace optianon
