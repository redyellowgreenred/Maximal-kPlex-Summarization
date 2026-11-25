# Maximal k-Plex

Requires Linux or WSL, g++ with C++14 support, and GNU Make.

Build:

```bash
make -j
```

Enumeration:

```bash
./PlexEnum graph.bin -k 3 -q 20
```

Baseline:

```bash
./PlexEnum graph.bin -k 3 -q 20 --baseline 1 \
  --baseline-filter-limit 1 --summary-threshold 0.7
```

Ours:

```bash
./PlexEnum graph.bin -k 3 -q 20 --summary-threshold 0.7 \
  --summary-window 16 --summary-prune 1 \
  --summary-exact-nohit-gate 1 --summary-novelty-first-branch 1 \
  --maximality-always-addable-excl 2
```

For SGCS, use `./PlexEnumSGCS` with the same arguments as Ours.

Convert a text edge list to binary:

```bash
./toBin graph.txt graph.bin
```

Clean:

```bash
make clean
```
