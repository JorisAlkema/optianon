/*
 * optiAnon --- by Frank Takes --- https://github.com/franktakes/optianon
 *
 * Anonymity Optimization
 */

#include <teexgraph/Graph.h>
#include <teexgraph/Timer.h>

using namespace std;
using namespace teexgraph;

#include "optianon.h"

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
    G.computeWCC();

    T.click();
    
    if(argc >= 3) {
    	double budget_perc = atof(argv[2]);
    	startOptiAnon(G, budget_perc);
    }
    else {
    	startOptiAnon(G, -1);
    }

	T.click();

    //return 0;
    exit(2);
}
