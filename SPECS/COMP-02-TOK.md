# SPEC — COMP-02 TOK: Tokenization, Codebook & Dequantization Bridge

**Document class:** normative formal specification (independent)
**Architecture reference:** Design.md §3.1–3.2 (ATN-1); Law L2, L4
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/tok.h`, `cfim-l/src/tok*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01 KERN (RNG, Welford, quantiles)

---

## 1. Scope and responsibility

TOK owns the discrete↔continuous bridge: the byte-level BPE tokenizer **trained in-repo** on
the collected corpus (never downloaded), the special-token protocol, the trained codebook
E: V → R^d, and the dequantization noise bridge with its exactness lemmas. TOK is the only
component that knows what a token is.

**Responsible for:** losslessness, determinism of training the merge table, codebook
initialization and serialization, the dequantization contract (ε), statistics reporting.
**Not responsible for:** anything about densities, mixtures, memory, or serving.

## 2. Definitions

- Alphabet: the 256 byte values. Corpus: files under `data/` (text, UTF-8).
- **Byte-level BPE**: start from byte symbols; iteratively merge the adjacent pair (a, b)
  maximizing the merge score s(a,b) = freq(a,b) (ties: lexicographic by (a,b)); each merge
  creates a new symbol with id = V_current; repeat until |V| = V_target or no pair has
  freq ≥ 2.
- **Special tokens** (reserved ids, never produced by merges): `<pad>` `<bos>` `<eos>`
  `<user>` `<agent>` `<unk>`; byte-fallback is inherent (alphabet ⊂ vocabulary), so `<unk>`
  is unreachable by construction — kept for protocol safety.
- **Codebook** E ∈ R^{V×d}: rows for byte ids initialized U[−1/√d, 1/√d]; merged-symbol rows
  initialized as the mean of the two parents' rows + U[−0.01, 0.01] (heredity: a merge starts
  near its parts); special tokens initialized to zero (learned).
- **Dequantization**: z = E[x] + δ, δ ~ U[0, ε)^d per coordinate, ε = 10⁻²·d^{-1/2}·ν where
  ν = median per-dim spread of the codebook (measured at init; serialized with the codebook).

## 3. Mathematical foundations

**Theorem T1 (BPE termination and determinism).** BPE training halts in at most
(V_target − 256) merge steps; the merge table is a deterministic function of (corpus,
V_target) given the tie-break.
*Proof.* Each step strictly reduces the total symbol count of the corpus by freq(a,b) ≥ 1 and
creates exactly one new symbol, bounding steps by the symbol-count decrease and the vocabulary
cap; determinism follows from the total order on (score, pair). ∎

**Theorem T2 (dequantization upper bound).** Let x be discrete with pmf p, q any density on
R^d, and z = E[x] + δ with δ ~ U[0,ε)^d independent of x. Define the induced discrete model
q_d(x) := ∫_{E[x]+[0,ε)^d} q(z′) dz′. Then
  E_{x,δ}[ −log q(E[x]+δ) ] ≥ E_x[ −log q_d(x) ] ≥ H(p) − D(p ‖ q_d) …,
in particular the continuous NLL is an **upper bound** on the NLL of the induced discrete
model, and the second inequality is Gibbs' (≥ H(p) when q_d = p).
*Proof.* Jensen: −log E_δ q(E[x]+δ) ≤ E_δ[−log q(E[x]+δ)]; and E_δ q(E[x]+δ) = q_d(x). ∎

**Lemma T3 (ε-sensitivity of the smoothed Gaussian).** For a coordinate with scale σ ≥ s_min
and a ~ E[v], |E_δ[log N(a+δ; μ, σ²)] − log N(a; μ, σ²)| ≤ ε²/(12 σ²) + O(ε³/σ³).
*Proof.* Second-order Taylor of log N around a with E[δ]=ε/2, Var(δ)=ε²/12; the first-order
term is constant-shifted by the mean and the bound is dominated by the curvature term. ∎
Corollary: with ε chosen as in §2, the per-coordinate smoothing bias is ≤ 10⁻⁴ nats; the
**measured** bound is gate G-S-5 (COMP-05), which must hold on the assembled model.

**Definition T4 (token NLL).** p_tok(v | ·) := E_δ[ p_θ(E[v] + δ | ·) ] for v ∈ V, with the
expectation over the *same* dequantization law. This is the reported discrete likelihood;
training itself uses the continuous ATN-11 objective (Law L4: exactness at the objective
level; the ε-bridge is disclosed here and measured there).

**T5 (compression statistics).** Report: byte-entropy H_byte, token-entropy H_tok,
bits/token = H_tok/log₂-scale... precisely: compression ratio ρ = bytes / tokens; mutual
information I(byte; token-position) is not required; the statistics file is normative
evidence for scaling decisions in COMP-09.

## 4. Normative requirements (SHALL)

- R-T-1 encode∘decode = identity on every input byte sequence (losslessness, incl. all 256
  byte values and invalid UTF-8).
- R-T-2 merge-table training deterministic: same corpus + V_target ⇒ byte-identical table
  (fixed tie-break; single-threaded or order-deterministic merge counting).
- R-T-3 vocabulary is a strict superset of the 256 bytes; ids stable and serialized.
- R-T-4 codebook serialization stores: E, ε, ν, per-dim running standardization statistics
  (initial zeros/ones placeholder; updated by STACK at training, persisted by TOK's format).
- R-T-5 token stream chunking: documents → sequences of length ≤ N_max with `<bos>`/`<eos>`
  framing; turn markers `<user>`/`<agent>` for dialogue corpora (authored file format).
- R-T-6 BPE training memory: streaming pair counts (hash map), corpus pass count ≤ 2 per
  merge batch (batch merges = 64 per pass) — documented complexity O(passes · corpus).
- R-T-7 no network access at any point; corpus paths restricted to `data/` (Law L2).

## 5. Sub-components

1. `bpe_train` — streaming merge induction, tie-break, serialization (T1)
2. `bpe_runtime` — greedy longest-match encode; decode via symbol table
3. `codebook` — init (heredity), ε contract, persistence format `cfim-l/checkpoints/tok.txt`
4. `chunker` — document/turn framing, N_max windows
5. `stats` — ρ, H_byte, H_tok, frequency table (T5), emitted as JSON evidence

## 6. Interfaces (binding)

```cpp
namespace cfiml::tok {
  struct Tokenizer {
    static Tokenizer train(const std::vector<std::string>& corpus_paths, int v_target);
    static Tokenizer load(const std::string& path);
    void save(const std::string& path) const;              // merge table + stats
    std::vector<int> encode(const std::string& utf8) const;      // greedy longest-match
    std::string decode(const std::vector<int>& ids) const;       // exact inverse
    int vocab() const;  static constexpr int PAD=0,BOS=1,EOS=2,USER=3,AGENT=4,UNK=5;
  };
  struct Codebook {
    static Codebook init(const Tokenizer& t, int d, uint64_t seed); // heredity init
    void save(const std::string& path) const;  static Codebook load(const std::string& path);
    int d() const; double eps() const;                       // ε of §2
    void embed(int id, double* out) const;                   // row copy
    // standardization statistics (running, persisted)
    void standardize(double* z, bool update);                // zero-mean/unit-var per dim
  };
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-TOK-1 | roundtrip losslessness | 1 MB held-out bytes (all 256 values forced-included): decode(encode(s)) == s, 0 failures |
| G-TOK-2 | training determinism | retrain from identical corpus: merge tables byte-identical |
| G-TOK-3 | compression | on `data/books/`: ρ = bytes/tokens ≥ 3.5; H_tok reported |
| G-TOK-4 | vocabulary invariants | 256 bytes present; special ids reserved and unreachable by merge; ids stable |
| G-TOK-5 | chunking | every emitted window ≤ N_max, properly framed, concatenation lossless |
| G-TOK-6 | codebook contract | E finite; row norms ∈ [0.2, 3]·√d for byte rows; ε, ν persisted and reloaded exactly |
| G-TOK-7 | determinism of full pipeline | encode+codebook init twice, same seed: bit-identical outputs |

## 8. Plain objectives

1. A tokenizer trained in-repo on `data/` at V_target ∈ {4096, 16384} with all 7 gates green.
2. `gate_comp02` exit 0 with evidence: lossless proof (hash of roundtrip), determinism hashes,
   compression stats JSON.
3. Codebook persistence round-trips bit-exactly (save→load→embed equality).
4. The ε-contract documented in-code and stored with the codebook (feeds G-S-5).
5. No network calls, no external files (audited by the harness reviewer).

## 9. Non-goals

Sentencepiece/Vocab anything (L2); learned codebook *training* (gradients belong to
STACK/TRAIN via their own interfaces — TOK only initializes, stores, and re-embeds);
any modeling of p(z | ·).
