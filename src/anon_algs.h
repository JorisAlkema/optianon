#pragma once
#include "fuzzy.h"
#include <teexgraph/BDGraph.h>
#include <teexgraph/Timer.h>

extern bool fuzzy_anon;
extern int phi;
extern bool fuzzy_perc;

namespace teexgraph {
    
void greedySearch(Graph &G, const double budget_percentage);
void greedySearchRc(Graph &G, const double budget_percentage, const int recompute_gap);

}// namespace teexgraph