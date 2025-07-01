#pragma once
#include "fuzzy.h"
#include <teexgraph/BDGraph.h>
#include <teexgraph/Timer.h>

namespace teexgraph {
    
void greedySearch(Graph &G, const double budget_percentage);

}// namespace teexgraph