#include "anon_algs.h"

namespace teexgraph {

struct EdgeUniqueness {
    int nodeA;
    int nodeB;
    int uniqueness;
    int sumUniqueEdge; // e.g., edge weight or another metric

    EdgeUniqueness(int a, int b, int u, int t)
        : nodeA(a), nodeB(b), uniqueness(u), sumUniqueEdge(t) {}
    // Comparison: first by uniqueness, then by tieBreaker
    bool operator>(const EdgeUniqueness& other) const {
        if (uniqueness != other.uniqueness)
            return uniqueness > other.uniqueness;
        return sumUniqueEdge < other.sumUniqueEdge;
    }
};

// optimize anonymity given an input graph G
void greedySearch(Graph & G, double budget_percentage = -1) {
    float runtime = 0.0;
	clock_t time_start = clock();

	// initialize relevant variables
	GraphState Gs(G.nodes(Scope::FULL));

	// get initial uniqueness
	double uniqueness = Gs.getUniqueness(G);
    double fuzzy_uniqueness;

	FuzzyAnon Fuzzy = FuzzyAnon(&Gs, phi, fuzzy_perc);
	if(phi > 0){
		fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
	}
	else fuzzy_uniqueness = uniqueness;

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
	cout<< "Nodes: " << G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL)/2 << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " 
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << '\n'
        << "Starting fuzzy uniqueness: " << fuzzy_uniqueness << " / " 
	  	<< (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << '\n' 
        << "Runtime: "<< runtime << endl;
	cout <<"#its, #evals, #edges_left, "
        << "#bestuniquenes, frac_best_uniquenes, #global_best_uniqueness, global_best_uniqueness, " 
        << "#bestfuzzy_uniqueness, bestfuzzy_uniqueness, #global_best_fuzzyuniquenes, global_best_fuzzyuniquenes, "
        << "runtime"<<endl;
	cout<< "del, src, target"<< endl;
	
	// keep track of bestanon_fuzzy
	int bestUniqueness = uniqueness;	
	int globalBestUniqueness = uniqueness;
    int bestFuzzyUniqueness = fuzzy_uniqueness;
    int globalBestFuzzyUniqueness = fuzzy_uniqueness;
	
	// this is GREEDY SEARCH
	int its = 0, bestA = -1, bestB = -1;
    std::map<std::pair<int, int>, int> edge_vals;
    // Continue while not targetUniqueness, and budget left
	while(((!fuzzy_perc && globalBestUniqueness > targetUniqueness) || 
    (fuzzy_perc && globalBestFuzzyUniqueness > targetUniqueness)) && its < budget) { 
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
					if(phi > 0){
						Fuzzy.update_fuzzy_anon();
						newFuzzyUniqueness = Fuzzy.get_fuzzy_uniquenodes();
                        // Place solution in priority queue
					}

                    // see if this solution is better than the current best, and update if so
                    // Algorithm is fuzzy if phi > 0
                    if ((phi <= 0 && newUniqueness < bestUniqueness) || 
                        (phi>0 && newFuzzyUniqueness < bestFuzzyUniqueness)) {
                        bestA = ego; 
                        bestB = neighbor;
                    }
                    // Update best and globalbest uniqueness
                    if(newUniqueness < bestUniqueness){
                        bestUniqueness = newUniqueness;
                        globalBestUniqueness = min(globalBestUniqueness, bestUniqueness);
                    }
                    if(phi > 0 && newFuzzyUniqueness < bestFuzzyUniqueness){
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
	  	if(phi > 0){
			Fuzzy.update_fuzzy_anon();
			fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
		}
		else uniqueness = fuzzy_uniqueness;

	    runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	  	// status update to screen
	  	clog << its << ", " << Gs.getEvals() << ", " 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)/2-its << ", "
	  	//<< "uniqueness: " 
	  	<< bestUniqueness << ", " << (double)bestUniqueness / (double)G.nodes(Scope::FULL) << ", " 
        << globalBestUniqueness << ", " << (double)globalBestUniqueness / (double)G.nodes(Scope::FULL) <<", "
        << fuzzy_uniqueness << ", " << (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << ", "
        << globalBestFuzzyUniqueness<< ", " << (double)globalBestFuzzyUniqueness / (double)G.nodes(Scope::FULL)
        << ", " << runtime 
        << endl;	
	  	
	  	// output line listing edge that was deleted
	  	cout <<	"del, " <<G.revMapNode(bestA) << ", " << G.revMapNode(bestB) << endl;
	  	  	
	} // while
	
	runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	cout << "Iterations, evaluations, global best value: ";
	cout << its << ", " << Gs.getEvals() << ", " << globalBestUniqueness 
    << runtime << endl;
    cout << "Time fuzzy: ";
    Fuzzy.print_statistics();
	
} // void greedySearch


void greedySearchRc(Graph & G, double budget_percentage = -1, const int recompute_gap=1) {
    float runtime = 0.0;
	clock_t time_start = clock();

	// initialize relevant variables
	GraphState Gs(G.nodes(Scope::FULL));

	// get initial uniqueness
	int uniqueness = Gs.getUniqueness(G);
    int fuzzy_uniqueness = G.nodes(Scope::FULL);

	FuzzyAnon Fuzzy = FuzzyAnon(&Gs, phi, fuzzy_perc);
	if(phi > 0){
		fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
	}
	else fuzzy_uniqueness = uniqueness;

	// stopping criteria
	int targetUniqueness = 0; 								// full anonymization
	// int targetUniqueness = G.nodes(Scope::FULL) * 0.05;	// partial anonymization
	
	int budget = (long)G.edges(Scope::FULL) / 2;				
	if(budget_percentage != -1) {
		if(budget_percentage >= 1) 
			budget = budget_percentage;						// fixed budget
		else
			budget *= budget_percentage/2;					// budget percentage 
	}

    // Determine unique nodes
    auto uniqueVec = Gs.getUniqueVec();

	runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	// starting info
	cout<< "Nodes: "	<< G.nodes(Scope::FULL) << '\n'
	 	<< "Edges: " << G.edges(Scope::FULL)/2 << '\n'
	  	<< "Self-edges: " << G.selfEdges(Scope::FULL) << '\n'
	  	<< "Target uniqueness: " << targetUniqueness << '\n' 	  	
	  	<< "Budget: " << budget << '\n' 	  		  	
	  	<< "Starting uniqueness: " << uniqueness << " / " 
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << '\n'
        << "Starting fuzzy uniqueness: " << fuzzy_uniqueness << " / " 
	  	<< (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << '\n' 
        << "Runtime: "<< runtime << endl;
	cout <<"#its, #evals, #edges_left, "
        << "#bestuniquenes, frac_best_uniquenes, #global_best_uniqueness, global_best_uniqueness, " 
        << "#bestfuzzy_uniqueness, bestfuzzy_uniqueness, #global_best_fuzzyuniquenes, global_best_fuzzyuniquenes, "
        << "runtime"<<endl;
	cout<< "del, src, target"<< endl;
	
    int globalBestUniqueness = uniqueness;
    int globalBestFuzzyUniqueness = fuzzy_uniqueness;
	bool unique1, unique2;
	// this is GREEDY SEARCH
	int its = 0, nr_delete = recompute_gap;
    // Store edges and uniqueness each iteration
    std::priority_queue<EdgeUniqueness, std::vector<EdgeUniqueness>, std::greater<EdgeUniqueness>> pq_edges;
    // Continue while not targetUniqueness, and budget left
	while(((!fuzzy_anon && uniqueness > targetUniqueness) || 
    (fuzzy_anon && fuzzy_uniqueness > targetUniqueness)) && Gs.getNrDeleted() < budget) {
        if(Gs.getNrDeleted() + recompute_gap > budget){
            nr_delete = budget - Gs.getNrDeleted();
        }
		its++;
        pq_edges = {};
        uniqueVec = Gs.getUniqueVec();
		auto states = Gs.get_states();
		// for each node, consider removing each of its neighbors, and compute the resulting uniqueness
	  	for(int ego=0; ego<G.nodes(Scope::FULL); ego++) {		
            const auto& neighbors_ego = G.neighbors(ego);  // cache neighbors to avoid redundant lookups
            unique1 = uniqueVec[ego];
			// TODO: optional optimization; do not delete edges disconnecting a node
			//if(neighbors_ego.size() == 1) continue;
            for (int j=0; j<(signed)neighbors_ego.size(); j++) {
            	int neighbor = neighbors_ego[j];
                unique2 = uniqueVec[neighbor];
                if (ego < neighbor && !Gs.isEdgeDeleted(ego, neighbor)) {

                    // delete the edge
                    Gs.deleteEdge(ego, neighbor, G);

                    // compute new uniqueness
                    int newUniqueness = Gs.getUniqueness(G);
                    int sum_unique = unique1 + unique2;
					if(phi > 0){
						Fuzzy.update_fuzzy_anon();
						int newFuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
                        // Place solution in priority queue
                        pq_edges.emplace(ego, neighbor, newFuzzy_uniqueness, sum_unique);
					}
                    else{
                        pq_edges.emplace(ego, neighbor, newUniqueness, sum_unique);
                    }
                    // undo deletion
                    Gs.unDeleteEdge(ego, neighbor, G);
                }
            }
		} // forruntime

        // Delete edges
        for(int i =0; i<nr_delete && !pq_edges.empty(); i++){
            auto edge_val = pq_edges.top();
            pq_edges.pop();
  			Gs.deleteEdge(edge_val.nodeA, edge_val.nodeB, G);
          	// output line listing edge that was deleted
  	    	cout <<	"del, " <<edge_val.nodeA << ", " << edge_val.nodeB << ": "<< edge_val.uniqueness<< ", "<< edge_val.sumUniqueEdge<<endl;;
		}
		
        uniqueness = Gs.getUniqueness(G);
	  	if(phi > 0){
			Fuzzy.update_fuzzy_anon();
			fuzzy_uniqueness = Fuzzy.get_fuzzy_uniquenodes();
		}
		else fuzzy_uniqueness = uniqueness;
        globalBestFuzzyUniqueness = min(globalBestFuzzyUniqueness, fuzzy_uniqueness);
        globalBestUniqueness = min(globalBestUniqueness, uniqueness);
	
	    runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	  	
        // status update to screen
	  	cout << "Status, "<< its << ", " << Gs.getEvals() << ", " 
	  	//<< "edges left: " 
	  	<< G.edges(Scope::FULL)/2-Gs.getNrDeleted() << ", "
        //uniqueness
	  	<< uniqueness <<", "<< (double)uniqueness / (double)G.nodes(Scope::FULL) <<", "
        << globalBestUniqueness << ", " << (double)globalBestUniqueness / (double)G.nodes(Scope::FULL)<<", "
        << fuzzy_uniqueness << ", " << (double)fuzzy_uniqueness / (double)G.nodes(Scope::FULL) << ", "
        << globalBestFuzzyUniqueness <<", "<< (double)globalBestFuzzyUniqueness / (double)G.nodes(Scope::FULL)
        << ", " << runtime 
        << endl;
		//Gs.print_states();
	  	  	
	} // while
	
	runtime = (double)(clock() - (double)time_start)/CLOCKS_PER_SEC;
	cout << "Iterations, evaluations, global best value: ";
	cout << its << ", " << Gs.getEvals() <<", " << globalBestUniqueness <<", "
	<<globalBestFuzzyUniqueness << runtime << endl;
    cout << "Time fuzzy: ";
    Fuzzy.print_statistics();
} // void greedySearch

}// namespace teexgraph