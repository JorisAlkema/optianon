# ANO-NET

ANO-NET measures anonymity using several structural measures and anonymizes
networks with edge-selection heuristics. It also computes fuzzy anonymity and
anonymity cascade.

| Measure | Node signature |
| --- | --- |
| Degree | Number of neighbors |
| Count | Node and edge counts in the neighborhood |
| Degree distribution | Degree distribution in the neighborhood |
| d-k-anonymity | Neighborhood structure, compared by graph isomorphism |
| VRQ | Degrees of nodes within the specified distance |

Anonymization heuristics include random edge sampling and selection based on
degree, unique endpoints, or the number of affected unique nodes. See the
[full option reference](anonet/README.md#command-line-arguments).

ANO-NET is a submodule pinned to `fe7c28096865911a723cb4d932ed09721d541e2d`.
The [build helper](build-anonet.sh) applies a [one-line patch](anonet-build.patch)
to a temporary source copy, removing an unused include of the missing
`../tests/test.h` header. The submodule remains unchanged.

## Build

Run these commands from the repository root on Linux with Git, Bash, GCC, GNU Make,
patch, curl, and tar installed. First run `git submodule update --init reference/anonet`.
ANO-NET uses Nauty/Traces `nauty27r3`.

Download and build that dependency under the ignored `build/` directory:

```bash
mkdir -p build/deps
curl --fail --location https://users.cecs.anu.edu.au/~bdm/nauty/nauty27r3.tar.gz -o build/deps/nauty27r3.tar.gz
echo '4f0665b716a53f7a14ea2ae30059f23d064ce3fe4c12c013404ef6e1ee0b88c2  build/deps/nauty27r3.tar.gz' | sha256sum --check
tar -xzf build/deps/nauty27r3.tar.gz -C build/deps
(cd build/deps/nauty27r3 && ./configure && make nauty.a traces.o)
```

Then build ANO-NET:

```bash
bash reference/build-anonet.sh
```

The executable is `build/anonet/anonet`. The upstream makefile creates its output
directories during the build; use the serial command above for a fresh checkout.
For a dependency installed elsewhere, pass its absolute source/build path to
`bash reference/build-anonet.sh /path/to/nauty27r3`. This directory must contain
the configured Nauty headers, `nauty.a`, and `traces.o`.

To rebuild after changing the dependency or compiler, remove only the generated
`build/anonet/` directory and repeat the ANO-NET build command.

## Run

Input uses Nauty's adjacency-list format. Start with the bundled example:

```bash
./build/anonet/anonet reference/anonet/examples/example4 -me 2 -d 1 -ep
```

This measures exact anonymity using Count at distance one and prints the
partition. The graph has six nodes in two equal paths; its unique fraction is
zero. An example of fuzzy evaluation is:

```bash
./build/anonet/anonet reference/anonet/examples/example4 -me 2 -d 1 -f 5 -ep
```

Here `-f 5` means 5 percent uncertainty. Fuzzy evaluation is implemented for Count.
At distance one, Count records degree and triangle count, the same signature
used by `optianon_run` when uncertainty is zero.

For edge-sampling anonymization of a bundled dataset:

```bash
./build/anonet/anonet reference/anonet/datasets/sms.nauty -A -a 0 -b 5 -u 10
```

`-b` is an integer percentage and `-u` specifies the number of recomputation
intervals. `optianon_run` takes a budget fraction. Choose an interval count no
greater than the number of deletions: ANO-NET uses integer division when
calculating the recomputation gap.

## Known limitation

The `runtime-update` output field can report incorrect values. Use external
elapsed-time measurements for performance comparisons.

## Citation

If you use ANO-NET, please cite:

> Rachel G. de Jong, Mark P. J. van der Loo, and Frank W. Takes.
> *The anonymization problem in social networks.* arXiv:2409.16163 (2024).
> https://doi.org/10.48550/arXiv.2409.16163

```bibtex
@article{dejong2024anonymization,
  title = {The anonymization problem in social networks},
  author = {de Jong, Rachel G. and van der Loo, Mark P. J. and Takes, Frank W.},
  journal = {arXiv preprint arXiv:2409.16163},
  year = {2024},
  doi = {10.48550/arXiv.2409.16163}
}
```

If you use fuzzy evaluation (`-f`), also cite:

<details>
<summary>Fuzzy anonymity — BibTeX</summary>

[Fuzzy k-anonymity in complex networks](https://doi.org/10.1038/s41598-026-59941-6).

```bibtex
@article{dejong2026fuzzy,
  title = {Fuzzy {k}-anonymity in complex networks},
  author = {de Jong, Rachel G. and van der Loo, Mark P. J. and Takes, Frank W.},
  journal = {Scientific Reports},
  year = {2026},
  doi = {10.1038/s41598-026-59941-6}
}
```

</details>

If you use anonymity cascade (`-C`), also cite:

<details>
<summary>Anonymity cascade — BibTeX</summary>

[The effect of distant connections on node anonymity in complex networks](https://doi.org/10.1038/s41598-023-50617-z).

```bibtex
@article{dejong2024distant,
  title = {The effect of distant connections on node anonymity in complex networks},
  author = {de Jong, Rachel G. and van der Loo, Mark P. J. and Takes, Frank W.},
  journal = {Scientific Reports},
  volume = {14},
  pages = {1156},
  year = {2024},
  doi = {10.1038/s41598-023-50617-z}
}
```

</details>

These entries are also available in [references.bib](../references.bib).

Source: [RacheldeJong/ANONET](https://github.com/RacheldeJong/ANONET), revision
[`fe7c280`](https://github.com/RacheldeJong/ANONET/commit/fe7c28096865911a723cb4d932ed09721d541e2d).
License: [Apache-2.0](anonet/LICENSE).
