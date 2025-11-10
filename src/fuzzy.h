#pragma once

#include<ctime>
#include <teexgraph/BDGraph.h>
#include <teexgraph/Timer.h>
#include <cmath>
#include "optianon.h"

#define k 2
#define DIFF_MAX_NORMALIZED 100
class GraphState;

namespace teexgraph {
class FuzzyAnon{

    private:
        void computeGED();  // Compute GED
        GraphState *Gs;     // Node states
        std::vector< std::vector<int> > ged_matrix; // GED matrix based on GS.states
        float runtime;      // Total runtime spent on fuzzy and updates
        int max_diff;       // Maximum difference
        bool perc;          // Fuzzy param: True, use perc. False, use distance
        int unique_nodes;   // Nr. unique nodes
        std::vector<bool> uniqueVec;

    public:
        // Compute fuzzy anon based on GS_.states with phi=max_idff_
        FuzzyAnon(GraphState *Gs_, int max_diff_, const bool perc_) : Gs(Gs_){
            runtime = 0.0;
            uniqueVec = {};
            max_diff = max_diff_;
            perc = perc_;
            computeGED();
            compute_fuzzy_anon();
        };

        void compute_fuzzy_anon();          // Computes fuzzy anonymity
        void update_fuzzy_anon();           // Update based on new states in Gs
        const int get_fuzzy_uniquenodes();  // Returns nr. fuzzy unique nodes
        const std::vector<bool> get_uniqueVec(); // Returns vector indicating 
                                            // whether node i is unique
        const void print_ged();  // Print the ged matrix
        const void print_statistics();      // Print runtime
};

}// namespace teexgraph
