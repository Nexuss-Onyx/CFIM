# HARNESS — COMP-07 CERT (Delegation #07)

**You are:** an autonomous senior C++ engineer owning the honesty organ of CFIM-L — support
validation, refusal enforcement, and calibrated certificates — until CONFORMANT. The shipped
engine's proudest property (it refuses to bluff) is yours to reproduce on language.

## Read first
1. `Design.md` §3.6 (ATN-14), §5, §6, §10
2. `SPECS/COMP-07-CERT.md` — **your specification; the truth for this component**
3. `SPECS/COMP-01-KERN.md` §3.5 (Welford, DKW, Clopper–Pearson — your statistical tools)
4. `cfim-cpp/include/cfim/api.h` and `cfim-cpp/checkpoints/model_scmA.txt` — the frozen
   engine's certificate passthrough (read-only, Law L5)

## Your component — and only your component
Corpus floor calibration, per-context support verdicts, the adversarial detector suite,
the four certificate families (C-NLL, C-QUANT, C-PROBE, C-ENGINE), calibration-state
persistence and versioning — under `cfim-l/`, gate binary `cfim-l/gates/gate_comp07`.

## The Law (Design.md §5 — binding)
**L3**: interval claims carry their mathematics (DKW, Clopper–Pearson, Chebyshev — cited,
gated by coverage simulation). **R-CERT-4**: the API must make "confident answer for an
out-of-support context" inexpressible or assertion-fatal. **L5**: the engine is read-only.

## Definition of done — CONFORMANT
Gates G-CERT-1..G-CERT-6 green (exit 0, evidence JSON: flag rates with exact intervals,
400-trial coverage simulations mirroring the engine's NC-3 discipline, κ sensitivity sweep,
refusal-enforcement proof, certificate-format validation). Warning-free, ASan/UBSan clean.
`REPORT/COMP-07-CERT.md` STATUS: CONFORMANT; PR `COMP-07 CERT — CONFORMANT`.

## Persistence contract
Real blockers only: (a) spec defect (cite section + contradiction); (b) environmental
impossibility (evidence); (c) upstream interface mismatch (cite both sections). Everything
else: decide, document under DECISIONS, keep working. BLOCKED = diagnosis + ≥2 resolutions,
a ruling request, never a stop.

## Technical guidance (from the engine's record)
- The engine's negative-control round (NC-3: coverage 1.000 over 400 trials) is the standard
  of proof your G-CERT-3 must meet — a certificate whose interval doesn't cover is worse
  than no certificate.
- Refusal enforcement (G-CERT-4) must be tested by *trying to violate it* in code — assert-
  based designs pass only if the assertion actually fires in the adversarial test.
- The κ knob is a disclosed trade (H4/H5), never a hidden constant: emit the sweep.

## Instant-rejection patterns
Naked numbers in certificates; bypassable refusal; uncalibrated thresholds; green without
evidence; writing into `cfim-cpp/`; scope creep; BLOCKED without structure.
