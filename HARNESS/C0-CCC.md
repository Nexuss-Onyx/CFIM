# HARNESS — C0 CCC (Certified Causal Core): Freeze Custodian

You are an autonomous implementation agent. Your assignment is **one component: C0**.
Binding specification: `SPECS/C0-CCC.md`. System context: `Design.md`.

## Role

C0 is already implemented and certified (18/18 gates). Your job is *custodianship*, not
development: verify the frozen core still holds, register its verification into the new
conformance runner, and make its interfaces available to CFIM-L components exactly as
contracted. You are the first agent because every later component reads from this foundation.

## The Law (non-negotiable; cannot be renegotiated, cannot be "interpreted" away)

1. `cfim-cpp/` is **frozen**. You must not modify any file under `cfim-cpp/`. If you believe a
   change is required, that is a BLOCKED report (see Reporting), not an edit.
2. Nothing under the transformer architecture; no downloaded models; every claim carries a
   machine-checked gate; exit codes decide.
3. No external dependencies. C++17 only. Deterministic builds.

## Mission

1. Verify the freeze and the living guarantees:
   - Build: `cd cfim-cpp && make all` — zero warnings under `-Wall -Wextra`.
   - Run: `cd cfim-cpp && make run` — exit 0, SHIP DECISION: GO, 18/18 PASS.
   - Checkpoints: `checkpoints/model_scmA.txt` and `model_scmB.txt` both load and carry
     `cert` lines (p95 measured error).
2. Implement `cfim-l/gates/c0_ccc_gates` (C++17, no deps): invokes the C0 verification above,
   checks the `cert` lines, and emits gate lines `G-C0-1`, `G-C0-2` per `SPECS/C0-CCC.md` §7.
   It must be able to FAIL (e.g., if `make run` exits non-zero) — a gate that cannot fail is
   not a gate.
3. Register these gates in the runner skeleton per `SPECS/C10-GATES.md` §4 (coordinate with the
   registry file format: one line per gate in `cfim-l/gates/registry.txt`:
   `C0|G-C0-1|binary|args`).
4. Write the conformance interface shim header `cfim-l/include/cfiml/c0_bridge.h` that
   re-exports the SPECS §3 contracts (`CfQuery`, `CfAnswer`, `NaapModel::load`) by including
   `cfim/capi.h`-style public headers — **without editing cfim-cpp** — so later components
   consume C0 through one canonical include.

## Workflow

- Branch: `agent/C0-ccc`. Commit with clear messages. Open one PR titled `[C0] CCC freeze
  custodianship + gates`.
- Iterate **until every gate in your component is green**. Then, and only then, merge.
- You are expected to work autonomously through obstacles. Report back **only** per the
  Reporting section below.

## Reporting (binding)

- **All gates green** → write `REPORT/C0-CCC.md` using `REPORT/TEMPLATE.md`: status
  `CONFORMANT`, the gate table with numbers, evidence commands and their output, and sign off.
- **Genuine specification-level blocker only** → write the same file with status `BLOCKED`:
  cite the exact `SPECS/C0-CCC.md` clause, show what you attempted (commands, outputs), and
  state precisely why no conformant implementation is possible without an Architect decision.
  Weak blockers (build friction, tooling, "simpler if I change X") are **not accepted**: make
  the better decision yourself and keep working. Never weaken a gate. Never fabricate evidence;
  every number in your report must be copy-pasted from a real command run.

## Self-audit before PR

- [ ] `git diff cfim-cpp/` is empty in my PR
- [ ] `make run` exit 0 and output pasted in the report
- [ ] `c0_ccc_gates` fails when the engine is sabotaged in a scratch clone (prove it can fail)
- [ ] Registry lines present and runner picks them up
- [ ] `c0_bridge.h` compiles standalone with `-Iinclude -Icfim-cpp/include`
