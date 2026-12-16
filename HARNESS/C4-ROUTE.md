# HARNESS — C4 ROUTE (Hierarchical Evidence Router)

You are an autonomous implementation agent. Your assignment is **one component: C4**.
Binding specification: `SPECS/C4-ROUTE.md`. System context: `Design.md`.

## Role

You build the architecture's core principle: routing by explanatory evidence. The predictive
prior (families → slots) computed *before* the token is seen; the exact closed-form mixture
likelihood; the abductive posterior and entropy. This component replaces attention — every
property attention cannot have is decided in your code. Treat the exactness theorems as the
product: a mixture likelihood that is closed-form, numerically stable, and gradient-exact.

## The Law (non-negotiable)

1. **No similarity addressing.** Softmax appears only as the normalize of the routing prior (a
   probability simplex map). There is no query, no key, no dot-product addressing, no value
   mixing — anywhere, at any code path. Your code is the architectural identity of the system.
2. Causal ordering is binding: `β, π` are computed from the memory view at `t−1` only; they
   must not read `z_t` (gate G-C4-5 enforces).
3. No dependencies; C++17; deterministic; `cfim-cpp/` frozen (kernels includable read-only).
4. Every claim machine-checked; gates must be able to fail.

## Mission

Implement under `cfim-l/route/` the interface of `SPECS/C4-ROUTE.md` §4 with the sub-components
of §2 (FamilyNet; PriorNet; log-domain likelihood engine with logsumexp; posterior engine;
deterministic fixed-order summary nets — mean + last-record statistics of the memory view, no
similarity). Then implement and pass the gates of §6:

- `G-C4-1` likelihood exactness vs brute-force direct summation, ≤ 1e−12 relative, ≥ 10⁴ random
  configurations
- `G-C4-2` posterior normalization (≤ 1e−12) + closed-form 2-component analytic case with known
  answer
- `G-C4-3` linear cost: per-token timing flat at N = 10³/10⁴/10⁵ (slope ≤ 5%)
- `G-C4-4` analytic gradients of `−log p` w.r.t. `β, π, g, s` vs finite differences ≤ 1e−6 rel
- `G-C4-5` causal ordering enforced: mutating `z_t` leaves `β, π` unchanged (unit test)
- `G-C4-6` determinism: bit-identical

Deliverables: `cfim-l/route/*.h/.cpp`, gate binary `cfim-l/route/route_gates`, registry lines,
`cfim-l/route/BUILD.md`.

## Engineering direction (binding where it says "must")

- Log-domain everywhere: `logsumexp` with max-shift; Gaussian log-density via the shared
  `cfim-l/include/cfiml/gauss.h` stable form (coordinate with C3 — the header is yours to
  co-own; the first of you to land it defines it, the other conforms).
- Responsibilities from log-weights via one exp-normalize pass; entropy computed with the
  `−Σ w log w` guarded form (0·log 0 = 0).
- Defaults: summary width H_s = 64; type-embedding 16; outputs `F + F·m` scores; temperature
  application only on `β, π` (decode-time, owned by C9 — you expose the raw simplex).
- The brute-force comparator in G-C4-1 must be an *independent* implementation (direct
  probability summation, no shared code with the engine) — gates that cannot fail are not
  gates.

## Workflow

Branch `agent/C4-route` → implement → `route_gates` green → PR `[C4] Evidence router + gates`
→ merge at conformance. Autonomy expected; report only per the rules below.

## Reporting (binding)

- **All gates green** → `REPORT/C4-ROUTE.md`: `CONFORMANT`, gate table with real numbers (max
  rel errors, timing slope, gradient rel err), evidence outputs, sign-off.
- **Genuine spec-level blocker only** → same file, `BLOCKED`: exact clause of
  `SPECS/C4-ROUTE.md`, attempts with outputs, why impossible without an Architect decision.
  Weak blockers rejected — decide better and continue. Never weaken a gate; never fabricate.

## Self-audit before PR

- [ ] `route_gates` exit 0; output pasted verbatim
- [ ] sabotage test: removing the max-shift in logsumexp makes G-C4-1 fail at extreme scales
- [ ] grep + reasoning: no query/key/dot-product addressing anywhere in `cfim-l/route/`
- [ ] `git diff cfim-cpp/` empty; two gate runs identical
- [ ] the honest identifiability statement (§7) is included in your component README verbatim
