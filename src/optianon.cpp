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
                    if (egomask[neighbor_j]) {
                        egostate.second += 1;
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
    recomputeUniqueness(G, neighbor, ego);
} // deleteEdge

void GraphState::unDeleteEdge(int & ego, int & neighbor, Graph & G) { 
	deletedEdges[ego].erase(neighbor);
	deletedEdges[neighbor].erase(ego);
    recomputeUniqueness(G, neighbor, ego);
} // unDeleteEdge

int GraphState::recomputeUniqueness(Graph & G, int modifiedA = -1, int modifiedB = -1) {

    vector<bool> modifiedmask(G.nodes(Scope::FULL), false);
    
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

long GraphState::getEvals() {
	return evals;
} // getEvals

// optimize anonymity given an input graph G
void startOptiAnon(Graph & G, double budget_percentage = -1) {

	// initialize a timer that you can click() to see progressed time
	Timer T;
	T.click();

	// initialize relevant variables
	GraphState Gs(G.nodes(Scope::FULL));

	// get initial uniqueness
	double uniqueness = Gs.getUniqueness(G); 

	// stopping criteria
	int targetUniqueness = 0; 								// full anonymization
	// int targetUniqueness = G.nodes(Scope::FULL) * 0.05;	// partial anonymization
	int budget = (long)G.edges(Scope::FULL);
	if(budget_percentage != -1) {
		if(budget_percentage >= 1) 
			budget = budget_percentage;
		else
			budget *= budget_percentage/2;
	}
	
	// starting info
	cerr << "Nodes: "	<< G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL)/2 << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " 
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << '\t' << endl;
	
	T.click();	
	
	// keep track of best
	int bestUniqueness = uniqueness;	
	int globalBestUniqueness = uniqueness;	
	
	// this is BEST FIRST SEARCH
	int its = 0, bestA = -1, bestB = -1;
	while(globalBestUniqueness > targetUniqueness && its < budget) { 
		its++;
		bestUniqueness = G.nodes(Scope::FULL)+1;	
		
		// for each node, consider removing each of its neighbors, and compute the resulting uniqueness
	  	for(int ego=0; ego<G.nodes(Scope::FULL); ego++) {		
            const auto& neighbors_ego = G.neighbors(ego);  // cache neighbors to avoid redundant lookups
            
            for (int j=0; j<(signed)neighbors_ego.size(); j++) {
            	int neighbor = G.neighbors(ego)[j];
                if (ego < neighbor && !Gs.isEdgeDeleted(ego, neighbor)) {

                    // delete the edge
                    Gs.deleteEdge(ego, neighbor, G);

                    // compute new uniqueness
                    int newUniqueness = Gs.getUniqueness(G);
                    
                    // see if this solution is better than the current best, and update if so
                    if (newUniqueness < bestUniqueness) {
                        bestUniqueness = newUniqueness;
                        bestA = ego; 
                        bestB = neighbor;
                        if(bestUniqueness < globalBestUniqueness)
                        	globalBestUniqueness = bestUniqueness;
                    }

                    // undo deletion
                    Gs.unDeleteEdge(ego, neighbor, G);
                    uniqueness = Gs.getUniqueness(G);
                    
                }
            }
		} // for
		Gs.deleteEdge(bestA, bestB, G);
		uniqueness = Gs.getUniqueness(G);
	  	
	  	// status update to screen
	  	clog << its << '\t' << Gs.getEvals() << '\t' 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)-2*its << '\t'
	  	//<< "uniqueness: " 
	  	<< bestUniqueness << '\t' << globalBestUniqueness << '\t'
	  	<< (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) << '\t' 
	  	<< endl;	
	  	
	  	// output line listing edge that was deleted
	  	cout <<	G.revMapNode(bestA) << '\t' << G.revMapNode(bestB) 
	  		 << '\t' << bestUniqueness << '\t' << globalBestUniqueness 
	  		 << '\t' << (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) << endl;
	  	  	
	} // while
	
	cerr << "Iterations, evaluations and global best value: ";
	clog << its << '\t' << Gs.getEvals() << '\t' << globalBestUniqueness << endl;
	
} // void startOptiAnon

} // namespace teexgraph
