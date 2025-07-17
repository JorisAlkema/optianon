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

// Input options
// -b budget
// -F fuzzy-anonymity
// -phi set phi
// -perc use phi as percentage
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
    }
    std::cout<<"Final settings: "<<std::endl;
    std::cout<<"Budget: "<<budget<<std::endl;
    std::cout<<"Fuzzy anon: "<<fuzzy_anon<<std::endl;
    std::cout<<"Phi: "<<phi<<std::endl;
    std::cout<<"Fuzzy perc: "<<fuzzy_perc<<std::endl;
    std::cout<<"Recompute gap: "<<recompute_gap<<std::endl;
    std::cout<<"recompute_times: "<<recompute_times<<std::endl;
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
        if(budget != -1) budget = (float)1/budget * (long)G.edges(Scope::FULL) / 2;
        if(recompute_times > 0 && budget != 1) recompute_gap = (float)budget / recompute_times;
        if(recompute_times > 0) recompute_gap = ((long)G.edges(Scope::FULL) / 2) / recompute_times;
        greedySearch(G, budget, recompute_gap);
    }
    else {
    	greedySearch(G, -1, -1);
    }

	T.click();
    //return 0;
    exit(2);
}
