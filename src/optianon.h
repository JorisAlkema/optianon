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
namespace teexgraph {

class GraphState {

	public: 
		GraphState(const int);
		int getUniqueness(Graph & G);							// get quality of current solution
		void deleteEdge(int &, int &, Graph & G);				// do move
		void unDeleteEdge(int &, int &, Graph & G);				// undo move
		bool isEdgeDeleted(int &, int &);						// check if a move has been done
		long getEvals();										// get number of evals

		
	private:
		int recomputeUniqueness(Graph &, int, int);				// should be done after each move
		std::pair<int,int> computeEgoStateSlow(const int, Graph &);	// full computation

		// NEW: helper for triangles
    	int collectCommonNeighbors(int u, int v, Graph &G, std::vector<int> &out);
				
		std::vector< std::unordered_set<int> > deletedEdges;	// record of moves done
	  	std::vector<std::pair<int, int>> states;				// internal state of each node
		std::map<std::pair<int, int>, int> stateCount;  		// number of occurences of each state
		std::vector<bool> unique;								// could be local, but might be handy later for search

		std::vector<int> deg_live;   							// current degree, ignoring deleted edges
    	std::vector<int> tri_live;   							// current #triangles a node participates in

    															// scratch for common-neighbor computations
    	std::vector<int> mark;
    	int mark_token;
		
		int uniqueNodes;										// quality of current solution	
		long evals;												// how many node state computations done?
};


void greedySearch(Graph &, const double);

}

