#include "fuzzy.h"

namespace teexgraph {

void FuzzyAnon::computeGED(){
    std::vector<std::pair<int, int>> states = Gs->get_states();
    std::vector<int> row;
    int diff_n, diff_m, diff, n1, m1;
    int diff_n_normalized, diff_m_normalized;
    ged_matrix = {};
    // Ged matrix
    clock_t time_ged = clock();
    for(size_t node1 = 0; node1<states.size(); node1++){
        row = {};
        // Compute edit value node1
        for(size_t node2 = 0; node2<states.size(); node2++){
            n1 = states[node1].first;
            m1 = states[node1].second;
            diff_n = abs(states[node1].first - states[node2].first);
            diff_m = abs(states[node1].second - states[node2].second);

            if(diff_n == 0) diff_n_normalized = 0;
            else if(n1 > 0) diff_n_normalized = std::max(1.0, ceil((double)diff_n / n1 * 100));
            else diff_n_normalized = DIFF_MAX_NORMALIZED;

            if(diff_m == 0) diff_m_normalized = 0;
            else if(m1 > 0) diff_m_normalized = std::max(1.0, ceil((double)diff_m / m1 * 100));
            else diff_m_normalized = DIFF_MAX_NORMALIZED;

            // Get or compute edit value node2
            diff = std::max(diff_n_normalized, diff_m_normalized);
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
    int anon_node, difference;
    uniqueVec = {};
    unique_nodes = 0;

    if (ged_matrix.size() != states.size()) {
        std::cerr << "Error: ged_matrix and states size mismatch!" << std::endl;
        return;
    }

    // Ged matrix
    clock_t t1 = clock();
    for(size_t node1 = 0; node1 < ged_matrix.size(); node1++){
        // Start: k=1
        anon_node = 1;
        // Check for equivalent nodes
        for(size_t node2 = 0; node2 < ged_matrix.size(); node2++){
            if(node1 == node2) continue;
            difference = ged_matrix[node1][node2];
            // Test for fuzzy equivalence: with and without perc.
            if((!perc && difference <= 1) || 
            (perc && difference <= max_diff)){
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

const void FuzzyAnon::print_ged(){
    for(auto row : ged_matrix){
        for(auto dist : row){
            std::cout<<dist<<", ";
        }
        std::cout<<std::endl;
    }
}

const void FuzzyAnon::print_statistics(){
    std::cout<<"Runtime: "<<runtime<<std::endl;
}

}// namespace teexgraph