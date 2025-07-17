/*
 * optiAnon --- https://github.com/franktakes/optianon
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
#include "fuzzy.h"
#include <cmath>
using namespace std;

namespace teexgraph {

class GraphState {

	public: 
		GraphState(const int);
		int getUniqueness(Graph & G);							// get quality of current solution
		void deleteEdge(int &, int &, Graph & G);				// do move
		void unDeleteEdge(int &, int &, Graph & G);				// undo move
		bool isEdgeDeleted(int &, int &);						// check if a move has been done
		const long getEvals();										// get number of evals
		const long getNrDeleted(){return nrDeleted;};
		const std::vector<std::pair<int, int>> get_states(){return states;};
		const std::vector<bool> getUniqueVec(){return unique;};
		const void print_states();
	private:
		int recomputeUniqueness(Graph &, int, int);				// should be done after each move
		std::pair<int,int> computeEgoState(const int, Graph &);	// used in recomputation
		std::vector< std::unordered_set<int> > deletedEdges;	// record of moves done
	  	std::vector<std::pair<int, int>> states;				// internal state of each node
		std::map<std::pair<int, int>, int> stateCount;  		// number of occurences of each state
		std::vector<bool> unique;								// could be local, but might be handy later for search
		
		int uniqueNodes;										// quality of current solution	
		long evals;												// how many node state computations done?
		long nrDeleted;										    // how many edges are deleted
};

}// namespace teexgraph

