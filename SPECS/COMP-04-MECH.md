# SPEC — COMP-04 MECH: Transport Mechanisms & Hierarchical Evidence Routing

**Document class:** normative formal specification (independent) — **the core principle of
the architecture** (attention's rival)
**Architecture reference:** Design.md §3.2 (ATN-4..6, ATN-8); Law L1, L3, L4
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/mech.h`, `cfim-l/src/mech*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01 KERN (LSE, softplus, RNG), COMP-03 MEM (slot array layout R-M-2)

---

## 1. Scope and responsibility

MECH owns the single-level causal machinery: the transport mechanisms M^(ℓ) (location g and
positive scale s per slot), the routing networks (FamNet → β over F′ families; PriNet → π
within each family), the **exact closed-form mixture likelihood** (ATN-6), the abductive
posterior r (ATN-8), per-coordinate inversion, the entropy of routing, and temperature
semantics. This component is where "routes by evidence, not similarity" becomes code.

**Responsible for:** exactness of every formula below (gated against naive references),
numerical stability, forward+backward for every net it owns. **Not responsible for:** level
composition/pooling (STACK), memory state (MEM), decoding (SERVE), interventions (CFE).

## 2. Definitions

Given a slot array of n_s = W + F·m slots (states m_j ∈ R^{d_m}, type codes e_type(j)) and a
routing summary σ_t ∈ R^{d_m}:

- **Mechanism (per slot j):** (g_j, ŝ_j) = M^(ℓ)(m_j, e_type(j)) with
  M: [d_m + c_t] → H → 2d (tanh hidden); g_j ∈ R^d; **s_j = s_min + γ·softplus(ŝ_j)**
  (K8), s_min = 10⁻³, γ = 1 (normative defaults; persisted).
- **Family routing (a priori, before z_t):** β = softmax(FamNet^(ℓ)(σ_t)) ∈ Δ^{F′}.
- **Slot routing (a priori):** π^{(f)} = softmax(PriNet^(ℓ)(σ_t, e_f)) ∈ Δ^{m} per family f.
- **Joint prior:** p_j = β_{f(j)} · π^{(f(j))}_{j}  (hierarchical; family 0 = window).
- **Level likelihood (ATN-6):** p^(ℓ)(z) = Σ_j p_j · N(z; g_j, diag(s_j²)).
- **Responsibility (ATN-8):** r_j(z) = p_j N(z; g_j, s_j) / Σ_k p_k N(z; g_k, s_k).
- **Routing entropy:** H(r) = −Σ_j r_j log r_j.

## 3. Mathematical foundations (theorems of the core principle)

**Theorem R1 (hierarchical normalization).** Σ_{j} p_j = Σ_{f} β_f Σ_{j∈f} π^{(f)}_j = 1.
*Proof.* Each softmax sums to 1; the sum factorizes over families. Hence p^(ℓ) is a
probability density: a convex combination of normalized Gaussian densities. ∎

**Theorem R2 (responsibility gradient identity — the training theorem).**
For any θ entering the mixture through (p_j, g_j, s_j):
  ∇_θ log Σ_j p_j N(z; g_j, s_j) = Σ_j r_j(z) · ∇_θ log( p_j N(z; g_j, s_j) ).
*Proof.* ∇ log Σ = (∇Σ)/Σ = Σ_j ∇(p_j N_j)/Σ_j p_j N_j = Σ_j r_j ∇ log(p_j N_j). ∎
Consequence (Law L4): training gradients are **exact** — no sampling, no score-function
variance, no reparameterization anywhere in the training path.

**Theorem R3 (transport invertibility and exact Jacobian).** The map u ↦ z = g + s ⊙ u is a
bijection R^d → R^d with diagonal Jacobian J = diag(s), |det J| = Π_k s_k > s_min^d > 0, and
exact inverse u = (z − g) ⊘ s. *Proof.* Coordinate-wise affine with positive scales. ∎

**Theorem R4 (posterior correctness).** r(z) is the exact posterior P(mechanism = j | z,
priors) of the mixture model. *Proof.* Bayes on the mixture. ∎

**Theorem R5 (entropy chain rule).** With c = (f, j) the hierarchical index:
H(c) = H(f) + H(j | f), i.e. H(p) = H(β) + Σ_f β_f H(π^{(f)}). *Proof.* Chain rule of
entropy applied to the product prior. ∎ (Reported decomposition: between-family uncertainty
vs within-family uncertainty.)

**Theorem R6 (expressiveness).** The class {Σ_{j=1}^{n_s} p_j(·) N(·; g_j, diag(s_j²))} with
context-dependent (p, g, s) is a universal approximator of conditional densities on compact
sets, in the weak/L¹ sense, as n_s grows.
*Reference:* mixture density networks (Bishop, 1994, Thm on conditional-density universality);
density of diagonal-Gaussian mixtures (standard kernel-mixture argument). ∎

**Theorem R7 (temperature semantics).** Sampling c from softmax(logits/τ): τ → 0⁺ gives the
argmax mechanism; τ → ∞ approaches the uniform prior; for any τ, the ranking of mechanisms is
preserved (softmax is a strictly monotone transform of the logits). *Proof.* Standard softmax
monotonicity. ∎

**Theorem R8 (family competition controls dilution — design property).** With a hierarchical
prior and per-family parameter sharing, low-likelihood families lose posterior mass
exponentially in NLL distance, so training signal concentrates on the few families that
explain the data — the competition dynamics that let mixture-of-experts scale to thousands of
experts (reference: Shazeer et al., 2017, sparsely-gated MoE; here the gate is the exact
posterior rather than a learned router — stronger: no load-balancing auxiliary loss needed by
default, and the gate's optimality is Thm R4). Dilution is thereby a *measurable* risk, gated
by responsibility-concentration statistics, not an unmeasured hope. ∎ (L-BIND/L-SP measure it
in Phase V.)

**R9 (LSE stability).** The mixture log-density is computed via K7's shifted LSE over
log p_j + log N_j; numerical error ≤ (n_s−1)u + O(u²), u = 2⁻⁵³ (Thm K7).

## 4. Normative requirements (SHALL)

- R-ME-1: the mixture log-density, responsibilities, entropy, inversion are computed **only**
  by the closed forms of §3; any alternative path is a gate failure.
- R-ME-2: s_min floor and standardized slot inputs (from MEM) on every path; no NaN/Inf for
  slot inputs with per-dim |m| ≤ 50 (stability contract, verified by G-MECH-7).
- R-ME-3: routing nets see **only** the summary σ_t and family/offset codes — never z_t
  (a priori routing; causal ordering: the prior is fixed before the observation).
- R-ME-4: forward and analytic backward for M, FamNet, PriNet (gradients used by STACK/TRAIN;
  correctness gated here against finite differences).
- R-ME-5: deterministic evaluation (same inputs → bit-identical outputs).
- R-ME-6: per-slot evaluation is embarrassingly parallel-safe (pure functions of slot state);
  the component exposes batched evaluation over all slots of a level.

## 5. Sub-components

1. `mechanism` — M^(ℓ) nets, softplus scale, per-slot (g, s) (ATN-4)
2. `routing` — FamNet, PriNet; hierarchical prior p_j (ATN-5)
3. `mixture` — LSE log-density (ATN-6), responsibilities (ATN-8), entropy + chain rule (R5)
4. `invert` — per-coordinate transport and its exact inverse (R3)
5. `temperature` — τ-sampling of the mechanism index (R7)

## 6. Interfaces (binding)

```cpp
namespace cfiml::mech {
  struct MechConfig { int d, d_m, H, n_slots, F_prime, m, c_t=16; double s_min=1e-3, gamma=1; };
  struct LevelMech {                       // one level's machinery (owns its nets)
    explicit LevelMech(const MechConfig& c, uint64_t seed);
    // Batched over slots: states (n_slots x d_m), type codes; out: g, s (n_slots x d each)
    void mechanisms(const double* states, const double* typecodes, double* g, double* s) const;
    void prior(const double* summary, double* beta /*F'*/, double* pi /*F' x m*/) const;
    // Exact mixture quantities for one observation z (given precomputed g, s, p):
    double log_density(const double* z, const double* g, const double* s, const double* p) const;
    void   responsibilities(const double* z, const double* g, const double* s,
                            const double* p, double* r) const;          // sums to 1
    double entropy(const double* p) const;                              // + chain-rule parts
    void   invert(const double* z, const double* g, const double* s, double* u) const;
    int    sample_mech(const double* p, double tau, kern::RNG&) const;
    // backward: d(loss)/d(g,s,p) given d(loss)/d(z) or d(logp)/d(...) — analytic
    void backward(...);   // full signatures in the implementation header
  };
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-MECH-1 | density vs naive | 10⁴ random cases: log-density vs long-double naive sum, rel err < 1e−10 |
| G-MECH-2 | gradient identity | R2 verified: analytic ∇log-density vs central finite differences on 500 cases, rel err < 1e−5 |
| G-MECH-3 | Jacobian | ‖ |det J| − Π s ‖ = 0 exactly (diagonal construction) on 10⁴ cases; inversion roundtrip err < 1e−12 (R3) |
| G-MECH-4 | posterior | 1 − Σ r_j < 1e−12; r matches direct Bayes ratio on hand-computed cases (R4) |
| G-MECH-5 | entropy chain | H(p) − [H(β) + Σ β_f H(π_f)] < 1e−12 on 10³ random priors (R5) |
| G-MECH-6 | temperature | ranking preserved for τ ∈ {0.1, 0.5, 1, 2}; τ→0.01 ≈ argmax (R7) |
| G-MECH-7 | stability sweep | all outputs finite for |m| ≤ 50, d up to 1024; s ≥ s_min always |
| G-MECH-8 | determinism | two evaluations bit-identical |

## 8. Plain objectives

1. All closed forms implemented once and gated against references (8 gates, exit 0).
2. Evidence: error tables from G-MECH-1..5 proving exactness claims numerically.
3. Batched slot API consumed by STACK without modification (compile-against test).
4. The training theorem (R2) demonstrated numerically — this is the certificate that CFIM-L
   trains without surrogates.

## 9. Non-goals

Attention in any form (L1: no query/key similarity anywhere — the routing prior never sees
z); level pooling (STACK); decoding to tokens (SERVE); actual parameter learning (TRAIN).
