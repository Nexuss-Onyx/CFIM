# Build and run C1

From the repository root, with a C++17 compiler and standard library:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Icfim-cpp/include cfim-l/sym/sym.cpp cfim-l/sym/gates.cpp -o cfim-l/sym/sym_gates
cfim-l/sym/sym_gates
```

No downloads or external libraries are required. `data/books` points at the
existing read-only corpus so the checkout does not store duplicate books.
`dracula.txt` and `a_dolls_house.txt` are held out in their entirety; the other
six books train BPE. The tool reads raw bytes, orders documents by filename,
and never merges across document boundaries. Pass a single gate ID to run only
that gate. Running all gates or G-C1-5 writes `cfim-l/sym/corpus_stats.tsv`;
its bits/token is empirical unigram entropy over the entire corpus using the
train-only vocabulary. The executable and TSV are generated, not tracked.

`cfim-l/sym/sym_gates --corrupt-merge` changes the decoder's first merge
while keeping the encoder's table intact; expect G-C1-1 to fail and exit 1.
Changing both sides to the same valid table would not break losslessness.

`Corpus` is a vector of independent raw-byte documents. Codec calls treat their
input as one complete frame. To transfer tokens incrementally, frame at known
document boundaries; arbitrary byte chunks encoded separately still decode
losslessly but need not yield the same segmentation as one whole frame.

G-C1-3 uses a lattice of spacing `2h`, with strict separation of each closed
noise cube from neighboring Voronoi cells. At exact spacing `h`, adjacent
cubes share a face, and both tokens cannot round-trip from a point on that
face. The gate separately tests the specified lower-ID tie rule there.
General Euclidean separation alone does not imply the closed cube property.

G-C1-4 uses a two-component mixture with disjoint supports entirely inside
respective Voronoi cells. Each component has different densities on the two
halves of its cube. Antithetic pairs make the mean density exact on this toy,
so normalized NLL is unbiased here with zero SD, while Jensen is strict.
An independent mixture sample estimates the decode frequency with nonzero
binomial SD. In general the negative log of an MC density mean is biased,
and cube mass need not equal Voronoi mass; this toy does not claim otherwise.

The merge hash is FNV-1a 64-bit over ordered pairs of little-endian uint32 IDs.
The caller owns the RNG seed for dequantization; init uses `0x433153594d`.
Outputs are deterministic for identical inputs with the same build and math
library; the C++ standard does not prescribe bit-identical libm implementations.
