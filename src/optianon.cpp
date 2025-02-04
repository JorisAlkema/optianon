/*
 * optiAnon --- by Frank Takes --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include "optianon.h"
#include <iostream>

using namespace std;

namespace teexgraph {

// compute the ego state of node i
pair<int, int> egoState(const int i, Graph & G, vector< unordered_set<int> > & deletedEdges) {

    pair<int, int> egostate;
    const auto& neighbors_i = G.neighbors(i); // Cache the neighbors of i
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

    return egostate;
}


int uniqueNodes(Graph & G, vector< unordered_set<int> > & deletedEdges, EP & ep, int modifiedA = -1, int modifiedB = -1) {

    vector<bool> modifiedmask(G.nodes(Scope::FULL), false);
    
	// fetch vicinity of modifiedA and modifiedB
	if(modifiedA != -1) {
	 	modifiedmask[modifiedA] = true;
	 	modifiedmask[modifiedB] = true;	 	

		const auto& neighborsA = G.neighbors(modifiedA);
		const auto& neighborsB = G.neighbors(modifiedB);

		for (const auto& neighbor : neighborsA) {
		    if (deletedEdges[modifiedA].find(neighbor) == deletedEdges[modifiedA].end()) 
		    	modifiedmask[neighbor] = true;
		}

		for (const auto& neighbor : neighborsB) {
		    if (deletedEdges[modifiedB].find(neighbor) == deletedEdges[modifiedB].end()) 
		        modifiedmask[neighbor] = true;
		}
	}
	
	
    ep.stateCount.clear();
    // Update states for all nodes and update stateCount
    for (int i = 0; i < G.nodes(Scope::FULL); i++) {
        if(modifiedmask[i] || modifiedA == -1) 
        	ep.states[i] = egoState(i, G, deletedEdges);
        ep.stateCount[ep.states[i]]++;    
    }
    
	// use stateCount to derive who is unique; could also store who we have per class and update that on the fly to prevent the loop here
	ep.uniqueNodes = 0;
	ep.unique.assign(G.nodes(Scope::FULL), 0);  
  	for(int i=0; i<G.nodes(Scope::FULL); i++) {		
  		if(ep.stateCount[ep.states[i]] == 1) {
  			ep.unique[i] = 1;
  			ep.uniqueNodes++;
  		} // if
  	} // for
  	
  	return ep.uniqueNodes;
}

void printSolution(Graph & G, std::vector<std::unordered_set<int>> deletedEdges) {
	for (int ego=0; ego<(signed)deletedEdges.size(); ego++) {
		for (int alter : deletedEdges[ego])
			cout << G.revMapNode(ego) << '\t' << G.revMapNode(alter) << endl;
	}
}

// optimize anonymity given an input graph G
void startOptiAnon(Graph & G) {

	// initialize a timer that you can click() to see progressed time
	Timer T;
	T.click();

	// initialize relevant variables
	std::vector<std::unordered_set<int>> deletedEdges(G.nodes(Scope::FULL));
	EP ep(G.nodes(Scope::FULL));

	
	// get initial uniqueness
	double uniqueness = uniqueNodes(G, deletedEdges, ep); 

	// stopping criteria
	int targetUniqueness = 0; // uniqueness / 10; // G.nodes(Scope::FULL) * 0.05;
	int budget = (long)G.edges(Scope::FULL);// * 0.05; // G.edges(Scope::FULL)+1; //
	
	// starting info
	cerr << "Nodes: "	<< G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL) << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " << (double)uniqueness / (double)G.nodes(Scope::FULL) << '\t' << endl;
	
	T.click();	
	
	// keep track of best
	double bestUniqueness = uniqueness;	
	int globalBestUniqueness = uniqueness;	
	std::vector<std::unordered_set<int>> bestDeletedEdges, globalBestDeletedEdges;
	
	// this is BEST FIRST SEARCH
	int its = 0, evals = 0;//, bestA, bestB;
	while(globalBestUniqueness > targetUniqueness && its < budget) { 
		its++;
		bestUniqueness = G.nodes(Scope::FULL)+1;	
		
		// for each node, consider removing each of its neighbors, and compute the resulting uniqueness
	  	for(int ego=0; ego<G.nodes(Scope::FULL); ego++) {		
            const auto& neighbors_ego = G.neighbors(ego);  // cache neighbors to avoid redundant lookups
            
            for (int j=0; j<(signed)neighbors_ego.size(); j++) {
            	int neighbor = G.neighbors(ego)[j];
                if (ego < neighbor && deletedEdges[ego].find(neighbor) == deletedEdges[ego].end()) {

                    // delete the edge
                    deletedEdges[ego].insert(neighbor);
                    deletedEdges[neighbor].insert(ego);

                    // compute new uniqueness
                    double newUniqueness = uniqueNodes(G, deletedEdges, ep, ego, neighbor);
                    if(newUniqueness <= uniqueness) {
                    
                    	// "unique"
                    	/*if(ep.unique[ego])
                    		newUniqueness -= 0.1;
                    	if(ep.unique[neighbor])
                    		newUniqueness -= 0.1;  
                    	*/
                    	
                    	// "max degree"
                    	//newUniqueness -= (long)G.neighbors(ego).size() / 100.0;
                    	//newUniqueness -= (long)G.neighbors(neighbor).size() / 100.0;                    	
                    }
                    evals++;                    
                    
                    // see if this solution is better than the current best, and update if needed
                    if (newUniqueness < bestUniqueness) {
                        bestUniqueness = newUniqueness;
                        bestDeletedEdges = deletedEdges;
                        //bestA = ego; 
                        //bestB = neighbor;
                        if((int)(bestUniqueness+0.5) < globalBestUniqueness)
                        	globalBestUniqueness = bestUniqueness;
                    }

                    // undo deletion
                    deletedEdges[ego].erase(neighbor);
                    deletedEdges[neighbor].erase(ego);
                    uniqueness = uniqueNodes(G, deletedEdges, ep, ego, neighbor);
                    evals++;                    
                }
            }
		} // for
		deletedEdges = bestDeletedEdges;
		//deletedEdges[bestA].insert(bestB);
		//deletedEdges[bestB].insert(bestA);	
		uniqueness = uniqueNodes(G, deletedEdges, ep);//, ego, neighbor);
		evals++;
	  	
	  	// status update
	  	clog << its << '\t' << evals << '\t' 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)-2*its << '\t'
	  	//<< "uniqueness: " 
	  	<< bestUniqueness << '\t' << globalBestUniqueness << '\t'
	  	<< (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) << '\t' 
	  	<< endl;			
	  	
	  	// print degree of unique nodes
	  	/*
	  	for(int i=0; i<(signed)ep.unique.size(); i++)
	  		if(ep.unique[i])
	  			cerr << i << " (" << G.neighbors(i).size() << ", " << deletedEdges[i].size() << ") ";
	  	cerr << endl;
	  	*/	  	
	  	
	} // while
	
	T.click();		
	
	cerr << "Iterations, evaluations and global best value: ";
	clog << its << '\t' << evals << '\t' << globalBestUniqueness << endl;
	
	printSolution(G, deletedEdges);
	
} // void startOptiAnon

} // namespace teexgraph
