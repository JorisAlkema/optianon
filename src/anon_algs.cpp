#include "anon_algs.h"

namespace teexgraph {

// optimize anonymity given an input graph G
void greedySearch(Graph & G, double budget_percentage = -1) {

	// initialize a timer that you can click() to see progressed time
	Timer T;
    float runtime = 0.0;
	T.click();

	int max_diff = 1;
	bool perc = true;
	// initialize relevant variables
	GraphState Gs(G.nodes(Scope::FULL));
	auto states = Gs.get_states();

	// get initial uniqueness
	double uniqueness = Gs.getUniqueness(G);
    int fuzzy_uniqueness;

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
	
	// starting info
	cerr << "Nodes: "	<< G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL)/2 << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " 
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << '\t'
        << "Starting fuzzy uniqueness: " << fuzzy_uniqueness << " / " 
	  	<< (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << '\t' << endl;
	clog <<"#its\t#evals\t#edges_left\t#bestuniquenes\t#global_best_uniquenes\tglobal_best_uniquenes"<<endl;
	cout<<"del\tsrc\ttarget\t#uniquenes\t#uniquenessbest\tuniquenesbest"<< endl;
	
	T.click();
	
	// keep track of best
	int bestUniqueness = uniqueness;	
	int globalBestUniqueness = uniqueness;	
	
	// this is GREEDY SEARCH
	int its = 0, bestA = -1, bestB = -1;
	while(globalBestUniqueness > targetUniqueness && its < budget) { 
		its++;
		bestUniqueness = G.nodes(Scope::FULL)+1;	
		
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
					if(max_diff > 0){
						Fuzzy.update_fuzzy_anon();
						newUniqueness = (float)Fuzzy.get_fuzzy_uniquenodes();
					}
                    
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
                    
                }
            }
		} // for

		Gs.deleteEdge(bestA, bestB, G);
		uniqueness = Gs.getUniqueness(G);
	  	if(max_diff > 0){
			Fuzzy.update_fuzzy_anon();
			fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
		}
	  	// status update to screen
	  	clog << its << '\t' << Gs.getEvals() << '\t' 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)-2*its << '\t'
	  	//<< "uniqueness: " 
	  	<< bestUniqueness << '\t' << (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) << '\t' 
        << fuzzy_uniqueness << '\t' << (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << '\t'
        << globalBestUniqueness << '\t'
	  	<< endl;	
	  	
	  	// output line listing edge that was deleted
	  	cout <<	"del\t" <<G.revMapNode(bestA) << '\t' << G.revMapNode(bestB) 
	  		 << '\t' << bestUniqueness << '\t' << globalBestUniqueness 
	  		 << '\t' << (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) << endl;
	  	  	
	} // while
	
	cerr << "Iterations, evaluations and global best value: ";
	clog << its << '\t' << Gs.getEvals() << '\t' << globalBestUniqueness << endl;
    cerr << "Time fuzzy: ";
    Fuzzy.print_statistics();
	
} // void greedySearch
}// namespace teexgraph