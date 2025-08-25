/*
 * optiAnon --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include "optianon.h"
#include <iostream>

using namespace std;

namespace teexgraph {

// compute the ego state of node i
pair<int, int> GraphState::computeEgoState(const int i, Graph & G) {

    pair<int, int> egostate;
    const auto& neighbors_i = G.neighbors(i); // cache the neighbors of i
    egostate.first = neighbors_i.size() + 1 - deletedEdges[i].size();
    egostate.second = 0;

    vector<bool> egomask(G.nodes(Scope::FULL), false);
    
    for (const auto& neighbor : neighbors_i) {
        if (!deletedEdges[i].count(neighbor)) {
            egomask[neighbor] = true;
        }
    }

    for (const auto& neighbor : neighbors_i) {
        if (egomask[neighbor]) {
            egostate.second += 1;
            const auto& neighbors_j = G.neighbors(neighbor); 
            for (const auto& neighbor_j : neighbors_j) {
                if (!deletedEdges[neighbor].count(neighbor_j)) {
					// Count edge between neighbors in one direction
                    if (egomask[neighbor_j] && neighbor < neighbor_j) {
                        egostate.second++;
                    }
                }
            }
        }
    }
	
	evals++;
    return egostate;
} // computeEgoState

GraphState::GraphState(const int n) {
	states.reserve(n);
	unique.reserve(n);
	deletedEdges.resize(n); // must be resize() rather than reserve due to type
	uniqueNodes = -1;
	evals = 0;
	nrDeleted = 0;
} // graphState constructor

int GraphState::getUniqueness(Graph & G) {
	if(uniqueNodes == -1) {
		recomputeUniqueness(G, -1, -1);
	}
	return uniqueNodes;
} // getUniqueness

void GraphState::deleteEdge(int & ego, int & neighbor, Graph & G) { 
	deletedEdges[ego].insert(neighbor);
    deletedEdges[neighbor].insert(ego);
	nrDeleted++;
    recomputeUniqueness(G, neighbor, ego);
	// fuzzy update
} // deleteEdge

void GraphState::unDeleteEdge(int & ego, int & neighbor, Graph & G) { 
	deletedEdges[ego].erase(neighbor);
	deletedEdges[neighbor].erase(ego);
	nrDeleted--;
    recomputeUniqueness(G, neighbor, ego);
	// fuzzy update
} // unDeleteEdge

int GraphState::recomputeUniqueness(Graph & G, int modifiedA = -1, int modifiedB = -1) {

    vector<bool> modifiedmask(G.nodes(Scope::FULL), false);
    // TODO: alter to also update fuzzy
	// fetch vicinity of modifiedA and modifiedB
	if(modifiedA != -1) {
	 	modifiedmask[modifiedA] = true;
	 	modifiedmask[modifiedB] = true;	 	

		const auto& neighborsA = G.neighbors(modifiedA);
		const auto& neighborsB = G.neighbors(modifiedB);

		for (const auto& neighbor : neighborsA) {
		    if (deletedEdges[modifiedA].find(neighbor) == deletedEdges[modifiedA].end())  {
		    	modifiedmask[neighbor] = true;
		    }
		}

		for (const auto& neighbor : neighborsB) {
		    if (deletedEdges[modifiedB].find(neighbor) == deletedEdges[modifiedB].end()) {
		        modifiedmask[neighbor] = true;
		    }
		}
		// TODO possible optimization: investigate if here instead iterating only over modified nodes, decreasing previous statecount, recomputing and increasing new stateCount, is faster?
		stateCount.clear();		
	    for (int i = 0; i < G.nodes(Scope::FULL); i++) {       	
		    if(modifiedmask[i]) 
		    	states[i] = computeEgoState(i, G);
		    stateCount[states[i]]++;    
		}		
	}
	else {
		states.resize(G.nodes(Scope::FULL));
		stateCount.clear();	
	    for (int i = 0; i < G.nodes(Scope::FULL); i++) { 
	    	states[i] = computeEgoState(i, G);
	        stateCount[states[i]]++;    
	    }
    }

	// use stateCount to derive who is unique; 
	// TODO possible optimization: could also store who we have per class and update that on the fly to prevent the loop
	uniqueNodes = 0;
	unique.assign(G.nodes(Scope::FULL), 0);  
  	for(int i=0; i<G.nodes(Scope::FULL); i++) {		
  		if(stateCount[states[i]] == 1) {
  			unique[i] = 1;
  			uniqueNodes++;
  		} // if
  	} // for
  	return uniqueNodes;
} // recomputeUniqueness

bool GraphState::isEdgeDeleted(int & ego, int & neighbor) {
	return deletedEdges[ego].find(neighbor) != deletedEdges[ego].end();
} // isEdgeDeleted

const long GraphState::getEvals() {
	return evals;
} // getEvals

const void GraphState::print_states(){
	std::cout<<"States: ";
	for(auto it : stateCount){
		std::cout<<"["<<it.first.first<<", "<<it.first.second<<", "<< it.second<<"], ";
	}
	std::cout<<std::endl;
}

} // namespace teexgraph
