#include "anon_algs.h"

namespace teexgraph {

// optimize anonymity given an input graph G
void greedySearch(Graph & G, double budget_percentage = -1) {

    float runtime = 0.0;
	clock_t time_start = clock();

	int max_diff = 1;
	bool perc = true;
    bool anon_fuzzy = true;

	// initialize relevant variables
	GraphState Gs(G.nodes(Scope::FULL));

	// get initial uniqueness
	double uniqueness = Gs.getUniqueness(G);
    double fuzzy_uniqueness;

	FuzzyAnon Fuzzy = FuzzyAnon(&Gs, max_diff, perc);
	if(max_diff > 0){
		fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
	}

	// stopping criteria
	int targetUniqueness = 0; 								// full anonymization
	// int targetUniqueness = G.nodes(Scope::FULL) * 0.05;	// partial anonymization
	
	int budget = (long)G.edges(Scope::FULL);				
	if(budget_percentage != -1) {
		if(budget_percentage >= 1) 
			budget = budget_percentage;						// fixed budget
		else
			budget *= budget_percentage/2;					// budget percentage 
	}

	runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	// starting info
	cerr<< "Nodes: "	<< G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL)/2 << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " 
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << ','
        << "Starting fuzzy uniqueness: " << fuzzy_uniqueness << " / " 
	  	<< (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << ',' 
        << runtime << endl;
	clog <<"#its,#evals,#edges_left,#bestuniquenes,frac.best_uniquenes,global_best_uniqueness"
         <<",#bestfuzzy_uniqueness,bestfuzzy_uniqueness,global_best_fuzzyuniquenes"<<endl;
	cout<<"del,src,target"<< endl;
	
	// keep track of best
	int bestUniqueness = uniqueness;	
	int globalBestUniqueness = uniqueness;
    int bestFuzzyUniqueness = fuzzy_uniqueness;
    int globalBestFuzzyUniqueness = fuzzy_uniqueness;
	
	// this is GREEDY SEARCH
	int its = 0, bestA = -1, bestB = -1;
    // Continue while not targetUniqueness, and budget left
	while(((!anon_fuzzy && globalBestUniqueness > targetUniqueness) || 
    (anon_fuzzy && globalBestFuzzyUniqueness > targetUniqueness)) && its < budget) { 
		its++;
		bestUniqueness = G.nodes(Scope::FULL)+1;	
		bestFuzzyUniqueness = G.nodes(Scope::FULL)+1;	
		
		// for each node, consider removing each of its neighbors, and compute the resulting uniqueness
	  	for(int ego=0; ego<G.nodes(Scope::FULL); ego++) {		
            const auto& neighbors_ego = G.neighbors(ego);  // cache neighbors to avoid redundant lookups
            
            for (int j=0; j<(signed)neighbors_ego.size(); j++) {
            	int neighbor = neighbors_ego[j];
                if (ego < neighbor && !Gs.isEdgeDeleted(ego, neighbor)) {

                    // delete the edge
                    Gs.deleteEdge(ego, neighbor, G);

                    // compute new uniqueness
                    int newUniqueness = Gs.getUniqueness(G);
                    int newFuzzyUniqueness;
					if(max_diff > 0){
						Fuzzy.update_fuzzy_anon();
						newFuzzyUniqueness = Fuzzy.get_fuzzy_uniquenodes();
					}
                    
                    // see if this solution is better than the current best, and update if so
                    // Algorithm is fuzzy if max_diff > 0
                    if ((max_diff <= 0 && newUniqueness < bestUniqueness) || 
                        (max_diff>0 && newFuzzyUniqueness < bestFuzzyUniqueness)) {
                        bestA = ego; 
                        bestB = neighbor;
                    }
                    // Update best and globalbest uniqueness
                    if(newUniqueness < bestUniqueness){
                        bestUniqueness = newUniqueness;
                        globalBestUniqueness = min(globalBestUniqueness, bestUniqueness);
                    }
                    if(max_diff > 0 && newFuzzyUniqueness < bestFuzzyUniqueness){
                        bestFuzzyUniqueness = newFuzzyUniqueness;
                        globalBestFuzzyUniqueness = min(globalBestFuzzyUniqueness, bestFuzzyUniqueness);
                    }

                    // undo deletion
                    Gs.unDeleteEdge(ego, neighbor, G);
                    
                }
            }
		} // forruntime

		Gs.deleteEdge(bestA, bestB, G);
		uniqueness = Gs.getUniqueness(G);
	  	if(max_diff > 0){
			Fuzzy.update_fuzzy_anon();
			fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
		}
	
	    runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	  	// status update to screen
	  	clog << its << ',' << Gs.getEvals() << ',' 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)-2*its << ','
	  	//<< "uniqueness: " 
	  	<< bestUniqueness << ',' << (double)bestUniqueness / (double)G.nodes(Scope::FULL) << ',' 
        << globalBestUniqueness << ','
        << fuzzy_uniqueness << ',' << (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << ','
        << globalBestFuzzyUniqueness << ',' << runtime 
        << endl;	
	  	
	  	// output line listing edge that was deleted
	  	cout <<	"del," <<G.revMapNode(bestA) << ',' << G.revMapNode(bestB) << endl;
	  	  	
	} // while
	
	runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	cerr << "Iterations, evaluations and global best value: ";
	clog << its << ',' << Gs.getEvals() << ',' << globalBestUniqueness 
    << runtime << endl;
    cerr << "Time fuzzy: ";
    Fuzzy.print_statistics();
	
} // void greedySearch
}// namespace teexgraph