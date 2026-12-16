# SPECS/C3 — MECH: Transport Mechanism Bank

Authority: L1. Component of CFIM-L. C++17, dependency-free. Reuses `cfim-cpp/include/cfim/mlp.h`
kernels (MLP with analytic gradients, Adam) — read-only dependency on C0's *tools*, not its
architecture.

## 1. Scope and responsibility

MECH owns the *generative laws*: for every memory slot, the transport mechanism that hypothesizes
the next token state. One shared network family per slot type; outputs `(g, s)` with `s > 0`
everywhere. MECH guarantees monotonicity, orientation constancy, exact diagonal Jacobian, exact
inversion — the CFIM transport organs, instantiated per layer.

## 2. Sub-components

1. **MechNet** — ` MechNet_ℓ : [m ∈ R^d, τ] → (g ∈ R^d, s ∈ R^d_{>0})`; shared weights across
   slots of a type within a layer; input is the slot state + type embedding.
2. **Softplus scale head** — `s = s_min + softplus(ŝ)`, `s_min = 10⁻³` floor (non-degeneracy).
3. **Exact inversion** — `u = (z − g) ⊘ s` coordinate-wise (owned here, invoked by C5).
4. **Jacobian diagnostics** — `|det J| = Π_k s_k`, analytic; used by gates and reports.

## 3. Formal specification

### 3.1 Mechanism definition

For slot `j` with state `m_j`, type `τ_j`, at layer `ℓ`:
`g_j, s_j = MechNet_ℓ(m_j, τ_j)`, and the layer-conditional generative hypothesis for the next
token state is the transport

  `z = g_j + s_j ⊙ u,   u ~ N(0, I_d)`.

### 3.2 Theorem (transport properties — binding)

For every reachable `(m, τ)`:
1. **Monotonicity:** each coordinate `z_k = g_{j,k} + s_{j,k}·u_k` is strictly increasing in
   `u_k` since `s_{j,k} ≥ s_min > 0`.
2. **Orientation constancy:** the sign of `∂z_k/∂u_k` is `+1` independent of `(m, τ)` — the
   orientation grid is global and constant (C0 T-2′ pattern).
3. **Invertibility (exact abduction):** `u = (z − g_j) ⊘ s_j` recovers the noise exactly.
4. **Jacobian:** `D_u z = diag(s_j)`, hence `|det D_u z| = Π_k s_{j,k}` exactly — no autodiff
   needed, ever, for the volume term.
5. **Density:** `p(z | slot j) = N_d(z; g_j, diag(s_j²))`, closed form.

*Proof.* Immediate from the affine-per-coordinate form; softplus positivity gives 1–2; 3–5 are
the standard Gaussian change of variables. ∎ (The mathematical content is deliberately the
CFIM engine's own theorem, re-instantiated: this is what makes the language model *be* CFIM,
not merely resemble it.)

### 3.3 Non-degeneracy conditions (normative)

`min over reachable slots of min_k s_{j,k} ≥ s_min` (gate G-C3-2 over a random-state grid of
≥ 10⁵ draws); `Π_k s_{j,k} ≥ 10^{−8}` (log-domain accumulation). Mirrors C0's T-2′.

### 3.4 Capacity contract (Phase V)

MechNet width `H ∈ [128, 256]`, depth 2, input `[m; τ-embedding]` (`d + 16`), outputs `2d`.
Parameters per layer per type ≈ `(d+16)·H + H·H + H·2d`. All weights initialized
deterministically (fixed-seed RNG); scale head bias-initialized so `s ≈ 0.5` at start.

## 4. Interface contract (normative)

```
namespace cfiml::mech {
  struct MechOut { double g[d]; double s[d]; };
  struct MechanismBank {                       // per layer, per slot type
    MechOut eval(const double m[d], int type_tag) const;      // forward, no state
    void   invert(const MechOut&, const double z[d], double u[d]) const; // u = (z−g)/s
    double log_det(const MechOut&) const;                     // Σ log s_k
    double log_p(const MechOut&, const double z[d]) const;    // Gaussian log density
  };
}
```

`eval` is stateless and thread-safe; the same `MechanismBank` serves all slots of its type.

## 5. Objectives

1. Transport theorem checks: monotone, invertible, `|det J| = Π s` exact to machine precision on
   ≥ 10⁵ random (m, z) draws (G-C3-1).
2. Non-degeneracy: `s_min` floor never breached; log-det in float64 domain (G-C3-2).
3. Analytic gradients of `(g, s, log_p)` vs central finite differences: max rel err ≤ 10⁻⁶ on
   ≥ 10⁴ probes (G-C3-3) — the training-soundness prerequisite.
4. Determinism: identical inputs → bit-identical outputs (G-C3-4).
5. Throughput contract: ≥ 5·10⁶ slot-evals/minute single-threaded (the linear-cost fuel)
   (G-C3-5).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C3-1 | transport properties | exact inversion ‖·‖∞ = 0; det identity ≤ 1e−12 |
| G-C3-2 | non-degeneracy | s ≥ s_min; log-det ≥ log(1e−8) |
| G-C3-3 | gradient check | ≤ 1e−6 rel err, ≥ 10⁴ probes |
| G-C3-4 | determinism | bit-identical |
| G-C3-5 | throughput | ≥ 5·10⁶ evals/min |

## 7. Non-goals

No coupling across coordinates (diagonal transport is the licensed scope — full coupling is a
Phase-X research amendment, not a silent addition). No autodiff: gradients are analytic by
theorem 3.2-4.
