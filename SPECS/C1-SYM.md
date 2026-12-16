# SPECS/C1 — SYM: Symbolizer & Codebook

Authority: L1 (below `Design.md`). Component of CFIM-L. Language: C++17, dependency-free.

## 1. Scope and responsibility

SYM is the discrete↔continuous boundary of the architecture: it converts raw text to token
streams, owns the trained-from-corpus byte-level BPE tokenizer, owns the embedding codebook
`E ∈ R^{|V|×d}` and the dequantization/quantization pair that makes token likelihoods exactly
trainable under continuous transports. SYM is the *only* component that knows what a string is.

## 2. Sub-components

1. **BPE trainer** — merge-induction over the collected corpus (byte-level alphabet; no
   pretrained vocabularies, Law #2).
2. **Codec** — `encode(text) → tokens`, `decode(tokens) → text`, streaming-safe.
3. **Codebook** — embedding table, its initialization and normalization contract.
4. **Dequantizer** — `z = E[x] + h·v`, `v ~ U([−½,½]^d)`; **Quantizer** — `x = argmin_i ‖z−E_i‖₂`.
5. **Statistics probe** — corpus token frequencies, NLL bookkeeping constants.

## 3. Formal specification

### 3.1 Tokenizer (byte-level BPE)

Let `Σ` be the byte alphabet (|Σ| = 256). A corpus `C` defines byte-pair frequencies. The merge
sequence `M = (m_1, …, m_K)` is induced greedily: at each step the most frequent adjacent pair
`(a, b)` in the current corpus segmentation merges into the new symbol `ab`. Vocabulary
`V = Σ ∪ {m_1..m_K}`, target `|V| ∈ [8192, 16384]` (Phase V). Encoding applies `M` in order.

**Proposition (losslessness).** `decode(encode(text)) = text` exactly, for all byte strings —
BPE merges are invertible by construction. Gate G-C1-1 verifies this on held-out text ≥ 1 MB.

**Proposition (determinism).** Merge induction is a pure function of the corpus and
hyperparameters (K, tie-break = lexicographic on byte values at equal frequency) — fixed-seed
byte streams make retraining reproducible. Gate G-C1-2.

### 3.2 Codebook

`E ∈ R^{|V|×d}`, `d ∈ [48, 128]` (Phase V). Initialization: `E_i = e₀ + ρ·φ⁻¹(rank-based
stratified quantiles)` — deterministic, well-spread; rows are *trained parameters* (owned by C8
through the model parameter vector; SYM holds storage and access only).

**Contract (separation norm).** `mean_i ‖E_i‖ = 1` at init; quantizer uses plain L2.

### 3.3 Dequantization (Theorem DQ — binding form)

With `h ∈ (0, 1)` (default 0.1), `v ~ U([−½,½]^d)`:

`z_t = E[x_t] + h·v_t`.

**Theorem (DQ).** For the normalized discrete NLL `N(x_t) = −log p(x_t|past) + d·log h`:
`N(x_t) = −log E_v[p(E[x_t]+h·v | past)] ≤ E_v[−log p(z_t|past)] =: J_t` (Jensen).
Training (C8) minimizes `J`; certification reports both `J` and the unbiased MC estimate of `N`
with its standard deviation (estimator-power mandate: report SD with every discrepancy).

*Proof.* `p(x_t|past) = ∫_{E[x_t]+h[−½,½]^d} p(z|past) dz = h^d·E_v[p(E[x_t]+h·v|past)]`; take
`−log`, apply Jensen to `−log E_v[p] ≤ E_v[−log p]`, and absorb `−d·log h`. ∎

### 3.4 Quantization / decoding pushforward

`quant(z) = argmin_i ‖z − E_i‖₂` (ties: lower token id). The induced token law is the pushforward
of the model mixture through the Voronoi partition.

**Proposition (disclosed approximation).** The pushforward token law equals the cell-mass
`P(z ∈ Vor(E_i))` by definition; it is *not* re-expressed as a softmax over logits — CFIM-L has
no output softmax head. The gap between pushforward mass and any reporting estimate is disclosed
(Design.md §3.10-2) and measured by gate G-C1-4 (MC estimate vs decode frequency on sampled z).

## 4. Interface contract (normative)

```
namespace cfiml::sym {
  struct Tokenizer  { static Tokenizer train(const Corpus&, int vocab);
                      std::vector<uint32_t> encode(std::string_view) const;
                      std::string decode(const std::vector<uint32_t>&) const;
                      int vocab_size() const; };
  struct Codebook   { Codebook(int V, int d);
                      const double* row(uint32_t tok) const;      // E_i
                      int d() const; };
  struct Dequant    { static void embed(const Codebook&, uint32_t tok,
                                        const double v[d], double h, double z[d]); };
  struct Quant      { static uint32_t nearest(const Codebook&, const double z[d]); };
}
```

## 5. Objectives (plain; each technically verifiable at implementation end)

1. A tokenizer trained on `data/books/` with vocab in range; encode/decode round-trip lossless
   over ≥ 1 MB of held-out text (G-C1-1).
2. Re-training the tokenizer on the same corpus reproduces the identical merge sequence (G-C1-2).
3. Dequantize→quantize returns the original token for `‖v‖_∞ ≤ ½` in the h-scaled lattice when
   codebook rows are h-separated (property probe on a synthetic codebook) (G-C1-3).
4. The DQ inequality is demonstrated numerically: on a 2-component toy mixture, MC-estimated `N`
   ≤ sample-mean `J` within reported SD, over ≥ 10⁴ trials (G-C1-4).
5. Token frequency table + bits/token of the corpus emitted as a report artifact (G-C1-5).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C1-1 | round-trip losslessness | 0 mismatches / ≥ 1 MB |
| G-C1-2 | tokenizer determinism | identical merges |
| G-C1-3 | lattice quantization property | 100% on synthetic codebook |
| G-C1-4 | Theorem DQ numeric check | N ≤ J + 2·SD(N), ≥ 10⁴ trials |
| G-C1-5 | statistics artifact | emitted, sums match corpus |

## 7. Non-goals

No subword regularization, no multilingual heuristics, no normalization of user text beyond
byte passthrough (Amharic works by being bytes — L5 plan).
