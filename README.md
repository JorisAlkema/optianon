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

## Running & Input

``./optianon NETWORKFILENAME [BUDGET]`` 

Here, ``NETWORKFILENAME`` is a (path to a) file containing an edge list of integer pairs representing the structure of the graph.

Optionally, a parameter ``[BUDGET]`` indicating the allowed budget can be specified. If it is >= 1, it indicates the precise number of edge deletions, if it is < 1, the percentage of the total number of edges that is to be deleted. 

## Output

The program writes 5 tab-separated columns to the standard output:

1. ID of the source of the edge deleted in this iteration
2. ID of the target of the edge deleted in this iteration
3. Quality of this solution in terms of number of unique nodes in this iteration
4. Best solution found so far
5. Best uniqueness percentage found so far (column 4 divided by the number of nodes)

## Output validation

In the ``scripts`` folder, a python3 script titled `compute_anonymity.py` can be found. It can be used to check the output of ``optianon`` by running:

``python3 compute_anonymity.py NETWORKFILENAME [OPTIANONOUTPUT]``

Here, ``NETWORKFILENAME`` is again a (path to a) file containing an edge list of integer pairs representing the structure of the graph.
Then, `[OPTIANONOUTPUT]` is the output of the `optianon` code, which you can create by piping the standard output of `optianon` to a file. If the latter parameter is omitted, only the uniqueness of the graph is given, otherwise it also gives the uniqueness of the graph after deleting the specified edges. 
