#
#  optiAnon --- https://github.com/franktakes/optianon
#
#  Anonymity Optimization
#

import igraph as ig
import pandas as pd
import os
import copy
import networkx as nx
import sys

k=2

# Read deleted edges from file_name
# Eventually remap using nodemap (igraph only)
def get_del_edges(file_name, nodemap={}):
    df = pd.read_csv(file_name, comment="#", sep="\t", header=None).drop_duplicates()
    if len(nodemap.keys()) > 1:
        df[0] = df[0].map(nodemap)
        df[1] = df[1].map(nodemap)
    del_edges = list(df.itertuples(index=False, name=None))
    del_e_nodes = list(df[0]) + list(df[1])
    return del_edges, del_e_nodes

# Get partition of nodes into equivalence classes using count measure
def get_partition_count(g):
    values = {}
    for v in g.nodes():
        nbs = g.neighborhood(v)
        sub = g.induced_subgraph(nbs)
        sub.simplify()
        n = sub.vcount()
        m = sub.ecount()
        node_val = (n, m)
        if node_val in values:
            values[node_val] += [v["name"]]
        else:
            values[node_val] = [v["name"]]
    return values

# Compute fraction of nodes that is k-anonymous using partition
def get_anonymity(partition, k):
    anon_count = 0
    nonanon_count = 0

    for e in partition.values():
        if len(e) >=k:
            anon_count += 1
        else:
            nonanon_count += 1
    return float(nonanon_count)# / (anon_count + nonanon_count)

# Given the original network and files containing edges to delete, compute the anonymity
def compute_anon(file_name, del_file=None):
    G = nx.read_edgelist(file_name, nodetype=int, create_using=nx.Graph())
    edges_before = G.number_of_edges()
    print("Number of nodes and edges", G.number_of_nodes(), edges_before)   
    
    if not del_file is None:
        edges, sms_nodes = get_del_edges(del_file)
        G.remove_edges_from(edges)
        edges_after = G.number_of_edges()
        print("Number of nodes and edges after deletion", G.number_of_nodes(), edges_after, "meaning deleted fraction is ", round((edges_before - edges_after) / edges_before, 3))          
        
    values = {}
    for v in G.nodes():
        nbh = nx.ego_graph(G, v)
        n = nbh.number_of_nodes()
        m = nbh.number_of_edges()
        # Create signature and add to dictionary
        node_val = (n, m)
        if node_val in values:
            values[node_val] += [v]
        else:
            values[node_val] = [v]
    print("Uniquess: ", get_anonymity(values, k))

# main
if len(sys.argv) >= 3:
	compute_anon(sys.argv[1], sys.argv[2])
else:
	if len(sys.argv) >= 2:
		compute_anon(sys.argv[1])	

