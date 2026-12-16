# SPEC — COMP-09 TRAIN: Training System Architecture (design + synthetic exactness)

**Document class:** normative formal specification (independent)
**Architecture reference:** Design.md §3.2 (ATN-11), §8–9; inherited: `SPECS.md` §6.2′–6.3′,
Thm 8.2′, 8.3; Law L4, L6, L8
**Status:** FROZEN for the architecture round — **architecture only**: the trainer is built
and validated on synthetic scale; the real Phase-V campaign is a later round (Law L8).
**Implementation root:** `cfim-l/include/cfiml/train.h`, `cfim-l/src/train*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01..06 (model, gradients, traces), COMP-02 TOK (framed corpus windows)

---

## 1. Scope and responsibility

TRAIN owns the optimization machinery around the exact NLL: batching over framed windows,
Adam with cosine decay, gradient accumulation, checkpoint cadence and resume, the held-out
protocol, early stopping, the live-sample hook, the Phase-II dialogue-alignment design
(guarded MMD + cycle loss, inherited from the shipped engine's trainer), the determinism
contract, and the **parameter-budget arithmetic** for Phase X. In this round TRAIN's gates
prove exactness and machinery on synthetic data only.

**Responsible for:** the loop, schedules, resumability, evaluation protocol, budget
arithmetic. **Not responsible for:** gradients (STACK/MECH own them — TRAIN consumes),
corpora (TOK), verdicts (CERT).

## 2. Definitions

- **Batch.** A set of framed windows (TOK R-T-5) of length N ≤ N_max; batch size B (default
  16); gradient accumulation over micro-batches (default 4).
- **Schedule.** Adam (β₁ 0.9, β₂ 0.999, ε 1e−8), base lr η₀, cosine decay to 0.1·η₀ over S
  steps, warmup W_u linear steps; all persisted.
- **Held-out protocol.** Hash-based disjoint split (corpus-file, window-level, seed-fixed);
  evaluation NLL every E_eval steps on the frozen held-out set; early stop patience P.
- **Live-sample hook.** Every E_live steps, generate a fixed-prompt sample at τ=0.8 and
  write it to the training log (the anti-fakery window: learning is visible as it happens).
- **Phase-II alignment (design, inherited).** On dialogue pairs: MMD² between generated
  reply embeddings and real reply embeddings conditioned on the context, with the
  **split-half null significance guard** (fires the corrective step iff model-MMD >
  2×null-MMD; the guard that saved the engine from noise-chasing — run-3 lesson), plus the
  cycle loss λ_c·E|cycle error| (CFE). Guard-firing counters are reported (0-firing in the
  identified regime is *correct*, as the engine proved).
- **Budget arithmetic (Design §9).** N(θ) formula of Thm S5; C_V and C_X instances.

## 3. Mathematical foundations

**Theorem TR1 (exact gradients, zero estimator variance).** The training gradient of ATN-11
is Σ_t Σ_j r_{t,j} ∇_θ log(p_j N_j) (Thm R2) — computed analytically; no sampling appears in
the objective or its gradient. Consequence: gradient noise is only minibatch noise
(controllable by B), not estimator noise. *Proof.* Thm R2 applied per token; pooling is a
fixed convex combination (S1). ∎

**Theorem TR2 (Adam convergence, local).** Under L-smoothness of the batch loss and the
Polyak–Łojasiewicz condition in the fine-tune basin, Adam with η ≤ 1/L converges linearly to
the basin's optimum; the schedule (cosine) preserves the descent property under the standard
non-increasing step-size condition. *Reference:* Kingma & Ba 2015 (convex case); Reddi et
al. 2018 (non-convex counterexamples and conditions) — the PL-basin statement follows the
engine's Thm 8.3 analysis. ∎ (No global claim is made — honesty inherited.)

**Theorem TR3 (held-out NLL generalization bound).** With per-window NLL in [0, M_w]
(bounded by Thm S4's domain conditions), the empirical held-out NLL deviates from its
expectation by at most M_w·√(log(2/δ)/2n_h) with probability 1−δ (McDiarmid) — the C_V
evaluation protocol inherits the engine's Thm 8.2′ discipline with the window-level bounded
difference.
*Proof.* Swapping one window changes the mean by ≤ M_w/n_h; McDiarmid. ∎

**Theorem TR4 (guard significance).** The split-half null MMD estimator is unbiased for the
MMD of same-law pairs (Thm K5); firing the corrective step only when model-MMD exceeds 2×
the null bounds the false-firing probability by the null's tail (Chebyshev on the U-statistic:
P(null ≥ 2·E[null]) ≤ 1/4 conservatively; in practice measured — the engine's NC discipline
requires the measured null distribution, which TRAIN emits as calibration evidence).
*Proof.* K5 + Markov/Chebyshev on the positive null statistic. ∎

**TR5 (determinism and resume).** Training state = (θ, Adam moments, step, schedule phase,
RNG states, window cursor). Persisting and reloading it yields bit-identical subsequent
steps (fixed accumulation order, R-S-6). *Proof.* All updates are deterministic arithmetic
with persisted state. ∎

**TR6 (budget arithmetic, normative).** C_V ≈ 3.1M and C_X ≈ 131M ± 5% by the Thm-S5
formula; G-TR-6 verifies the implementation's parameter counter against the formula for
both configs (no run needed — arithmetic is a correctness gate, like the engine's budget
discipline). ∎

**TR7 (no leakage).** The held-out split is a pure function of (corpus bytes hash, seed);
regenerating it reproduces the identical split — leakage is detectable by hash comparison
(gate).

## 4. Normative requirements (SHALL)

- R-TR-1: the loop consumes only STACK's train_pass + analytic gradients (Law L4); any
  auxiliary loss must be gated against the exact NLL on a synthetic probe before activation.
- R-TR-2: Adam state + RNG + cursors persisted; resume bit-exact (TR5).
- R-TR-3: held-out split by content hash, never by random index alone (TR7).
- R-TR-4: live-sample hook and per-step loss/NLL log emitted (the visibility contract).
- R-TR-5: Phase-II code path exists but is inert by default (guarded; firing counters
  reported) — mirroring the engine's identified-regime behavior.
- R-TR-6: all synthetic gates in §7 run in ≤ 10 minutes total on one CPU core (machinery
  scale, not campaign scale — Law L8).
- R-TR-7: budget table emitted from the formula + counter cross-check for C_V and C_X.

## 5. Sub-components

1. `loop` — batching, accumulation, schedule, logging
2. `opt` — Adam state, cosine, warmup
3. `resume` — checkpoint cadence, bit-exact reload
4. `eval` — held-out NLL protocol, early stop, TR3 intervals
5. `phase2` — guarded alignment + cycle loss (inert by default, R-TR-5)
6. `budget` — formula evaluation, counter cross-check (TR6)
7. `live` — fixed-prompt sampling hook

## 6. Interfaces (binding)

```cpp
namespace cfiml::train {
  struct TrainConfig { int B=16, micro=4, S, E_eval, E_live, P; double eta0, lambda_cycle=1.0;
                       uint64_t seed; std::string corpus_glob; };
  struct Trainer {
    Trainer(stack::Model& m, const TrainConfig& c);
    void run(int steps);                        // consumes framed windows from TOK
    double heldout_nll();                       // with TR3 interval
    void save(const std::string& dir) const;    // θ + moments + cursors + RNG
    static Trainer resume(stack::Model& m, const std::string& dir);
    long  params() const;                       // counter cross-check
  };
  std::string budget_table();                   // C_V / C_X formula instances (TR6)
}
```

## 7. Conformance gates (synthetic scale only — Law L8)

| Gate | Check | Pass condition |
|---|---|---|
| G-TR-1 | gradient exactness | full-model analytic grads vs central finite differences on a 2-level toy (V=64, d=16): rel err < 1e−4 (TR1 end-to-end) |
| G-TR-2 | the loop learns (machinery proof) | synthetic repeating pattern (period-8 token cycle): NLL falls ≥ 30% from init within 2000 steps; final NLL < H(pattern)+0.5 nats (the objective is exact and the machinery descends) |
| G-TR-3 | determinism + resume | stop at step 1000, resume: subsequent NLLs and sampled tokens bit-identical to an uninterrupted run (TR5) |
| G-TR-4 | no leakage | split regeneration hash-identical; held-out windows disjoint from training windows (TR7) |
| G-TR-5 | visibility | loss + NLL + live samples appear in the log at the configured cadence (evidence files) |
| G-TR-6 | budget arithmetic | parameter counter == formula for C_V and C_X exactly; table emitted (TR6) |
| G-TR-7 | Phase-II guard inert | default run: corrective steps = 0, counters reported; forced misalignment on synthetic: guard fires (fires-when-needed proof) |

## 8. Plain objectives

1. Trainer machinery complete and green on all 7 synthetic gates, exit code 0, ≤ 10 min total.
2. Evidence that the exact objective descends (G-TR-2) — the machinery proof deferred-scale.
3. Bit-exact resume proven (G-TR-3); split integrity proven (G-TR-4).
4. Budget table for Phase X emitted and counter-verified (G-TR-6).
5. Phase-V campaign plan (steps, hours, hardware) written into the training README from the
   measured synthetic throughputs — numbers, not promises.

## 9. Non-goals (this round)

The real training campaign on `data/` (Phase V round, Law L8); distributed training;
mixed precision (Phase-X options with their own gates); any claim about converged quality.
