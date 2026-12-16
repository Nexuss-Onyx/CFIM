# SPEC — COMP-06 CFE: Abduction, Intervention & Counterfactual Semantics

**Document class:** normative formal specification (independent) — the Pearl-semantics organ
**Architecture reference:** Design.md §3.3, §3.5 (ATN-8, ATN-12); inherited semantics:
`SPECS.md` Def 2.2′, Thm 3.1′ (twin-network AAP); Law L3, L7
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/cfe.h`, `cfim-l/src/cfe*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-05 STACK (latent-trace hooks, forced-routing and replay entries)

---

## 1. Scope and responsibility

CFE turns the assembled model into a counterfactual engine over language: full-sequence
abduction of the latent trace {(u^(ℓ)_t, c^(ℓ)_t)}, the interventions `do(token)` and
`do(route)`, counterfactual continuation generation with the *same inner choices*, the cycle
invariant (INV-1′ analog on text, machine-checked), and the counterfactual divergence
metrics. CFE is the formal bridge between CFIM's certified AAP semantics and the token graph.

**Responsible for:** the exactness of abduction and of the cycle theorem; the well-definedness
of both intervention operators; divergence metrics with reported estimators. **Not responsible
for:** the density computations it invokes (STACK), memory, or serving policy.

## 2. Definitions

- **Latent trace (abduction).** For an observed token sequence x_{1..T}: run the STACK
  training pass; record per level ℓ and position t: c^(ℓ)_t (argmax responsibility, normative)
  and u^(ℓ)_t = (z_t − g_{c}) ⊘ s_{c}. The trace Θ_obs = {(u^(ℓ)_t, c^(ℓ)_t)} is *the causal
  explanation* of the utterance.
- **do(token_s := w̃) (word intervention).** Substitute the observation z^(0)__s := E[w̃] + δ_s
  (new δ drawn from the TOK contract, seed recorded); re-run the forward pass *keeping the
  trace fixed* for all (ℓ, t) — i.e., the mechanisms used at (ℓ, t) are c^(ℓ)_t as observed,
  and the transported value is z_t = g_{c^(ℓ)_t}(slots_t) + s_{c^(ℓ)_t} ⊙ u^(ℓ)_t — for
  t > s; positions ≤ s follow the modified observation. The continuation tokens for t > s are
  decoded from the counterfactual z's.
- **do(route^(ℓ)_s := f) (routing intervention).** Force the family routing at (ℓ, s) to f
  (override β), hence the prior π; keep u^(ℓ)_s and all other choices; re-run. This operator
  has **no counterpart in the dropped architecture** (its routing is not a variable).
- **Cycle invariant (INV-1′ analog).** do(token_s := x_s) — rewrite with the factual token,
  same δ_s (seed recorded), same trace — must reproduce the factual sequence.
- **Counterfactual divergence.** For factual continuation y and counterfactual continuation
  ỹ (token sequences over the same horizon): d_cf = W₁(embedding-path(y), embedding-path(ỹ))
  (exact 1-D per-coordinate W₁ on the pooled z-sequences, K4) + token-level disagreement rate
  (Hamming/T, reported separately). Estimator SD reported (E10-style honesty mandate).

## 3. Mathematical foundations

**Theorem A1 (exact abduction).** For every (ℓ, t): u^(ℓ)_t is exactly recoverable and
g_{c} + s_{c} ⊙ u^(ℓ)_t = z_t to floating-point roundoff (≤ 1 ulp per coordinate).
*Proof.* Coordinate-wise affine with positive scale (Thm R3); the abduction is the inverse. ∎

**Theorem A2 (the token model is an SCM; AAP applies).** The parametrization (ATN-2..6)
defines a recursive Markovian structural causal model over the variables
{(c^(ℓ)_t), (z^(ℓ)_t)}: exogenous per token: (c^(ℓ)_t) ~ Cat(p_j(slots)) — note the prior
depends on past endogenous states only (R-ME-3) — and u^(ℓ)_t ~ N(0, I); mechanisms
z^(ℓ)_t = g_{c}(slots_t) + s_{c} ⊙ u_t with slots deterministic functions of past (z, c).
The exogenous space is standard-Borel; recursiveness holds by the strictly-backward slot
structure (Thm S3). Therefore the counterfactual of Def 2.2′ is computed exactly by
abduction–action–prediction, and `SPECS.md` Thm 3.1′ (soundness of AAP) applies verbatim.
*Proof.* Verify the hypotheses of Thm 3.1′: recursive (backward slots), Markovian (one
exogenous pair per node), standard-Borel (Euclidean + finite categories). ∎

**Theorem A3 (cycle exactness).** do(token_s := x_s) with the recorded δ_s and the factual
trace reproduces the factual z-sequence with error bounded only by floating-point
accumulation: max-err ≤ κ_fp · (depth of composed affine maps) · ulp; in particular the
machine-checked gate bound (G-CFE-2: < 1e−9) holds for the normative depths.
*Proof.* The substitution is the identity on every input of the forward computation: z^(0)_s
unchanged ⇒ all slot states unchanged (determinism, M6) ⇒ with (c, u) fixed,
z_t = g_c(slots) + s_c u_t is the same arithmetic as the factual pass. ∎

**Theorem A4 (interventional contrast).** Under do(route^(ℓ)_s := f) with u fixed, the
distribution of z_s is the pushforward of the level-ℓ mechanism mixture of family f — which
differs from the observational posterior r (which mixes over all families). The two operators
are measurable, hence well-defined; their difference is the *routing contrast*
Δ_route = W₁(pusher, posterior) — reported per intervention (gate G-CFE-4).
*Proof.* Pushforward of a mixture by affine transport; measurability by continuity. ∎

**A5 (factual-consistency of decoding).** If decoding is deterministic given z (normative
Mahalanobis decode), the cycle invariant extends to tokens: the counterfactual continuation
equals the factual continuation. *Proof.* Compose A3 with the deterministic decoder. ∎

## 4. Normative requirements (SHALL)

- R-C-1: abduction mode fixed to argmax (posterior-sample mode must be flagged in outputs —
  trace reproducibility is required for interventions).
- R-C-2: every intervention records (operator, position, value, seed of δ) — interventions are
  reproducible bit-exactly (Law L6).
- R-C-3: cycle gate is *machine-checked on every release* (G-CFE-2), 1000 contexts.
- R-C-4: d_cf always reported with estimator SD (E10 mandate inherited from the engine).
- R-C-5: iron-rule interaction: CFE exposes numeric extraction results of counterfactual
  continuations to SERVE for provenance checking (no numeric claims escape uncertified).

## 5. Sub-components

1. `abduce` — full-trace extraction (A1)
2. `intervene_token` — do(token) with fixed-trace replay (A2/A3)
3. `intervene_route` — do(route) (A4) + routing-contrast metric
4. `cycle` — INV-1′ analog checker (A3/A5)
5. `divergence` — d_cf and disagreement metrics with SDs

## 6. Interfaces (binding)

```cpp
namespace cfiml::cfe {
  struct Trace {                       // Θ_obs
    std::vector<std::vector<double>> u;   // [L][T][d] flattened
    std::vector<std::vector<int>>    c;   // [L][T]
    std::vector<int> tokens;  int T;  double nll;  uint64_t delta_seed;
  };
  Trace abduce(stack::Model& m, const std::vector<int>& tokens);
  struct DoSpec { enum Op { TOKEN, ROUTE } op; int pos; int level; int token_value;
                  int family; uint64_t seed; };
  std::vector<int> counterfactual(stack::Model& m, const Trace& tr, const DoSpec& spec,
                                  int horizon);      // AAP replay, fixed trace
  double cycle_check(stack::Model& m, const Trace& tr, int pos);     // 0 expected
  struct CfReport { double d_cf, d_cf_sd, disagreement_rate, routing_contrast; };
  CfReport compare(const std::vector<int>& factual, const std::vector<int>& counterfactual,
                   stack::Model& m);
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-CFE-1 | inversion roundtrip | 10⁵ (z, g, s) triples: ‖g + s⊙u(z) − z‖ < 1e−12 (A1) |
| G-CFE-2 | **cycle invariant** | 1000 random contexts × 3 positions: max token-level cycle error = 0; max z-error < 1e−9 (A3/A5) |
| G-CFE-3 | interventions bite | do(token) on 1000 contexts: d_cf > 0 for ≥ 95%; p99(d_cf) < D_max (no chaotic blowup; D_max from untrained-model calibration, reported) |
| G-CFE-4 | route ≠ token | on 500 cases, |Δ_route| measurably > 0 for ≥ 90% and distributionally distinct from d_cf (KS test p < 0.01) (A4) |
| G-CFE-5 | reproducibility | identical (trace, DoSpec, seed) ⇒ identical counterfactual, bit-exact |
| G-CFE-6 | SD reporting | every d_cf estimate carries a bootstrap SD in evidence files |

## 8. Plain objectives

1. Latent traces extractable and exactly invertible (G-CFE-1).
2. The cycle invariant machine-checked green (G-CFE-2) — the INV-1′ inheritance proven on text.
3. Both intervention operators implemented, reproducible, measurably distinct (G-CFE-3/4/5).
4. All divergence metrics reported with SDs (R-C-4, G-CFE-6); exit code 0.

## 9. Non-goals

Changing STACK internals (hooks only); serving policy or refusal (CERT/SERVE); the certified
business engine's own counterfactuals (that organ is frozen and already shipped); any claim
of *semantic* correctness of counterfactual replies at this stage — Phase V's L-CF gate
measures sensibility on the trained model.
