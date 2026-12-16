# SPEC — COMP-05 STACK: Level Composition, Training & Generation Passes (the ATN)

**Document class:** normative formal specification (independent) — assembles the full model
**Architecture reference:** Design.md §3.2 (ATN-1..11); Law L4, L6
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/stack.h`, `cfim-l/src/stack*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01 KERN, COMP-02 TOK (codebook, ε), COMP-03 MEM, COMP-04 MECH

---

## 1. Scope and responsibility

STACK composes L levels into one model: the abduced-state recurrence (ATN-2), the linear
opinion pool (ATN-7), the **teacher-forced parallel training pass** (exact NLL over a whole
sequence), the **incremental generation pass** with state cache, the optional deep
supervision, parameter counting (Design §9 formula), and the model checkpoint format.
STACK is the component that proves the whole equals the composition of its parts.

**Responsible for:** forward/backward of the assembled model; equivalence of training and
generation passes (the central correctness gate); pooling; checkpointing; parameter formula
exactness. **Not responsible for:** interventions (CFE — though it exposes the hooks),
certificates (CERT), serving (SERVE), optimization loops (TRAIN).

## 2. Definitions (assembled model)

- Level recurrence (ATN-2): h^(0)_t = z_t; for ℓ = 1..L:
  slots from MEM (level ℓ, using h^(ℓ−1)); mechanisms/routing from MECH (level ℓ);
  c^(ℓ)_t = argmax_j r^(ℓ)_{t,j} (default mode); u^(ℓ)_t = (z_t − g_{c}) ⊘ s_{c};
  h^(ℓ)_t = Ψ^(ℓ)( z_t, u^(ℓ)_t, e_c(c^(ℓ)_t) ) with Ψ: [2d + c_e] → H_ψ → d (tanh).
- Pooling (ATN-7): p_θ(z_t | z_{<t}) = Σ_ℓ α_ℓ p^(ℓ)(z_t | z_{<t}), α = softmax(a ∈ R^L)
  (learned, context-independent — normative first generation; context-dependent pooling is a
  disclosed future option requiring new gates).
- Training loss (ATN-11): L = −(1/N) Σ_t log p_θ(z_t | z_{<t}); optional deep supervision:
  + λ_aux (1/N) Σ_t Σ_ℓ −log p^(ℓ)(z_t | ·) with λ_aux persisted (default 0.1).
- Generation (ATN-9): pooled per-level priors; mechanism c sampled at temperature τ; u ~
  N(0,I); z = g_c + s_c ⊙ u; next token by SERVE's decoder; z appended as the new observation.

## 3. Mathematical foundations

**Theorem S1 (pooling normalizes).** If each p^(ℓ) is a density and α ∈ Δ^L, then
Σ_ℓ α_ℓ p^(ℓ) is a density. *Proof.* Nonnegative and integrates to Σ α_ℓ = 1. The pooled
model is a Gaussian mixture with (Σ_ℓ n_slots) components — closed-form exact. ∎

**Theorem S2 (parallel-by-level training).** Fix a level ℓ. Every quantity needed to evaluate
p^(ℓ)(z_t | z_{<t}) for all t is a function of the h^(ℓ−1) sequence alone (slots at level ℓ
are built from h^(ℓ−1)_{<t}; routing summaries from h^(ℓ−1)_{t−1}). Hence a training pass is
L sequential level computations, each parallel over N positions: total sequential depth L,
work O(N·L·(W+F·m)·cost) — the training parallelism class of the dropped architecture,
without its O(N²) matrix.
*Proof.* Induction on ℓ: level 1 slots depend on h^(0) = z only (observations); assuming
h^(ℓ−1) fully computed, level-ℓ conditionals at different t share no mutable state (MEM
policy W writes are a function of the same h^(ℓ−1) stream, computed identically regardless of
evaluation order — deterministic, M6). ∎

**Theorem S3 (incremental generation correctness & cost).** The state S_t = (h^(ℓ)_s for
s ≤ t, all ℓ; bank states; ring buffer of last W states per level) is a sufficient statistic:
p_θ(z_{t+1} | z_{≤t}) is computable from S_t in O(L·(W+F·m)) mechanism evaluations, no
dependence on t. *Proof.* Slot dependency structure is strictly backward (ATN-3); the window
is the last W states; topic writes touch one slot per family. ∎

**Theorem S4 (bounded NLL on the normative domain).** Assume (i) MEM-standardized slot inputs
(per-dim |m| ≤ 50), (ii) Lipschitz nets with documented weight bounds, (iii) s ≤ s_max
persisted, (iv) codebook rows bounded ‖E[v]‖ ≤ B_E, (v) z_t standardized. Then for every t:
−log p_θ(z_t | ·) ≤ log(1/α_min) − log p_min − (d/2)log 2π − d·log s_max + Σ_k (z_tk−g_k)²/(2 s_min²)
with the quadratic term bounded by d(B_z+B_g)²/(2 s_min²): training NLL is finite and the
gradients of Thm R2 are bounded — no divergence pathway exists on the domain.
*Proof.* p_θ ≥ α_min p^(ℓ) ≥ α_min p_j N ≥ the displayed lower bound; take −log. ∎

**Theorem S5 (parameter formula).** The exact parameter count is
N(θ) = V·d + L·[ (d+c_c)d_m + c_c + (d_m+c_t)H + H + H·2d + 2d + (2d+c_e)H_ψ + H_ψ·d + d +
routing( (d_m+c_f)H_r + H_r·F′ + H_r·m + … ) + codes + α ] — bit-exact against the
implementation's own counter (gate G-S-8); Design §9 table entries are instances of this
formula. ∎ (arithmetic, machine-checked)

**Theorem S6 (receptive field).** The direct receptive field of level ℓ is its window W plus
topic slots (unbounded reach through writes); through the h-recurrence the composed direct
window reach is ≥ ℓ·W tokens. This is a *lower* bound on reach; the effective long-range
binding quality is measured by gate L-LR (Phase V) — not claimed by theorem.
*Proof.* h^(ℓ) depends on h^(ℓ−1) of the previous W positions, inductively. ∎

**S7 (deep supervision identity).** Each auxiliary level NLL admits the same exact
responsibility gradients (Thm R2 applied per level). ∎

**S8 (checkpoint identity).** The checkpoint stores every parameter and every running
statistic with %.17g; load ⇒ evaluate ⇒ bit-identical NLL (floating-point determinism given
identical evaluation order — enforced by fixed loop structure). ∎

## 4. Normative requirements (SHALL)

- R-S-1: training pass computes ATN-11 exactly — closed forms only, zero sampling.
- R-S-2: **the two passes must agree**: teacher-forced parallel evaluation of p_θ(z_t | z_{<t})
  and incremental state-cached evaluation return identical values (bit-tolerance 1e−12) —
  this is the central correctness property of the architecture (gate G-S-1).
- R-S-3: abduction mode normative default = argmax responsibility (posterior-sample mode
  available, flag-controlled; mode recorded in the checkpoint).
- R-S-4: parameter counter exposed; G-S-8 exact against Thm S5 formula.
- R-S-5: checkpoint v1 format: header (magic, dims, seeds, ε, modes), parameters, running
  statistics, α, τ; round-trip bit-exact.
- R-S-6: deterministic training-pass batching: fixed window order, fixed accumulation order.
- R-S-7: backward pass = analytic gradients assembled from MECH/MEM/Ψ backwards; finite-
  difference verification is a gate (G-S-6), not a substitute.

## 5. Sub-components

1. `level` — one level = MEM(level) + MECH(level) + Ψ^(ℓ), orchestrated
2. `pool` — α pooling, pooled log-density (S1)
3. `forward_train` — teacher-forced parallel pass (S2) with NLL + aux losses
4. `forward_gen` — incremental state machine (S3): `push(z)` → `predict()` distribution
5. `backward` — analytic gradients, R2-based
6. `checkpoint` — format, save/load, identity (S8)
7. `counter` — parameter accounting (S5)

## 6. Interfaces (binding)

```cpp
namespace cfiml::stack {
  struct StackConfig {           // C_V / C_X instances of Design §9
    int L, d, d_m, H, H_psi, W, F, m, V; double eps; uint64_t seed;
    double lambda_aux = 0.1; int abduction_mode = 0; /*0=argmax,1=sample*/
  };
  struct Model {
    static Model init(const StackConfig& c, const tok::Codebook& cb);
    // Training pass over a framed window (tokens -> exact NLL; analytic grads if grads!=nullptr)
    double train_pass(const int* tokens, int n, double* grads /*or null*/);
    // Generation state machine
    void   push_observation(int token);              // updates state (S3)
    double logp_next(const double* z_query) const;    // pooled density of a candidate z
    void   sample_next(double tau, int& tok_out, double& logp_out, kern::RNG&); // w/ SERVE decode hook
    long   count_params() const;                     // vs Thm S5 formula
    void   save(const std::string& path) const;  static Model load(const std::string& path);
    // CFE hooks (used by COMP-06): latent trace access, forced-routing entry, replay entry
    const std::vector<double>& u_trace(int level) const;
    const std::vector<int>&    c_trace(int level) const;
  };
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-S-1 | **pass equivalence** | 10³ random tokens through train_pass vs push/logp_next path: max |Δ logp| < 1e−12 (Thm S2/S3 agreement) |
| G-S-2 | normalization | small synthetic model (V=64, d=8): MC integral of pooled density over a grid = 1 ± 1e−3 (S1) |
| G-S-3 | linear scaling | runtime of train_pass at N = 2k vs 8k: ratio ∈ [3.6, 4.4] (linear in N; no O(N²)) |
| G-S-4 | checkpoint identity | save→load→train_pass NLL bit-identical (S8) |
| G-S-5 | ε-sensitivity | synthetic model, ε vs ε/2 dequantization: |NLL difference| < 0.01 nats/token (Lemma T3 measured end-to-end) |
| G-S-6 | full-model gradients | analytic vs central finite differences (small config): rel err < 1e−4 on 100 tokens |
| G-S-7 | determinism | two identical runs: identical NLL, identical sampled tokens given fixed seed |
| G-S-8 | parameter count | count_params() == Thm S5 formula evaluation, exact integer equality |

## 8. Plain objectives

1. Assembled model with both passes; all 8 gates green; exit code 0.
2. Evidence files proving pass-equivalence (G-S-1) and exact normalization (G-S-2) — the two
   properties that make this architecture sound.
3. Checkpoints round-trip bit-exactly with modes and ε persisted.
4. C_V configuration instantiates and runs (untrained) end-to-end: tokens in, NLL and
   samples out, no training performed (Law L8).

## 9. Non-goals

Optimization loops and schedules (TRAIN); interventions beyond the exposed hooks (CFE);
support/refusal logic (CERT); decode-to-token policy (SERVE — Model.sample_next takes the
decoder as an injected hook during Phase V; in this round the stub decoder is nearest-row).
