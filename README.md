# OptiAnon - Anonymity Optimization

This software implements a measure for node anonymity in a simple graph, based on the number of nodes and edges in the ego network of that node. A node is anonymous if it is not at a unique position in the graph. It then provides code to traverse the search space of possible solutions to the network anonymization problem, in which the goal is to minimize uniquess given a particular budget of edge deletions. 
OptiAnon builds on the [teexgraph](https://github.com/franktakes/teexgraph) software for manipulating the graph data, and is written in C++. It has been tested under Ubuntu 22.04.

## Installation

Clone the git repository and enter its directory.

``git clone https://github.com/franktakes/teexgraph.git libs/teexgraph`` 

``mkdir build``

``cd build``

``cmake ..``

``make``

## Running

``./optianon.h FILENAME [BUDGET]`` 

Here, ``FILENAME`` is a (path to a) file containing an edge list of integer pairs representing the structure of the graph.

Optionally, a parameter ``[BUDGET]`` indicating the allowed budget can be specified. If it is >= 1, it indicates the precise number of edge deletions, if it is < 1, the percentage of the total number of edges that is to be deleted. 

## Output

The program writes 5 tab-separated columns to the standard output:

1. ID of the source of the edge deleted in this iteration
2. ID of the target of the edge deleted in this iteration
3. Quality of this solution in terms of number of unique nodes in this iteration
4. Best solution found so far
5. Best uniqueness percentage found so far (column 4 divided by the number of nodes)
