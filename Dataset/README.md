# Datasets

These are the four graphs used in the paper's cumulative ablation. They are
stored as compressed binary inputs, with directed edges treated as undirected,
duplicate edges merged, and self-loops removed. Vertex numbering matches the
experiment inputs.

| File | Vertices | Undirected edges | Source |
|---|---:|---:|---|
| soc-pokec.bin.xz | 1,632,803 | 22,301,964 | [SNAP Pokec](https://snap.stanford.edu/data/soc-Pokec.html) |
| soc-slashdot.bin.xz | 77,360 | 469,180 | [SNAP Slashdot0811](https://snap.stanford.edu/data/soc-Slashdot0811.html) |
| soc-epinions.bin.xz | 75,879 | 405,740 | [SNAP Epinions](https://snap.stanford.edu/data/soc-Epinions1.html) |
| web-Stanford.bin.xz | 281,903 | 1,992,636 | [SNAP Stanford](https://snap.stanford.edu/data/web-Stanford.html) |

Run `make datasets` from the repository root to decompress all four files.
Check the decompressed files with `cd Dataset && sha256sum -c SHA256SUMS`.
They require about 210 MB in total after decompression.

Binary layout: little-endian uint32 vertex count, directed adjacency count,
one degree per vertex, then sorted adjacency lists. Each undirected edge occurs
twice. Please cite the original dataset sources when using these graphs.
