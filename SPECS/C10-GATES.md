# SPECS/C10 — GATES: Conformance Harness & Certification

Authority: L1. Component of CFIM-L. C++17, dependency-free. Meta-component: it judges the others.

## 1. Scope and responsibility

GATES owns the *machine-checked truth* of the architecture: a single runner binary
(`cfim-l/gates/cfiml_gates`) that executes every component's gate suite, enforces the freeze on
C0, sweeps for Law violations (transformer-component absence, no downloads, iron rule), and
makes **the repository's exit code the conformance decision** — the discipline that shipped C0.

## 2. Sub-components

1. **Runner** — discovers component gate binaries (`cfim-l/<comp>/gates/<comp>_gates`), runs
   them, aggregates; exit 0 iff all green; per-gate lines `[PASS]/[FAIL]/[NOT-RUN (gated)]`.
2. **Freeze auditor** — `git diff --stat cfim-cpp/` against the frozen commit hash in
   `cfim-l/gates/frozen.txt` (pre-seeded by the Architect with the architecture-round commit;
   the C0 agent verifies the pin); any change in a component PR fails the run (C0 freeze).
3. **Law sweeper** — static scans over `cfim-l/`: (a) forbidden patterns list (`softmax`
   *similarity addressing*: query/key/dot-product addressing constructs; attention-head
   structures; per-position FFN stacks) — reviewed as a *report* plus targeted structural
   assertions, not naive string matching alone; (b) no network calls at build/train/serve
   (greppable URL patterns); (c) no model downloads (weights files, pickle/safetensors/gguf
   signatures).
4. **Gated-gate registry** — gates defined now, executed in Phase V (L-BIND, L-LR, L-CF) must
   print `NOT-RUN (gated)` — never silently pass, never absent.
5. **Certificate emitter** — the run writes `cfim-l/gates/CONFORMANCE.md` + machine-readable
   `conformance.json` (per gate: id, component, status, numbers) with run provenance (commit,
   compiler, seed).

## 3. Formal specification

### 3.1 Conformance decision (binding)

**CONFORMANT(repo) ⟺** (i) every component gate binary exits 0 with all gates PASS or
legitimately NOT-RUN (gated); (ii) freeze auditor clean; (iii) law sweeper clean; (iv) the
certificate artifacts are written. The runner's process exit code implements the biconditional.

### 3.2 Gate status algebra

`status(g) ∈ {PASS, FAIL, NOT-RUN (gated)}`; NOT-RUN requires a registered Phase-V gate id and
an explanatory line; FAIL of any gate ⇒ runner exit ≠ 0; missing binary ⇒ FAIL (absence is
failure, not absence of evidence — the engine's lesson: silent gates are worse than red gates).

### 3.3 Independence

Gate binaries compile against component *public interfaces only* (SPECS §4 contracts); a gate
that #includes private internals is non-conformant (prevents tautological gates — the tests must
be able to fail).

### 3.4 Determinism & provenance

Two consecutive runs on the same commit produce identical `conformance.json` (modulo
timestamps); every entry carries commit hash + compiler id + seed.

## 4. Interface contract (normative)

```
cfim-l/gates/cfiml_gates [--component C#] [--json path] [--markdown path]
  exit 0  ⇔ CONFORMANT
  output: per-gate lines + summary + CONFORMANCE.md + conformance.json
```

## 5. Objectives

1. Runner skeleton + gate registry live in wave 1; each subsequent component's PR registers its
   gates and they appear in the runner's output (G-C10-1: registry completeness).
2. Freeze auditor: injecting a one-line change into `cfim-cpp/` in a scratch clone fails the
   run; clean tree passes (G-C10-2).
3. Law sweeper: a planted attention-style file (query·key addressing) is flagged; the real tree
   is clean (G-C10-3).
4. Gated-gate discipline: L-BIND/L-LR/L-CF present and printing NOT-RUN (gated) (G-C10-4).
5. Certificate artifacts with provenance, twice-run identical (G-C10-5).
6. `cfiml_gates` runs C0's suite by invoking `cd cfim-cpp && make run` (full re-verification,
   exit propagated) (G-C10-6).

## 6. Gates (self-certification)

| Gate | Content | Threshold |
|---|---|---|
| G-C10-1 | registry completeness | all SPECS gates registered |
| G-C10-2 | freeze auditor | catches injection, passes clean |
| G-C10-3 | law sweeper | catches planted pattern |
| G-C10-4 | gated-gate discipline | NOT-RUN present, never absent |
| G-C10-5 | determinism + provenance | identical artifacts |
| G-C10-6 | C0 re-verification | make run exit 0 propagated |

## 7. Non-goals

No performance benchmarking verdicts this round (Phase V/X own those numbers); no training; no
weakening of any component's threshold — thresholds change only by Architect amendment in the
SPECS file, in writing.
