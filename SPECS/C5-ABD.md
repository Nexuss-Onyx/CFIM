# SPECS/C5 — ABD: Abduction & Latent Trace

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

ABD owns *reading*. Given a token stream and the stacked model (C1–C4), ABD computes the exact
latent trace `{(u_t, c_t, w_t)}` for every token and layer: which mechanism explained each
token, and what noise (inner choice) it carried. The trace is the substrate of every
counterfactual (C6) and every support verdict (C7). ABD is exact inversion, never inference-by
-optimization.

## 2. Sub-components

1. **Forward pass engine** — deterministic left-to-right evaluation of the stack: at each layer,
   prior (C4) → mechanism bank (C3) → posterior → decision.
2. **Inversion kernel** — `u^{(ℓ)}_t = (z^{(ℓ)}_t − g_{c_t}) ⊘ s_{c_t}` (C3 theorem 3.2-3).
3. **Trace recorder** — stores `{z, u, c, w, log_p, H}` per token per layer.
4. **Trace statistics** — context NLL series, mean/max, routing-entropy series (consumed by C7).
5. **Layer coupling** — layer `ℓ+1`'s memory view consumes layer `ℓ`'s records `(z, u, c)`
   (the causal hierarchy of Design.md §3.5).

## 3. Formal specification

### 3.1 The abduction operator

For a stream `x_{1..N}` and stack `Θ` (parameters of C1–C4):

`Abd(x, Θ) = { (u^{(ℓ)}_t, c^{(ℓ)}_t, w^{(ℓ)}_t) : ℓ = 1..L, t = 1..N }`

with `c^{(ℓ)}_t = argmax_j w_j(z^{(ℓ)}_t)` (deterministic default) and `u^{(ℓ)}_t` the exact
inversion above. The map is **deterministic and total** (no sampling, no iterations).

**Theorem (exactness & reproducibility).** For fixed `(x, Θ)` and fixed dequantization draw
`v` (recorded, fixed-seed), `Abd` is a pure function; re-running reproduces the trace
bit-identically. Gate G-C5-1.

**Theorem (consistency of the trace).** For every `t, ℓ`: `z^{(ℓ)}_t = g_{c_t} ⊕ s_{c_t} ⊙ u_t`
reconstructs exactly (‖·‖∞ = 0), and `w` is the exact posterior of C4 §3.3. Gate G-C5-2.

### 3.2 Forward determinism and the cycle prerequisite

The forward pass consumes dequantized `z` (C1) and memory updates (C2) in fixed order. The
factual stream re-run under identical inputs must reproduce every intermediate state — the
prerequisite of the cycle gate L-CY (owned by C6, verified here at the trace level). Gate
G-C5-3 (bit-identical full re-run).

### 3.3 Context statistics

`S(ctx window of size n) = (1/n)·Σ_{t∈window} [−log p(z_t | past)]` (the per-context NLL score
of Design.md §3.8) with its SD; exported with the estimator-power mandate (SD always reported).

### 3.4 Complexity

ABD = one forward pass: `O(N)` by C2/C4 theorems; memory `O(N·L·(d + |record|))` for the stored
trace (streaming mode: `O(N)` with constant per-token footprint and no full-trace retention,
disclosed when used).

## 4. Interface contract (normative)

```
namespace cfiml::abd {
  struct TokenTrace  { double z[d]; double u[d]; int c;
                       std::vector<double> w; double log_p; double entropy; };
  struct StreamTrace { std::vector<std::vector<TokenTrace>> per_layer;  // [ℓ][t]
                       double mean_log_p; double sd_log_p; };
  struct Abductor {
    StreamTrace abduce(const std::vector<uint32_t>& tokens,        // fixed dequant seed
                       const ModelStack& Θ, uint64_t dequant_seed) const;
  };
}
```

## 5. Objectives

1. Trace reconstruction exactness: `g ⊕ s⊙u = z` with ‖·‖∞ = 0 over ≥ 10⁵ token-layers (G-C5-2).
2. Full determinism of `abduce` (bit-identical re-runs, including dequantization replay) (G-C5-1).
3. Factual re-run stability: forward pass twice, all states identical (G-C5-3).
4. Posterior correctness: `w` matches C4's analytic responsibilities exactly (G-C5-4).
5. Context statistics emitted with SD, on real corpus windows, as a report artifact (G-C5-5).
6. Throughput: ≥ 10⁴ tokens/minute abduced at Phase-V dimensions on CPU (G-C5-6).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C5-1 | determinism | bit-identical |
| G-C5-2 | reconstruction | ‖·‖∞ = 0, ≥ 10⁵ samples |
| G-C5-3 | re-run stability | identical intermediates |
| G-C5-4 | posterior agreement | exact |
| G-C5-5 | statistics artifact | emitted with SDs |
| G-C5-6 | throughput | ≥ 10⁴ tokens/min |

## 7. Non-goals

No variational inference, no amortized posterior networks, no sampling during abduction — the
posterior is closed-form (C4) and the inversion is exact (C3). Approximate abduction is a
violation, not an optimization.
