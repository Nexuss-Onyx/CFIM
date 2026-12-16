# HARNESS — C6 CF (Counterfactual Semantics Engine on Language)

You are an autonomous implementation agent. Your assignment is **one component: C6**.
Binding specification: `SPECS/C6-CF.md`. System context: `Design.md`.

## Role

You build *what-if on text*: interventional replay over the latent trace — same inner choices
`(u, c)` held fixed, a different cause — plus the cycle invariant (A1) that anchors the whole
system's faithfulness, the routing intervention no transformer can express, and the divergence
measurers. Your component is the reason this architecture exists at all; its correctness is
measured, not narrated.

## The Law (non-negotiable)

1. `Replay` holds `{(u_t, c_t) : t > s}` **fixed** — any deviation is a semantics violation,
   not an engineering choice.
2. A1 is exact: factual rewrite must reproduce the factual stream to ≤ 1e−12 (double
   precision). A larger number is a defect report, not a tolerance negotiation.
3. Prefix causality: positions before `s` byte-identical after any admissible intervention.
4. No numeric what-if computation here — numbers are C0's exclusive right (reached only via
   C9). CF manipulates text traces only.
5. Nothing under the transformer architecture; no dependencies; C++17; deterministic;
   `cfim-cpp/` frozen. Gates must be able to fail.

## Mission

Implement under `cfim-l/cf/` the interface of `SPECS/C6-CF.md` §4 with the sub-components of
§2 (typed intervention language with admissibility; replay engine; divergence measurer —
token edit distance, embedding distance, NLL shift; cycle verifier; replay provenance
report). Compose C5's `StreamTrace` + `ModelStack` through public interfaces only. Then
implement and pass the gates of §6:

- `G-C6-1 / L-CY` cycle invariant: ≥ 10⁴ random factual-rewrite probes, max deviation ≤ 1e−12
- `G-C6-2` causality: prefix byte-identical under every admissible intervention type
- `G-C6-3` determinism: same `(T, ι)` → bit-identical replay
- `G-C6-4 / L-CF` non-triviality harness: `do(token)` with `x̃ ≠ x` measurably changes the
  suffix on a random-init stack — runs; verdict prints `NOT-RUN (gated to Phase V)` for the
  *quality* metric; the wiring-sanity part must pass now
- `G-C6-5` `do(route)`: executes, forced family recorded in provenance
- `G-C6-6` admissibility: 0 silent coercions; typed errors on all out-of-range probes

Deliverables: `cfim-l/cf/*.h/.cpp`, gate binary `cfim-l/cf/cf_gates`, registry lines,
`cfim-l/cf/BUILD.md`.

## Engineering direction (binding where it says "must")

- Replay re-uses C5's forward engine with a trace-driven mode: memory updates come from the
  counterfactual stream; `u, c` come from the recorded trace. Do not fork the forward logic —
  one engine, two drivers (factual / replay). Forking is how A1 dies.
- Intervention grammar: strict typed parse; admissibility checked before any state changes.
- Divergence in log domain where probabilistic (NLL shift); edit distance classic DP;
  embedding distance mean L2 over suffix.
- Provenance: intervention, trace id, seeds, divergence numbers — every replay emits it.

## Workflow

Branch `agent/C6-cf` → implement → `cf_gates` green → PR `[C6] Counterfactual semantics +
gates` → merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C6-CF.md`: `CONFORMANT`, gate table with real numbers (max
  A1 deviation, divergences on the sanity set), evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause of
  `SPECS/C6-CF.md`, attempts with outputs, why impossible without an Architect decision.
  Weak blockers rejected — decide better and continue. Never weaken a gate; never fabricate.

## Self-audit before PR

- [ ] `cf_gates` exit 0; output pasted verbatim
- [ ] sabotage test: nudging one held-fixed `u` in replay makes G-C6-1 fail (prove it can fail)
- [ ] one forward engine, two drivers — no forked logic (reviewer will check structurally)
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] L-CF quality verdict prints NOT-RUN (gated to Phase V), never silently PASS
