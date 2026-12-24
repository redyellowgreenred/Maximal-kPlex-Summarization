# Maximal k-Plex Summarization

C++ code for "Finding a Summary for All Large Maximal k-Plexes", including
MPSb, MPS, and MPS*. MPS uses a bounded representative window with coverage screening,
branch ordering, and early maximality certification. MPS* also constructs
representatives before seed search.

Requires Linux or WSL, a C++14 compiler, GNU Make, and xz.

```bash
make -j2
make datasets
```

The four ablation datasets are included in `Dataset/`. See its README for sources.

MPSb:

```bash
./MPS Dataset/web-Stanford.bin -k 2 -q 25 --mpsb 1 \
  --mpsb-filter-limit 1 --summary-threshold 0.7
```

MPS:

```bash
./MPS Dataset/web-Stanford.bin -k 2 -q 25 --summary-threshold 0.7 \
  --summary-window 16 --summary-prune 1 \
  --screening 1 --branch-ordering 1 --early-maximality 2
```

For MPS*, use `./MPSStar` with the same arguments as MPS.
For enumeration, run `./MPS graph.bin -k 3 -q 20` without summary options.

The cumulative ablation uses the MPS command with these settings:

| Stage | `--screening` | `--branch-ordering` | `--early-maximality` |
|---|---:|---:|---:|
| Framework | 0 | 0 | 0 |
| + Screening | 1 | 0 | 0 |
| + Ordering | 1 | 1 | 0 |
| MPS | 1 | 1 | 2 |

The paper uses theta=0.7 and W=16 with the following configurations.
The quick settings use higher q to reduce running time;
they do not reproduce the paper's ablation table.
MPSb may still take over a minute on web-Stanford.

| Dataset | k | Paper q | Quick q |
|---|---:|---:|---:|
| soc-Pokec | 3 | 15 | 25 |
| soc-Slashdot | 3 | 20 | 30 |
| soc-Epinions | 3 | 20 | 30 |
| web-Stanford | 2 | 20 | 25 |

Output includes the representative count and construction time in seconds,
excluding graph loading. Runtime depends on hardware and configuration.

Convert a text edge list with `./toBin graph.txt graph.bin`.
Run `make clean` to remove the executables.
