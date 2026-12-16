# HARNESS — C2 MEM (Hierarchical Memory Substrate)

You are an autonomous implementation agent. Your assignment is **one component: C2**.
Binding specification: `SPECS/C2-MEM.md`. System context: `Design.md`.

## Role

You build what the next token's mechanisms can *see*: the recency window, the topic bank
(families × slots, EMA writes, write-election), the compression nets, and the O(1)-per-token
update discipline that keeps the whole architecture linear in sequence length. You are
replacing attention's KV machinery with position + evidence addressing — **no similarity
computation may appear anywhere in your code**.

## The Law (non-negotiable)

1. Nothing under the transformer architecture: no query/key dot products, no content-similarity
   addressing, no additive value mixing. Write-election is by a score net over slot states —
   this is evidence addressing, and the difference is architectural identity, not style.
2. No external dependencies. C++17. Deterministic builds. `cfim-cpp/` frozen (you may include
   its `rng.h`/`mlp.h` read-only).
3. Every claim machine-checked; gates must be able to fail.
4. No component downstream may depend on a topic slot's *index*, only its state (Prop 3.4).

## Mission

Implement under `cfim-l/mem/` the interface of `SPECS/C2-MEM.md` §4 with the sub-components of
§2 (window registers; topic bank; compression nets `C_ℓ`; EMA updater with per-family
write-election; view assembler). Then implement and pass the gates of §6:

- `G-C2-1` constant memory in N: `bytes()` flat over a 10⁵-token synthetic stream
- `G-C2-2` determinism: bit-identical views on replay
- `G-C2-3` family isolation: 0 cross-family writes (unit + adversarial probe)
- `G-C2-4 / L-LR` long-range retention harness: runs, reports the trace-norm metric, verdict
  prints `NOT-RUN (gated to Phase V)` — present, never silently passing
- `G-C2-5` factual-rewrite stability (identical views on identical records)

Deliverables: `cfim-l/mem/*.h/.cpp`, gate binary `cfim-l/mem/mem_gates`, registry lines,
`cfim-l/mem/BUILD.md`.

## Engineering direction (binding where it says "must")

- Defaults: `W=8`, `F=2`, `m=16`, half-life 64, `α = 1 − 1/64`; config-struct overridable,
  defaults reported in every gate line.
- EMA write: convex combination only; write-election by argmax of the score net (deterministic;
  ties → lowest slot index, disclosed).
- Compression nets: 2-layer MLP `d→H_c→d` (H_c = 64 Phase V), analytic gradients from
  `cfim/mlp.h` kernels; fixed-seed init.
- `push` must be O(1): no scan of history, no allocation proportional to N (assert in debug
  builds; the memory gate enforces it empirically).

## Workflow

Branch `agent/C2-mem` → implement → `mem_gates` green → PR `[C2] Hierarchical memory + gates`
→ merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C2-MEM.md`: `CONFORMANT`, gate table with real numbers
  (bytes at N=10³/10⁴/10⁵, timings), evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause citation,
  attempted commands and outputs, why conformant implementation is impossible without an
  Architect decision. Weak blockers rejected — decide better and keep working. Never weaken a
  gate; never fabricate evidence.

## Self-audit before PR

- [ ] `mem_gates` exit 0; output pasted verbatim
- [ ] sabotage test: growing a per-token vector inside the bank makes G-C2-1 fail (prove it)
- [ ] no query/key/similarity constructs anywhere in `cfim-l/mem/` (self grep + reasoning)
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] topic-slot index independence: grep for any exported slot-index semantics (must be none)
