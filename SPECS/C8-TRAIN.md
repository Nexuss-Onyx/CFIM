# SPECS/C8 — TRAIN: Training Pipeline (architecture; execution gated to Phase V)

Authority: L1. Component of CFIM-L. C++17, dependency-free.
**Scope note (binding): this round implements the pipeline and its monitors; the large training
run is authorized in a later round. The trainer must run end-to-end on a 1 MB smoke corpus with
falling loss before conformance is claimable — that smoke run is part of this component's gates.**

## 1. Scope and responsibility

TRAIN owns learning: the exact-NLL Phase I over the collected corpus (C1–C5 as the model
definition), the Phase II dialogue alignment (guarded, MMD-patterned), and the monitors that
make training observable and honest (loss curves, held-out NLL, live samples, convergence
monitors with the Thm 8.3-patterned floor-stability logic that C0 proved in production).

## 2. Sub-components

1. **Data loader** — streams token batches from `data/` (corpus manifest with sources; fixed
   epoch order by seeded shuffle — the engine's Fisher–Yates, not std::shuffle).
2. **Phase I optimizer** — Adam + cosine decay over `J = (1/T)Σ_{ℓ,t} −log p(z^{(ℓ)}_t | ·)`
   (C4's exact objective; gradients analytic via C3/C4 kernels; no autodiff library).
3. **Held-out evaluator** — periodic NLL on the held-out split (the only loss that counts),
   reported with SD; dequantization fixed-seed (deterministic evaluation).
4. **Live sampler** — every K epochs, decode a fixed prompt set through the generation path so
   learning is *visible* (sentences appear as loss falls; never hidden).
5. **Phase II aligner** — dialogue-pair alignment with the significance guard: the corrective
   MMD-style step fires only if the model's dialogue discrepancy exceeds 2× its own split-half
   null (C0's guarded-Phase-II pattern; Adam block entirely skipped when inactive — the lesson
   that zero-grad steps still move momentum is law here).
6. **Monitor bank** — J1 (smooth NLL on a **fixed** monitor batch — C0's lesson: row-sampling
   noise masquerades as drift), J2 (J1 + alignment terms), floor-stability logic, PL envelope
   fit on smoothed J2 with the floor-stability branch when corrective steps = 0.
7. **Checkpointing** — full parameter dump + provenance (corpus hash, config, step, loss) —
   the C0 format discipline (magic line, versioned).

## 3. Formal specification

### 3.1 Objective (binding)

`J(Θ) = −(1/T)·Σ_{ℓ=1..L}Σ_{t=1..T} log p_Θ(z^{(ℓ)}_t | z^{(ℓ−1)}_{≤t})` — closed form via C4;
by Theorem DQ (C1) it upper-bounds the normalized discrete NLL; both reported.

**Theorem (gradient exactness).** All gradients reaching the optimizer are analytic (C3 §3.2,
C4 §3.5); the gate suite's finite-difference checks (G-C3-3, G-C4-4) therefore certify the
trainer's backward path up to composition — verified end-to-end by G-C8-2 (full objective
gradient check on a 2-layer toy stack).

### 3.2 Schedule (Phase V defaults; reported, not silent)

Adam (`β₁ 0.9, β₂ 0.999, ε 1e−8`), peak lr `3e−4`, cosine decay to `3e−5`, warmup 5%, batch
= 512 tokens × 64 contexts, steps: smoke 2k / Phase V 50k–150k. Early stop on held-out NLL
plateau (patience 10 evals) — held-out NLL is the only early-stop signal (no train-loss stop).

### 3.3 Phase II guard (binding)

Let `D_model` = dialogue-discrepancy statistic, `D_null` = its split-half null on the same
batch. The corrective step is **active iff `D_model > 2·D_null`** (significance guard); when
inactive, the entire optimizer block is skipped (no momentum drift). Monitor reports
`D_model, D_null, active/inactive` every evaluation — the engine's 0/25 firing is the healthy
identified-regime precedent, not a failure.

### 3.4 Convergence monitor (Thm 8.3 pattern)

J1 on a fixed monitor batch; J2 = J1 + λ·alignment; convergence declared only via:
(a) floor-stability branch (corrective steps = 0 and J1 floor drift ≤ 0.01 over the tail), or
(b) PL envelope fit on 3-epoch-smoothed J2 within the 1.3× + 0.10 tolerance. Both branches
machine-reported. (The engine's T-6′ dual-branch design, verbatim in spirit.)

### 3.5 Reproducibility

Every run writes a manifest: seeds (data, init, dequant), config, corpus hash, step count,
held-out curve. Re-running the manifest reproduces the run bit-identically on the same compiler.

## 4. Interface contract (normative)

```
namespace cfiml::train {
  struct TrainConfig { int steps, batch_ctxs, ctx_len; double peak_lr; int eval_every,
                       sample_every; std::string corpus_manifest; uint64_t seed; };
  struct TrainReport { std::vector<double> j1_curve, j2_curve, heldout_curve;
                       double heldout_final, heldout_sd; bool converged; std::string branch;
                       int corrective_steps; std::vector<std::string> live_samples;
                       std::string manifest; };
  struct Trainer { TrainReport fit(ModelStack&, const Corpus&, const TrainConfig&); };
}
```

## 5. Objectives

1. Smoke run: 1 MB corpus, 2k steps, held-out NLL strictly decreases over the run (≥ 5%
   improvement) with live samples emitted (G-C8-1).
2. End-to-end gradient check: full-objective analytic gradient vs central differences on a
   2-layer toy stack, ≤ 10⁻⁵ rel err (G-C8-2).
3. Determinism: identical manifests → bit-identical reports (G-C8-3).
4. Monitor bank: J1 fixed-batch drift on a frozen-parameters control run = 0 (≤ 1e−12) — the
   monitor-noise regression test (G-C8-4).
5. Phase II guard: on the smoke corpus, guard state reported every eval; with a synthetic
   dialogue batch engineered to disagree, the guard fires; on clean data it stays inactive —
   both directions demonstrated (G-C8-5).
6. Checkpoint round-trip: save → load → identical held-out NLL (≤ 1e−12) (G-C8-6).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C8-1 | smoke training | held-out NLL falls ≥ 5%, samples emitted |
| G-C8-2 | gradient exactness (stack) | ≤ 1e−5 rel |
| G-C8-3 | determinism | bit-identical |
| G-C8-4 | monitor noise control | ≤ 1e−12 drift frozen |
| G-C8-5 | guard both directions | fires / stays inactive as engineered |
| G-C8-6 | checkpoint round-trip | ≤ 1e−12 |

## 7. Non-goals (this round)

No Phase V full run (50k+ steps) — gated; no Phase X scaling; no hyperparameter search beyond
defaults; no distributed training. The pipeline's job now is to be *correct and observable*, and
to prove it can make loss fall on real collected text.
