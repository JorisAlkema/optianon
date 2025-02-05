/*
 * optiAnon --- by Frank Takes --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#pragma once

#include <teexgraph/BDGraph.h>
#include <teexgraph/Timer.h>
#include <vector>
#include <map>
#include <unordered_set>
#include <set>
#include <utility>
namespace teexgraph {

struct EP {
  	std::vector<std::pair<int, int>> states;
    std::map<std::pair<int, int>, int> stateCount;  	
  	std::vector<bool> unique;
  	int uniqueNodes;	
  	
  	EP(const int n) {
		states.reserve(n);
		unique.reserve(n);
		uniqueNodes = 0;
	} // EP constructor

};

void 				printSolution(Graph &, std::vector<std::unordered_set<int>>);
void 				startOptiAnon(Graph &, const double);
std::pair<int,int> 	egoState(const int, Graph &,std::vector< std::unordered_set<int> > &);
int 				uniqueNodes(
						Graph &, 
						std::vector< std::unordered_set<int> > &, 
						EP &, 
						std::vector<std::pair<int, int>> &, 
						int, int);
}

