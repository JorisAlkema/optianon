/*
 * optiAnon --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include <teexgraph/Graph.h>
#include <teexgraph/Timer.h>

using namespace std;
using namespace teexgraph;

#include "anon_algs.h"
#include "string.h"

double budget = -1;
bool fuzzy_anon = false;
int phi = 0;
bool fuzzy_perc = false;

int recompute_gap = 1;
int recompute_times = 0;

bool print_states = false;

// Input options
// -b budget
// -F fuzzy-anonymity
// -phi set phi
// -perc use phi as percentage
// -rc set recompute gap
// -rct set recompute gap based on recompute times
// -p print node states before and after execution algorithm
void parse_input(const int argc, const char* argv[]){
    for(int i =1; i < argc; i++){
        // Which steps to perform
        if(strcmp(argv[i], "-b")==0){
            budget = atoi(argv[i+1]);
            i += 1;
        }
        else if(strcmp(argv[i], "-F") == 0){
            fuzzy_anon = true;
        }
        else if(strcmp(argv[i], "-phi") == 0){
            phi = atoi(argv[i+1]);
            i+= 1;
        }
        else if(strcmp(argv[i], "-perc") == 0){
            fuzzy_perc = true;
        }
        else if(strcmp(argv[i], "-rc") == 0){
            recompute_gap = atoi(argv[i+1]);
            i += 1;
        }
        else if(strcmp(argv[i], "-rct") == 0){
            recompute_times = atoi(argv[i+1]);
            i += 1;
        }
        else if(strcmp(argv[i], "-p") == 0){
            print_states = true;
        }
    }
}

int main(const int argc, const char* argv[]) {

    // catch no input graph given in command line parameter
    if(argc < 2) {
        cerr << "Error: first argument should be the network filename." << endl;
        return 1;
    }

    // timer object to measure loading and computation time
    Timer T;
    T.click();

    // create and load graph from file. pass an int >= nodecount
    // to optimize memory usage or if you want to have a nodecount > 10M nodes
    Graph G(100000);
    if(!G.loadUndirected(argv[1]))
        return 1;
    // detect weakly connected components
    //G.computeWCC();
		
    T.click();
    
    if(argc >= 3) {
        parse_input(argc, argv);
        int budget_edges;
        // Convert perc. budget to nr. edges to delete. All edges if no budget given
        if(budget != -1) budget_edges = ceil(((float)budget / 100) * (long)G.edges(Scope::FULL) / 2);
        // Include for fixed budget of edges. This does alter the input format.
        //else if(budget != -1 && budget > 1) budget_edges = budget;
        else budget_edges = (long)G.edges(Scope::FULL) / 2;

        // If recompute times and budget are given: recompute gap = budget / recompute times
        // Should be at least 0
        if(recompute_times > 0){
            recompute_gap = ceil(std::max((long)1, (long)((float)budget_edges / recompute_times)));
        }
        std::cout<<"Recompute gap: "<<recompute_gap<<" "<<recompute_times<<std::endl;
        std::cout<<"Budget: "<<budget_edges<<std::endl;
        greedySearch(G, budget_edges, recompute_gap);
    }
    else {
        // No extra arguments given: do not parse input
    	greedySearch(G, -1, recompute_gap);
    }

	T.click();
    exit(2);
}
