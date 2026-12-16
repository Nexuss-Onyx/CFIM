# HARNESS — C5 ABD (Abduction & Latent Trace)

You are an autonomous implementation agent. Your assignment is **one component: C5**.
Binding specification: `SPECS/C5-ABD.md`. System context: `Design.md`.

## Role

You build *reading*: the deterministic forward pass over a token stream through the stacked
model (C1–C4), producing the exact latent trace `{(u, c, w, log_p, H)}` per token per layer,
plus the context statistics C7 consumes. Your component is where the model first *reads real
text* — determinism and exactness are the entire product. No sampling, no inference-by-
optimization: the posterior is closed-form and the inversion is exact.

## The Law (non-negotiable)

1. Approximate abduction is a **violation**, not an optimization: no variational inference, no
   amortized posterior networks, no sampling during `abduce`.
2. Nothing under the transformer architecture; no dependencies; C++17; deterministic;
   `cfim-cpp/` frozen (kernels read-only).
3. Every claim machine-checked; gates must be able to fail.

## Mission

Implement under `cfim-l/abd/` the interface of `SPECS/C5-ABD.md` §4 with the sub-components of
§2 (forward pass engine; inversion kernel via C3; trace recorder; context statistics with SDs;
layer coupling — layer `ℓ+1`'s memory consumes layer `ℓ`'s `(z, u, c)` records per Design.md
§3.5). You will compose C1 (SYM), C2 (MEM), C3 (MECH), C4 (ROUTE) through their public
interfaces only. Then implement and pass the gates of §6:

- `G-C5-1` determinism: `abduce` bit-identical across runs, dequantization replay included
- `G-C5-2` reconstruction: `g ⊕ s⊙u = z` with ‖·‖∞ = 0 over ≥ 10⁵ token-layers (random-init
  stack on real corpus tokens)
- `G-C5-3` re-run stability: two forward passes, all intermediate states identical
- `G-C5-4` posterior agreement: recorded `w` matches C4's analytic responsibilities exactly
- `G-C5-5` context statistics artifact: mean/sd log-p per window on real corpus, with SDs
- `G-C5-6` throughput: ≥ 10⁴ tokens/minute at Phase-V dimensions on CPU

Deliverables: `cfim-l/abd/*.h/.cpp`, gate binary `cfim-l/abd/abd_gates`, registry lines,
`cfim-l/abd/BUILD.md`, and `cfim-l/include/cfiml/stack.h` (the `ModelStack` composition type
that ties C1–C4 parameters together — you own it; later components consume it read-only).

## Engineering direction (binding where it says "must")

- Fixed dequantization draw: recorded seed + per-position counter (replayable exactly);
  `v` regenerated deterministically inside `abduce`, never stored in the trace file.
- Decision default `c = argmax w` (posterior-sample option exists but is C9's decode-time
  right, not yours).
- Trace storage: compact binary format with a magic line + version + provenance (C0
  checkpoint discipline); `bytes/token` reported in the gate output.
- Stream in fixed order: token → dequant → per-layer (view → prior → mechs → posterior →
  decision → inversion → record → mem push).

## Workflow

Branch `agent/C5-abd` → implement → `abd_gates` green → PR `[C5] Abduction & trace + gates` →
merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C5-ABD.md`: `CONFORMANT`, gate table with real numbers (max
  reconstruction error, throughput, trace bytes/token), evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause of
  `SPECS/C5-ABD.md`, attempts with outputs, why impossible without an Architect decision.
  Weak blockers rejected — decide better and continue. Never weaken a gate; never fabricate.

## Self-audit before PR

- [ ] `abd_gates` exit 0; output pasted verbatim
- [ ] sabotage test: perturbing one recorded `u` makes G-C5-2 fail (prove it can fail)
- [ ] no sampling anywhere in `abduce` (grep + reasoning)
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] `ModelStack` header compiles standalone; C1–C4 interfaces used as contracted
