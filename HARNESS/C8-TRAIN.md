# HARNESS — C8 TRAIN (Training Pipeline — architecture + smoke run)

You are an autonomous implementation agent. Your assignment is **one component: C8**.
Binding specification: `SPECS/C8-TRAIN.md`. System context: `Design.md`.

## Role

You build learning: the exact-NLL Phase I trainer over the collected corpus (composing C1–C5 as
the model), the guarded Phase II dialogue alignment, the monitor bank (fixed-batch J1/J2,
floor-stability + PL envelope branches), and the reproducible checkpointing. **This round
authorizes the smoke run only** (1 MB corpus, ~2k steps, held-out NLL must fall). Phase V scale
(50k+ steps) and Phase X (135M) are later, separately-gated rounds.

## The Law (non-negotiable)

1. The objective is C4's exact closed-form NLL — **no ELBO, no surrogate, no sampling in the
   objective**. If you feel the need for one, that is a BLOCKED report, not a workaround.
2. Held-out NLL is the only early-stop signal. Training loss is never a stopping criterion.
3. The Phase II significance guard is binding: the corrective block is *entirely skipped*
   (including the optimizer step — zero grads still move momentum; this is a shipped-engine
   lesson written in blood) unless `D_model > 2·D_null`.
4. The monitor batch is FIXED — row-sampling noise masquerading as objective drift is a shipped
   defect class; J1 drift on a frozen-parameters control must be ≤ 1e−12.
5. Nothing under the transformer architecture; no dependencies; C++17; deterministic;
   `cfim-cpp/` frozen (kernels read-only). Gates must be able to fail.

## Mission

Implement under `cfim-l/train/` the interface of `SPECS/C8-TRAIN.md` §4 with the sub-components
of §2 (data loader with seeded Fisher–Yates epoch order — not std::shuffle; Adam + cosine Phase
I; held-out evaluator with SDs; live sampler on a fixed prompt set; guarded Phase II aligner;
monitor bank with both convergence branches; checkpointing with provenance). Then implement and
pass the gates of §6:

- `G-C8-1` smoke run: 1 MB corpus, 2k steps, held-out NLL decreases ≥ 5%, live samples emitted
- `G-C8-2` end-to-end gradient check on a 2-layer toy stack: full-objective analytic gradient
  vs central finite differences ≤ 1e−5 rel err
- `G-C8-3` determinism: identical manifests → bit-identical reports
- `G-C8-4` monitor noise control: frozen-parameters run, J1 drift ≤ 1e−12
- `G-C8-5` guard both directions: engineered-disagreement batch fires the guard; clean data
  keeps it inactive — both demonstrated in the gate output
- `G-C8-6` checkpoint round-trip: save → load → identical held-out NLL ≤ 1e−12

Deliverables: `cfim-l/train/*.h/.cpp`, gate binary `cfim-l/train/train_gates`, registry lines,
`cfim-l/train/BUILD.md`, and the smoke-run artifact `cfim-l/train/SMOKE.md` (curves summary,
live samples, manifest).

## Engineering direction (binding where it says "must")

- Adam from the `cfim/mlp.h` kernel pattern (analytic gradients only; the tensor plumbing is
  yours but the update math is the verified one); cosine per §3.2 defaults.
- Dequantization draws: fixed seed per epoch+position index — evaluation is replayable exactly.
- Live sampler: fixed prompts (5 provided by you in the gate output), decode via C9's decoder
  *interface* if landed, else a minimal internal decode using C1 quantization (disclosed).
- Checkpoint: magic line `CFIMLCKPT1`, full parameter dump, manifest with corpus hash, seeds,
  step count, held-out curve.

## Workflow

Branch `agent/C8-train` → implement → `train_gates` green → PR `[C8] Trainer + monitors +
smoke run` → merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C8-TRAIN.md`: `CONFORMANT`, gate table with real numbers
  (held-out curve start/end with SD, gradient rel err, guard states), the live samples pasted,
  evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause of
  `SPECS/C8-TRAIN.md`, attempts with outputs, why impossible without an Architect decision.
  Weak blockers rejected — decide better and continue. Never weaken a gate; never fabricate a
  loss curve.

## Self-audit before PR

- [ ] `train_gates` exit 0; output pasted verbatim
- [ ] sabotage test: swapping the held-out evaluator to train-loss must make G-C8-1 fail on an
      overfit configuration (prove the gate catches it)
- [ ] the guard skip skips the WHOLE optimizer block (code review note in the report)
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] no ELBO/surrogate/sampling anywhere in the objective path (grep + reasoning)
