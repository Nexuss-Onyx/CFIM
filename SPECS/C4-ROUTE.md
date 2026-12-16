# SPECS/C4 — ROUTE: Hierarchical Evidence Router

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

ROUTE owns the *core principle* — routing by explanatory evidence. Given the memory view
(before the token is seen) it produces the predictive prior over mechanism hypotheses; given the
observed token state it produces the abductive posterior and the **exact closed-form mixture
likelihood**. ROUTE is the component that replaces attention; every property attention cannot
have (exactness, abduction, refusal-readiness) is decided here.

## 2. Sub-components

1. **FamilyNet** — `summary → β ∈ Δ^{F−1}` (softmax over families), evaluated at `t−1`.
2. **PriorNet** — `family summary → π^{(f)} ∈ Δ^{m−1}` within family, evaluated at `t−1`.
3. **Likelihood engine** — `log p(z_t) = logsumexp_j [log β_{f(j)} + log π_j + log N(z_t; g_j, s_j)]`.
4. **Posterior engine** — responsibilities `w_j(z_t)` and entropy `H(w)`.
5. **Summary nets** — the context summary that feeds 1–2 (a deterministic fixed-order pooling of
   the memory view — mean and last-record statistics; **no similarity computation anywhere**).

## 3. Formal specification

### 3.1 Predictive routing (causal ordering — binding)

`β_t, π_t` are functions of the memory view at `t−1` only: they are computed *before* `z_t` is
observed. This is what makes the mixture a generative model rather than a post-hoc aggregator,
and what keeps the likelihood exact.

### 3.2 Exact likelihood (the objective's foundation)

  `p(z_t | z_{<t}) = Σ_{f=1}^{F} β_f · Σ_{j∈fam(f)} π_j · N_d(z_t; g_j, diag(s_j²))`.

**Theorem (exactness of training).** The negative log-likelihood of the dequantized corpus
under the stacked model is
`J = (1/T)·Σ_{ℓ,t} [−log p(z^{(ℓ)}_t | ·)]`,
a closed-form function of the parameters with analytic gradients — **no ELBO, no sampling, no
surrogate** (Law: CFIM's Phase-I pattern re-instantiated for token streams).

**Proposition (hierarchical factorization).** The two-level structure computes the same mixture
as a flat `(F·m)`-component mixture while requiring only `F + F·m` prior-net outputs and, at
inference, `O(F·m)` likelihood terms — the MoE-style economy that lets the slot count scale
without prior-net blowup.

### 3.3 Abductive posterior

  `w_j(z_t) = β_{f(j)}·π_j·N(z_t; g_j, s_j) / p(z_t)`, `Σ_j w_j = 1`.

Default decision: `c_t = argmax_j w_j` (deterministic traces; posterior sampling is a
decoding-time option owned by C9, temperature on `β,π` only).

### 3.4 Entropy

`H(w_t) = −Σ_j w_j log w_j` — the per-token *routing* uncertainty, exported to C7 (honesty) and
C9 (reporting). Also `H(β)`, `H(π^{(f)})` for family-level uncertainty.

### 3.5 Numerical contract

Log-domain throughout: `logsumexp` with max-shift; Gaussian log-density in the stable form
`−½‖(z−g)/s‖² − Σ_k log s_k − (d/2)log 2π`. Responsibilities computed from log-weights via one
exp-normalize pass. Gate G-C4-1 verifies likelihood vs brute-force direct summation to ≤ 10⁻¹²
relative on ≥ 10⁴ random configurations.

### 3.6 Complexity

Per token per layer: `O(F·m)` Gaussian evaluations (`O(d)` each) + summary nets `O((W+F)·d·H_s)`.
Constant in sequence length; total `O(N)` (with C2's theorem, the architecture-wide linearity
holds — gate G-C4-3 asserts timing flatness in N).

## 4. Interface contract (normative)

```
namespace cfiml::route {
  struct PriorOut   { double beta[F]; std::vector<double> pi; };   // predictive, at t−1
  struct RouteOut   { double log_p; std::vector<double> w;         // posterior
                      double entropy; };
  struct Router {
    PriorOut prior(const MemoryView&) const;                       // before z_t
    RouteOut posterior(const MemoryView&, const double z[d],
                       const std::vector<MechOut>& mechs) const;   // after z_t
  };
}
```

## 5. Objectives

1. Likelihood engine matches brute-force direct summation to ≤ 10⁻¹² relative over ≥ 10⁴ random
   configurations (G-C4-1).
2. Posterior sums to 1 (≤ 10⁻¹² abs) and matches closed-form responsibilities on a 2-component
   analytic case with known answer (G-C4-2).
3. Timing per token is flat in sequence length (measure at N = 10³, 10⁴, 10⁵; slope ≤ 5%) (G-C4-3).
4. Analytic gradients of `−log p` w.r.t. all inputs (`β, π, g, s`) match finite differences
   ≤ 10⁻⁶ rel err (G-C4-4).
5. Causal ordering enforced by construction: a unit test mutates `z_t` and asserts `β, π`
   unchanged (they were computed at `t−1`) (G-C4-5).
6. Determinism: bit-identical outputs across runs (G-C4-6).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C4-1 | likelihood exactness | ≤ 1e−12 rel, ≥ 10⁴ cases |
| G-C4-2 | posterior normalization + analytic case | pass |
| G-C4-3 | linear cost | slope ≤ 5% over decades of N |
| G-C4-4 | gradient check | ≤ 1e−6 rel |
| G-C4-5 | causal ordering | enforced |
| G-C4-6 | determinism | bit-identical |

## 7. Honest identifiability statement (normative — no inherited claims)

C0's Theorem 7.1′ identifies *scalar-exogenous, single-parent-chain* SCMs. The token mixture is
a different object; its honest statement:

**Proposition (partial identification).** With window slots position-identified (C2 §3.4) and
softplus scales, the mixture likelihood is identifiable up to (i) permutation of topic slots
within families (label switching), and (ii) the Gaussian gauge per coordinate (the Lemma 7.5′
invariance, which is counterfactually inert for single-coordinate transports). The model class
**contains** the data-generating family when the corpus is generated by transport mechanisms of
this class; otherwise the holdout NLL (C8) and the honesty layer (C7) carry the risk — no
identification claim is made beyond this. Any future strengthening requires a new theorem in
this file, not a silent assumption.

## 8. Non-goals

No query/key dot products, no softmax over slots by similarity (softmax appears only as the
normalize of the routing prior — a probability simplex map, not an addressing by content
similarity), no additive value mixing. ROUTE never touches vectors it was not given by MEM.
