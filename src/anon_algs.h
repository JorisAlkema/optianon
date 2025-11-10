#pragma once
#include "fuzzy.h"
#include <teexgraph/BDGraph.h>
#include <teexgraph/Timer.h>

#define LOW_UNIQUENESS 20

extern bool fuzzy_anon;
extern int phi;
extern bool fuzzy_perc;
extern bool print_states;

namespace teexgraph {
    
void greedySearch(Graph &G, const double budget_percentage, const int recompute_gap);

}// namespace teexgraph