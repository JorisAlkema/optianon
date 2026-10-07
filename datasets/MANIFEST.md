# Empirical dataset manifest

These are the 17 empirical edge lists used by `experiments/run_empirical.py`
and the thesis dataset table. The files are copied byte-for-byte from the
repository's `datasets/` directory.

| Thesis name | File | Source collection cited by the thesis |
|---|---|---|
| Copnet calls | `calls.csv` | Copenhagen Networks Study |
| Copnet SMS | `sms.csv` | Copenhagen Networks Study |
| Gene fusion | `out.gene_fusion.csv` | KONECT |
| Moreno innovation | `out.moreno_innovation_innovation.csv` | KONECT |
| Radoslaw email | `radoslaw_email_email.csv` | KONECT |
| Facebook friends | `fb_friends.csv` | Copenhagen Networks Study |
| Arenas email | `out.arenas-email.csv` | KONECT |
| NetScience | `out.dimacs10-netscience.csv` | KONECT |
| DNC temporal graph | `out.dnc-temporalGraph.csv` | KONECT |
| Maayan FAA | `out.maayan-faa.csv` | KONECT |
| Moreno health | `out.moreno_health_health.csv` | KONECT |
| Euroroad | `out.subelj_euroroad_euroroad.csv` | KONECT |
| Power grid | `out.opsahl-powergrid.csv` | KONECT |
| GrQc collaboration | `GA-GrQc2.csv` | SNAP |
| Chem-gene miner | `ChG-Miner_miner-chem-gene.csv` | BioSNAP |
| Disease-gene miner | `DG-AssocMiner_miner-disease-gene.csv` | BioSNAP |
| Bitcoin Alpha | `soc-sign-bitcoinalpha.csv` | Network Repository |

The thesis treats the inputs as simple, unweighted, undirected graphs, with
duplicate undirected edges collapsed by the graph loader. Dataset licensing is
controlled by the original providers and is not replaced by the project
license.
