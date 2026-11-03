# OptiAnon — Network Anonymization

This repository contains algorithms to measure node anonymity and anonymize
networks by deleting edges. A node is unique when no other node has the same
structural signature. Anonymization aims to reduce the number of unique nodes
while limiting the number of deleted edges.

## Paper

| Paper | Code |
| --- | --- |
| *Fast and Effective Search for Budgeted Network Anonymization* — Alkema, de Jong, Rietveld, Takes, forthcoming (2026) | [`paper/2026-fast-effective-search`](https://github.com/JorisAlkema/optianon/tree/paper/2026-fast-effective-search) |

## Related papers and code

| Paper | Code |
| --- | --- |
| [*Fuzzy k-anonymity in complex networks*](https://doi.org/10.1038/s41598-026-59941-6) — de Jong, van der Loo, Takes (2026) | [Fuzzy OptiAnon](https://github.com/JorisAlkema/optianon/tree/archive/fuzzy-anon) and [ANO-NET](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md) |
| [*A Simulated Annealing Approach to Social Network Anonymization*](https://doi.org/10.1007/978-3-032-16645-6_18) — Arsene, de Jong, Takes, Latour (COMPLEX NETWORKS 2025; published 2026) | [Original SANA code](https://github.com/arsenedenisa/Simulated-Annealing-for-Network-Anonymization); [C++ implementation here](src/algorithms/sana.cpp) |
| [*The anonymization problem in social networks*](https://arxiv.org/abs/2409.16163) — de Jong, van der Loo, Takes (2024 preprint; WAW 2026) | [ANO-NET](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md) |
| [*A systematic comparison of measures for publishing k-anonymous social network data*](https://arxiv.org/abs/2407.02290) — de Jong, van der Loo, Takes (2024 preprint; revised 2025) | [ANO-NET](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md) |

ANO-NET is included as a pinned submodule; Fuzzy OptiAnon is preserved on an
archive branch. These are not paper-specific releases. See
[Citing this work](#citing-this-work) for citation instructions.

## What this code does

- Measure anonymity using degree, neighborhood counts, degree distributions,
  and neighborhood structure.
- Measure fuzzy anonymity and perform anonymity cascade with ANO-NET.
- Anonymize networks using greedy search, fast tracking, large neighborhood
  search, simulated annealing, and edge-selection heuristics.

| Program | Measures and algorithms | Instructions |
| --- | --- | --- |
| `optianon_run` | Degree and triangle-count signatures; greedy, fast tracking, class-targeted, LNS, multistart, SANA, and the top-down sweep | Below |
| ANO-NET | Multiple anonymity measures, fuzzy evaluation, anonymity cascade, and heuristics including edge sampling and affected unique nodes | [Original README](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md) |

## Build

Requires Git, GNU Make, and a C++17 compiler with OpenMP support, such as GCC.
Input graphs are loaded with [teexgraph](https://github.com/franktakes/teexgraph),
Frank Takes' C++ graph library, included
as a Git submodule pinned to an upstream commit.

```bash
git clone --recurse-submodules https://github.com/JorisAlkema/optianon.git
cd optianon
make
```

For an existing checkout, initialize dependencies with
`git submodule sync --recursive` followed by
`git submodule update --init --recursive`.


For ANO-NET, build Nauty `nauty27r3` as described in its
[original README](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md#installation), then run:

```bash
bash reference/build-anonet.sh /path/to/nauty27r3
```

This builds `build/anonet/anonet` and applies the missing-header fix to a temporary
source copy, leaving the submodule unchanged.

## Usage

```bash
./optianon_run <algorithm> <graph-file> [budget-fraction] [seed]
```

| Algorithm | Command |
| --- | --- |
| Greedy | `greedy` |
| Fast tracking | `fasttracking` |
| Class-targeted | `class-targeted` |
| Large neighborhood search | `lns`, `lns-ct` |
| Multistart | `multistart`, `multistart-ct` |
| Simulated annealing | `sana` |
| Top-down sweep | `top-down-sweep` |

SANA is the simulated annealing method introduced by Arsene et al. in the paper
listed above. The `sana` command runs the C++ implementation in this repository;
the authors' original implementation is linked in the paper table.

The top-down sweep takes the node at risk with the highest signature (degree,
then triangles) and deletes one of its edges or an edge between two of its
neighbours, so side effects move nodes down into denser classes. The candidates
are ranked by the rule in `OPTIANON_SWEEP`, then by the change in the number of
nodes at risk, then by the larger drop of the node:

- `TB` (default): prefer a deletion after which the node is safe;
- `UP`: prefer a deletion that moves no node above it. It needs more deletions,
  but deletes edges with fewer common neighbours.

The `-ct` variants use class-targeted search. Input is a whitespace-separated edge
list of integer node labels, with each undirected edge listed once and no
self-loops. Commas are not supported. Isolated nodes cannot be represented.

For example, save this as `graph.txt`:

```text
0 1
1 2
2 0
2 3
```

```bash
./optianon_run fasttracking graph.txt 0.25
```

The budget is a fraction in `[0, 1]`, defaulting to `0.05`. The deletion limit is
`floor(budget * number-of-edges)`. The optional seed defaults to `1` and controls
`lns` and `lns-ct`; multistart and SANA use fixed internal seeds.

Standard output contains two tab-separated lines:

```text
FINAL_STATS<TAB>deleted-edge-count<TAB>unique-node-count<TAB>search-seconds
BEST_EDGE_SET<TAB>source|target<TAB>source|target...
```

Edges use the original input labels. Loading messages go to standard error.
`optianon_run` uses exact degree and triangle-count signatures. Nodes in classes
smaller than `OPTIANON_K` (default 2) count as at risk.
For other measures and fuzzy anonymity, use [ANO-NET](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md).

Included datasets and their sources are listed in the [dataset manifest](datasets/MANIFEST.md).

## Citing this work

Cite the algorithms and methods used in your experiments. BibTeX entries are
available below and in [references.bib](references.bib).

If you use the fast search algorithms, please cite:

> Joris D.C. Alkema, Rachel G. de Jong, Kristian F.D. Rietveld, and Frank W. Takes.
> *Fast and Effective Search for Budgeted Network Anonymization.* Forthcoming (2026).

```bibtex
@unpublished{alkema2026fast,
  title = {Fast and Effective Search for Budgeted Network Anonymization},
  author = {Alkema, Joris D. C. and de Jong, Rachel G. and Rietveld, Kristian F. D. and Takes, Frank W.},
  year = {2026},
  note = {Forthcoming}
}
```

Include the
[paper code tag](https://github.com/JorisAlkema/optianon/tree/paper/2026-fast-effective-search)
or the commit used in your experiments. Publication details will be added when
the paper is released.

If you use `sana`, please cite its method paper:

<details>
<summary>SANA — BibTeX</summary>

[A Simulated Annealing Approach to Social Network Anonymization](https://doi.org/10.1007/978-3-032-16645-6_18).

```bibtex
@inproceedings{arsene2026simulated,
  title = {A Simulated Annealing Approach to Social Network Anonymization},
  author = {Arsene, E. Denisa and de Jong, Rachel G. and Takes, Frank W. and Latour, Anna L. D.},
  booktitle = {Complex Networks \& Their Applications XIV},
  series = {Studies in Computational Intelligence},
  volume = {1263},
  pages = {205--216},
  publisher = {Springer},
  year = {2026},
  doi = {10.1007/978-3-032-16645-6_18}
}
```

</details>

For ANO-NET and its fuzzy anonymity or cascade modes, see the
[ANO-NET citation instructions](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/README.md#citing-ano-net).

## Credits and license

Based on [OptiAnon](https://github.com/franktakes/optianon), with
[ANO-NET](https://github.com/RacheldeJong/ANONET) included for additional measures
and anonymization algorithms. The graph libraries are
[teexgraph](https://github.com/franktakes/teexgraph) and
[Nauty/Traces](https://users.cecs.anu.edu.au/~bdm/nauty/).

See [LICENSE](LICENSE) for the project's Apache-2.0 license. Dependencies retain
their own licenses, including [teexgraph's GPL-3.0 license](https://github.com/franktakes/teexgraph/blob/0096d001441a456140f68ac02b3a04a83a5a9b2b/LICENSE)
and [ANO-NET's Apache-2.0 license](https://github.com/RacheldeJong/ANONET/blob/fe7c28096865911a723cb4d932ed09721d541e2d/LICENSE).
