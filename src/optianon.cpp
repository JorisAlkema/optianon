/*
 * optiAnon --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include "optianon.h"
#include <iostream>
#include <algorithm>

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

// Helper: collect live common neighbors of u and v.
int GraphState::collectCommonNeighbors(int u,
                                       int v,
                                       Graph &G,
                                       std::vector<int> &out) {
    out.clear();

    const auto &nu = G.neighbors(u);
    const auto &nv = G.neighbors(v);

    // bump the mark token; if it overflows, reset the marks
    if (++mark_token == 0) {
        std::fill(mark.begin(), mark.end(), 0);
        mark_token = 1;
    }

    // Mark live neighbors of u
    for (int x : nu) {
        if (x == v) continue;
        if (deletedEdges[u].count(x)) continue; // skip deleted (u,x)
        mark[x] = mark_token;
    }

    int cnt = 0;
    // Collect live neighbors of v that were also neighbors of u
    for (int y : nv) {
        if (y == u || y == v) continue;
        if (deletedEdges[v].count(y)) continue; // skip deleted (v,y)
        if (mark[y] == mark_token) {
            out.push_back(y);
            ++cnt;
        }
    }

    return cnt;
} // collectCommonNeighbors

// SLOW: Complete computation from the graph using bitsets/popcnt, used at initialization
std::pair<int, int> GraphState::computeEgoStateSlow(const int i, Graph& G) {
    std::pair<int, int> egostate{0, 0};

    const auto& neighbors_i = G.neighbors(i);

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

    egostate.first = 1 + deg_live_i;

    std::vector<uint64_t> row(n_words, 0ull);
    uint64_t nn_pair_count = 0;
    for (const auto& u : neighbors_i) {
        if (deletedEdges[i].count(u)) continue;

        std::fill(row.begin(), row.end(), 0ull);

        const auto& nu = G.neighbors(u);
        for (const auto& v : nu) {
            if (!deletedEdges[u].count(v)) {
                row[static_cast<size_t>(v) >> 6] |= (1ull << (v & 63));
            }
        }

        nn_pair_count += intersect_popcnt_words(
            egomask_words.data(), row.data(), n_words
        );
    }

    // nn_pair_count = 2 * T_i  → triangles_i = T_i
    int triangles_i = static_cast<int>(nn_pair_count / 2);

    // Represent as (1 + d_i, d_i + T_i)
    egostate.second = deg_live_i + triangles_i;

    evals++;
    return egostate;
}


// Recompute uniqueness after a move involving modifiedA and modifiedB
int GraphState::recomputeUniqueness(Graph & G, int modifiedA, int modifiedB) {
    const int N = G.nodes(Scope::FULL);

    std::vector<bool> modifiedmask(N, false);

    if (modifiedA != -1) {

        modifiedmask[modifiedA] = true;
        modifiedmask[modifiedB] = true;

        const auto &neighborsA = G.neighbors(modifiedA);
        const auto &neighborsB = G.neighbors(modifiedB);

        for (const auto &neighbor : neighborsA) {
            if (deletedEdges[modifiedA].find(neighbor) == deletedEdges[modifiedA].end()) {
                modifiedmask[neighbor] = true;
            }
        }

        for (const auto &neighbor : neighborsB) {
            if (deletedEdges[modifiedB].find(neighbor) == deletedEdges[modifiedB].end()) {
                modifiedmask[neighbor] = true;
            }
        }

        stateCount.clear();

        int changed = 0;
        for (int i = 0; i < N; ++i) {
            if (modifiedmask[i]) {
                int d = deg_live[i];
                int t = tri_live[i];              // T_i
                states[i] = std::make_pair(1 + d, d + t);
                ++changed;
            }
            stateCount[states[i]]++;
        }
        evals += changed;

    } else {
        // first time

        stateCount.clear();

        for (int i = 0; i < N; ++i) {
            states[i] = computeEgoStateSlow(i, G);
            stateCount[states[i]]++;
        }

        // state = (1 + deg_i, deg_i + T_i)
        for (int i = 0; i < N; ++i) {
            int d = states[i].first - 1;
            deg_live[i] = d;
            tri_live[i] = states[i].second - d;  // T_i
        }
    }

    // uniqueness recomputation stays as-is
    uniqueNodes = 0;
    unique.assign(N, 0);
    for (int i = 0; i < N; ++i) {
        if (stateCount[states[i]] == 1) {
            unique[i] = 1;
            uniqueNodes++;
        }
    }

    return uniqueNodes;
}



GraphState::GraphState(const int n)
    : deletedEdges(n),
      states(n),
      unique(n),
      deg_live(n, 0),
      tri_live(n, 0),
      mark(n, 0),
      mark_token(1),
      uniqueNodes(-1),
      evals(0)
{
    // stateCount default-constructed
}

int GraphState::getUniqueness(Graph & G) {
	if(uniqueNodes == -1) {
	    recomputeUniqueness(G, -1, -1);
	}
	return uniqueNodes;
} // getUniqueness

void GraphState::deleteEdge(int & ego, int & neighbor, Graph & G) {
    // 1) Find live common neighbors of ego and neighbor *before* deletion
    std::vector<int> common;
    int c = collectCommonNeighbors(ego, neighbor, G, common);

    // 2) Update degrees
    deg_live[ego]--;
    deg_live[neighbor]--;

    // 3) Update per-node triangle counts.
    //    Each common neighbor w participates in triangle (ego, neighbor, w).
    tri_live[ego]     -= c;
    tri_live[neighbor]-= c;
    for (int w : common) {
        tri_live[w] -= 1;
    }

    // 4) Mark edge as deleted in the logical layer
    deletedEdges[ego].insert(neighbor);
    deletedEdges[neighbor].insert(ego);

    // 5) Update uniqueness locally
    recomputeUniqueness(G, neighbor, ego);
}// deleteEdge


void GraphState::unDeleteEdge(int & ego, int & neighbor, Graph & G) {
    // Edge is currently logically deleted.

    // 1) Find common neighbors for the graph *with this edge deleted*.
    //    These are exactly the nodes that will form triangles once we restore (ego, neighbor).
    std::vector<int> common;
    int c = collectCommonNeighbors(ego, neighbor, G, common);

    // 2) Update degrees
    deg_live[ego]++;
    deg_live[neighbor]++;

    // 3) Update triangle counts
    tri_live[ego]     += c;
    tri_live[neighbor]+= c;
    for (int w : common) {
        tri_live[w] += 1;
    }

    // 4) Restore the edge
    deletedEdges[ego].erase(neighbor);
    deletedEdges[neighbor].erase(ego);

    // 5) Update uniqueness locally
    recomputeUniqueness(G, neighbor, ego);
}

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
