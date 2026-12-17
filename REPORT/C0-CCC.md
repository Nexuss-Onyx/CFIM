# REPORT — C0 CCC Freeze Custodianship

**Component:** C0 — Certified Causal Core · **Agent PR:** [#2](https://github.com/Nexuss-Onyx/CFIM/pull/2) · **Date:** 2026-12-17  
**Status:** `CONFORMANT`

## Gate table

| Gate | Content | Threshold | Measured | Verdict |
|---|---|---|---|---|
| G-C0-1 | Full C0 certification pipeline | `make run` exit 0; SHIP DECISION: GO; 18/18 PASS | exit 0; GO; 18/18 PASS | PASS |
| G-C0-2 | Both checkpoint certificates and public loads | Each checkpoint loads; `cert` present, `0 < cert <= 1` | A: 0.027896828196420032; B: 0.015406491535707612; both load | PASS |
| G-C0-3 | Frozen C0 tree | Current `cfim-cpp/` tree equals the pin; no diff | both tree IDs `460b8a8760cc9691a640b1d9e7a9d283b2c0a586`; diff empty | PASS |

## Evidence

### Frozen build

Command:

```text
cd cfim-cpp && make all
```

Output (no warnings):

```text
mkdir -p bin checkpoints
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/cfim_selftest.cpp -o bin/cfim_selftest
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/cfim_run.cpp -o bin/cfim_run
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/cfim_server.cpp src/cfim_page.cpp -o bin/cfim_server
```

### Full pipeline and gate binary

Direct command:

```text
cd cfim-cpp && make run
```

The command exited `0`; its real output ended with:

```text
SHIP DECISION: GO — all gates green (T-1'..T-8' + adversarial controls)
```

The registered C0 gate was run twice consecutively after implementation. Each run invokes `make -C <isolated copy of cfim-cpp> run`; using an isolated copy keeps generated reports/results/checkpoints from dirtying the frozen source tree. Gate output from the second run:

```text
[PASS] G-C0-1 — make run exit 0; SHIP DECISION: GO; 18/18 PASS
[PASS] G-C0-2 — both checkpoints load; cert A=0.0278968, B=0.0154065 (0 < cert <= 1)
```

The captured outputs compared byte-identically:

```text
consecutive final gate output: byte-identical
```

The gate requires exit status zero, the GO marker, exactly 18 `[PASS]` lines, expected gate identifiers, and no `[FAIL]` line. Its independent checkpoint gate verifies a unique well-formed `cert` line and loads each file using the public `cfim::NaapModel::load` API.

Checkpoint inspection output:

```text
cfim-cpp/checkpoints/model_scmA.txt:8:cert 0.027896828196420032
cfim-cpp/checkpoints/model_scmB.txt:8:cert 0.015406491535707612
```

### Failure-path proof

A scratch copy of `cfim-cpp/Makefile` was sabotaged so the `run` target prints a forced-failure marker and exits nonzero. The gate then produced:

```text
[FAIL] G-C0-1 — make status=512, log=read, SHIP DECISION: GO=no, [PASS] count=0 (required 18), gate identifiers/no failures=invalid
  make: Entering directory '/tmp/cfiml-c0-1414040514868/cfim-cpp'
  SABOTAGE: forced make run failure
  make: *** [Makefile:44: sabotage-run] Error 1
  make: Leaving directory '/tmp/cfiml-c0-1414040514868/cfim-cpp'
[PASS] G-C0-2 — both checkpoints load; cert A=0.0278968, B=0.0154065 (0 < cert <= 1)
sabotage result: exit 1 (nonzero as required)
```

This confirms a failed C0 pipeline makes the gate process fail; G-C0-2 remains independently evaluated.

### Public shim, registry, freeze

Standalone shim command (from `cfim-l/`):

```text
c++ -std=c++17 -Wall -Wextra -Werror -Iinclude -I../cfim-cpp/include /tmp/c0_bridge_standalone.cpp -o /tmp/c0_bridge_standalone && /tmp/c0_bridge_standalone
```

Output:

```text
standalone bridge compile/load: PASS
```

Registered gate rows:

```text
C0|G-C0-1|cfim-l/gates/c0_ccc_gates|
C0|G-C0-2|cfim-l/gates/c0_ccc_gates|
```

Freeze verification used the pinned commit recorded in `cfim-l/gates/frozen.txt`:

```text
pinned cfim-cpp tree 460b8a8760cc9691a640b1d9e7a9d283b2c0a586
current cfim-cpp tree 460b8a8760cc9691a640b1d9e7a9d283b2c0a586
freeze tree: MATCH
C0 freeze diff: clean
```

The pin object was fetched for read-only comparison; no branch was changed. `cfim-cpp/` was not edited. `c0_ccc_gates` is a small launcher that compiles the checked-in dependency-free C++17 gate source into a temporary directory and removes that build output on exit.

## Determinism

Two consecutive final invocations of `cfim-l/gates/c0_ccc_gates` completed successfully. `diff -u /tmp/c0-gates-final-1.txt /tmp/c0-gates-final-2.txt` emitted no differences and exited zero; the gate output above is the identical content.

## Self-audit checklist

- [x] `git diff cfim-cpp/` is empty; pinned/current C0 tree IDs match.
- [x] `make run` exited zero with SHIP DECISION: GO; the gate counted 18/18 PASS.
- [x] Sabotaged scratch source causes G-C0-1 FAIL and gate process exit 1.
- [x] Registry contains G-C0-1 and G-C0-2 entries.
- [x] Canonical `cfiml/c0_bridge.h` compiles standalone with `-Wall -Wextra -Werror` and loads a checkpoint through `NaapModel::load`.
- [x] Two consecutive gate outputs are byte-identical.

## Deviations from the specification

None.

## Sign-off

Agent: Arena.ai Agent Mode · All gates green: yes · Merged: baeb2a0 (C0 implementation commit included in PR #2 merge)
