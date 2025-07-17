#include "fuzzy.h"

namespace teexgraph {

void FuzzyAnon::computeGED(){
    std::vector<std::pair<int, int>> states = Gs->get_states();
    std::vector<int> row;
    int diff_n, diff_m, diff;
    ged_matrix = {};
    // Ged matrix
    clock_t time_ged = clock();
    for(size_t node1 = 0; node1<states.size(); node1++){
        row = {};
        // Compute edit value node1
        for(size_t node2 = 0; node2<states.size(); node2++){
            diff_n = abs(states[node1].first - states[node2].first);
            diff_m = abs(states[node1].second - states[node2].second);
        
            // Get or compute edit value node2
            diff = diff_n + diff_m;
            row.push_back(diff);
        }

        ged_matrix.push_back(row);
    }
    // Store time
     runtime += (double)(clock() - (double)time_ged)/CLOCKS_PER_SEC;
}

void FuzzyAnon::compute_fuzzy_anon(){
    std::map<int, int> anon_dist;
    std::vector<int> row;
    auto states = Gs->get_states();
    int anon_node, node_val, difference;
    float diff_perc = 0;
    uniqueVec = {};
    unique_nodes = 0;

    if(perc){
        diff_perc = max_diff / float(100);
    }
    // Ged matrix
    clock_t t1 = clock();
    for(size_t node1 = 0; node1 < ged_matrix.size(); node1++){
        // Start: k=1
        anon_node = 1;
        node_val = states[node1].first + states[node1].second;
        // Check for equivalent nodes
        for(size_t node2 = 0; node2 < ged_matrix.size(); node2++){
            if(node1 == node2) continue;
            difference = ged_matrix[node1][node2];
            // Test for fuzzy equivalence: with and without perc.
            if((!perc && difference <= 1) || 
            (perc && difference <= diff_perc * node_val)){
                anon_node++;
            }
            if(anon_node >= k) break;
        }
        // Check if fuzzy anonymous
        if(anon_node < k){
            unique_nodes++;
            uniqueVec.push_back(true);
        }
        else{
            uniqueVec.push_back(false);
        }
    }
    runtime += ((double)(clock() - (double)t1))/CLOCKS_PER_SEC;
}

void FuzzyAnon::update_fuzzy_anon(){
    computeGED();
    compute_fuzzy_anon(); 
}

const int FuzzyAnon::get_fuzzy_uniquenodes(){
    return unique_nodes;
}

const std::vector<bool> FuzzyAnon::get_uniqueVec(){
    return uniqueVec;
}

const void FuzzyAnon::print_statistics(){
    std::cout<<"Runtime: "<<runtime<<std::endl;
}

}// namespace teexgraph