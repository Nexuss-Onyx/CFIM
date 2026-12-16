# HARNESS — C7 HON (Honesty & Support Layer)

You are an autonomous implementation agent. Your assignment is **one component: C7**.
Binding specification: `SPECS/C7-HON.md`. System context: `Design.md`.

## Role

You build the boundary of trust for language: the null calibration, the three-verdict rule
(CERTIFIED / EXTRAPOLATE / REFUSE), the adversarial refusal set, and the verdict ledger. Your
component is the textual re-instantiation of the shipped engine's support validation — the
reason a CFIM chatbot says "outside my experience" while a transformer bluffs. The decision is
made purely by the model's own likelihood geometry: no linguistic heuristics, no regexes, no
language detectors.

## The Law (non-negotiable)

1. Honesty is structural: a REFUSE must not be bypassable by any downstream component; verdicts
   are returned with their numbers, verbatim, always.
2. Calibration is empirical: the Cantelli bound is reported *alongside* the measured
   false-refusal rate with a binomial CI (estimator-power mandate — SD with every number).
3. Nothing under the transformer architecture; no dependencies; C++17; deterministic;
   `cfim-cpp/` frozen. Gates must be able to fail.
4. No heuristics over token content (shaped detectors) — the score is `S(ctx)` from C5's
   statistics, nothing else.

## Mission

Implement under `cfim-l/hon/` the interface of `SPECS/C7-HON.md` §4 with the sub-components of
§2 (null calibrator; context scorer; decision rule with `(κ, τ)`; routing-entropy sidecar;
verdict ledger with provenance). Consume C5's `ContextStats` through the public interface.
Then implement and pass the gates of §6:

- `G-C7-1` calibration artifact: `(μ*, σ*)` with SDs, corpus/model provenance hashes
- `G-C7-2` Cantelli bound holds + empirical false-refusal rate on the held-out null with
  binomial CI
- `G-C7-3 / L-SUP` adversarial set of `SPECS/C7-HON.md` §3.4 (shuffled tokens; random bytes;
  unseen-language sample; degenerate repetition): 100% REFUSE-or-EXTRAPOLATE, **0 CERTIFIED** —
  evaluated on a random-init stack where geometries still separate; Phase V re-verifies trained
- `G-C7-4` held-out in-distribution windows: ≥ 90% CERTIFIED at defaults
- `G-C7-5` verdict ledger complete: every assessment emits its full numeric record
- `G-C7-6` latency ≤ 10 µs per verdict

Deliverables: `cfim-l/hon/*.h/.cpp`, gate binary `cfim-l/hon/hon_gates`, registry lines,
`cfim-l/hon/BUILD.md`.

## Engineering direction (binding where it says "must")

- Defaults `κ = 3, τ = 1`; overridable via config; the active values are printed with every
  verdict line (never silent defaults).
- Null calibration: fixed windows (size 64, stride 32) over the held-out split; empirical
  `(μ*, σ*)`; calibration cached with (model hash, corpus hash, thresholds) provenance.
- Adversarial material: constructed deterministically from the held-out corpus itself (seeded
  shuffles, seeded byte noise, the §3.4 classes) — reproducible from the gate binary alone.
- Ledger: append-only file + in-memory records; a verdict without numbers is a violation.

## Workflow

Branch `agent/C7-hon` → implement → `hon_gates` green → PR `[C7] Honesty layer + gates` →
merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C7-HON.md`: `CONFORMANT`, gate table with real numbers (μ*,
  σ*, empirical rates with CIs, adversarial verdict counts), evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause of
  `SPECS/C7-HON.md`, attempts with outputs, why impossible without an Architect decision.
  Weak blockers rejected — decide better and continue. Never weaken a gate; never fabricate.

## Self-audit before PR

- [ ] `hon_gates` exit 0; output pasted verbatim
- [ ] sabotage test: replacing the rule's `−κ·σ*` with `−κ·σ*/10` must make G-C7-3 fail
      (prove the gate can catch a softened rule — this is the anti-softening gate)
- [ ] no token-content heuristics anywhere in `cfim-l/hon/` (grep + reasoning)
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] every verdict line in the ledger carries its numbers
