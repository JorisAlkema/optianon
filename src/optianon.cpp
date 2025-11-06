/*
 * optiAnon --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include "optianon.h"
#include <iostream>

#include <cstdint>
#include <cstddef>
#ifdef OPT_AVX2
  #include <immintrin.h>  // AVX2 intrinsics
#endif

// u64 path ---
static inline uint64_t intersect_popcnt_u64(const uint64_t* a,
                                            const uint64_t* b,
                                            size_t n_words) {
    uint64_t sum = 0;
    for (size_t i = 0; i < n_words; ++i) {
        sum += (uint64_t)__builtin_popcountll(a[i] & b[i]);
    }
    return sum;
}

#ifdef OPT_AVX2
//AVX2 path
static inline uint64_t intersect_popcnt_avx2(const uint64_t* a,
                                             const uint64_t* b,
                                             size_t n_words) {
    uint64_t sum = 0;
    size_t i = 0;
    for (; i + 4 <= n_words; i += 4) {
        __m256i va = _mm256_loadu_si256((const __m256i*)(a + i));
        __m256i vb = _mm256_loadu_si256((const __m256i*)(b + i));
        __m256i vc = _mm256_and_si256(va, vb);
        sum += (uint64_t)__builtin_popcountll((uint64_t)_mm256_extract_epi64(vc, 0));
        sum += (uint64_t)__builtin_popcountll((uint64_t)_mm256_extract_epi64(vc, 1));
        sum += (uint64_t)__builtin_popcountll((uint64_t)_mm256_extract_epi64(vc, 2));
        sum += (uint64_t)__builtin_popcountll((uint64_t)_mm256_extract_epi64(vc, 3));
    }
	//handle remaining words that don't fit into a full AVX2 register
    for (; i < n_words; ++i) {
        sum += (uint64_t)__builtin_popcountll(a[i] & b[i]);
    }
    return sum;
}
#endif

//single call site switch
static inline uint64_t intersect_popcnt_words(const uint64_t* a,
                                              const uint64_t* b,
                                              size_t n_words) {
#ifdef OPT_AVX2
    return intersect_popcnt_avx2(a, b, n_words);
#else
    return intersect_popcnt_u64(a, b, n_words);
#endif
}


using namespace std;

namespace teexgraph {

// compute the ego state of node i
pair<int, int> GraphState::computeEgoState(const int i, Graph& G) {
    pair<int, int> egostate{0, 0};

    //cache neighbors of i
    const auto& neighbors_i = G.neighbors(i);

    // Build an ego mask as 64-bit words: one bit per node, set for live neighbors of i.
    const int N = G.nodes(Scope::FULL);
    const size_t n_words = (static_cast<size_t>(N) + 63) / 64;
    std::vector<uint64_t> egomask_words(n_words, 0ull);

    int deg_live_i = 0;
    for (const auto& nb : neighbors_i) {
        if (!deletedEdges[i].count(nb)) {
            egomask_words[static_cast<size_t>(nb) >> 6] |= (1ull << (nb & 63));
            ++deg_live_i;
        }
    }

    //first component: 1 + live degree of i
    egostate.first = 1 + deg_live_i;

    //start second component with edges from i to its live neighbors
    egostate.second = deg_live_i;

    //for each live neighbor u of i:
    //build a temporary bitset row of u's current (undeleted) neighbors,
    //then intersect with egomask_words to count neighbor-neighbor edges.
    std::vector<uint64_t> row(n_words, 0ull);
    for (const auto& u : neighbors_i) {
        if (deletedEdges[i].count(u)) continue;

        // zero the row
        for (auto& w : row) w = 0ull;

        const auto& nu = G.neighbors(u);
        for (const auto& v : nu) {
            if (!deletedEdges[u].count(v)) {
                row[static_cast<size_t>(v) >> 6] |= (1ull << (v & 63));
            }
        }

        //each neighbor-neighbor edge is counted twice across u and v
        egostate.second += static_cast<int>(intersect_popcnt_words(row.data(),
                                                                   egomask_words.data(),
                                                                   n_words));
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
void greedySearch(Graph & G, double budget_percentage = -1) {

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
	  	<< (double)uniqueness / (double)G.nodes(Scope::FULL) << '\t' << endl;
	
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
	  	
	  	// status update to screen
	  	clog << its << '\t' << Gs.getEvals() << '\t' 
	  	<< "edges left: " 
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
	
} // void greedySearch

} // namespace teexgraph
