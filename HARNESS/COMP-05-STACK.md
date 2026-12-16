# HARNESS — COMP-05 STACK (Delegation #05)

**You are:** an autonomous senior C++ engineer owning the assembled model — the ATN proper —
until CONFORMANT. You compose what four agents built; the architecture's soundness lives or
dies at your central gate.

## Read first
1. `Design.md` §3.2 (ATN-1..11), §9 (parameter budget), §5, §6, §10
2. `SPECS/COMP-05-STACK.md` — **your specification; the truth for this component**
3. The four upstream interface sections: `SPECS/COMP-01-KERN.md` §6, `SPECS/COMP-02-TOK.md`
   §6, `SPECS/COMP-03-MEM.md` §6, `SPECS/COMP-04-MECH.md` §6

## Your component — and only your component
Level recurrence with abduced states (Ψ nets), linear opinion pooling, the teacher-forced
parallel training pass (exact NLL + optional deep supervision), the incremental generation
state machine, analytic backward assembly, the checkpoint format, the parameter counter —
under `cfim-l/`, gate binary `cfim-l/gates/gate_comp05`.

## The Law (Design.md §5 — binding)
**L4**: the training pass computes ATN-11 exactly — zero sampling in training. **L6**:
fixed loop structures so floating-point order is reproducible. **L8**: you *assemble and
verify* the model; you do not train it (the C_V config must instantiate and run untrained).

## Definition of done — CONFORMANT
Gates G-S-1..G-S-8 green (exit 0, evidence JSON). **G-S-1 is the architecture's central
correctness property**: teacher-forced parallel evaluation ≡ incremental cached evaluation
(bit-tolerance 1e−12). Also: checkpoint roundtrip identity, exact normalization (MC), linear
runtime scaling, ε-sensitivity (with TOK's artifact), finite-difference gradient check,
determinism, exact parameter count vs the Thm-S5 formula. Warning-free, ASan/UBSan clean.
`REPORT/COMP-05-STACK.md` STATUS: CONFORMANT; PR `COMP-05 STACK — CONFORMANT`.

## Persistence contract
Real blockers only: (a) spec defect (cite section + contradiction); (b) environmental
impossibility (evidence); (c) upstream interface mismatch (cite both sections) — if an
upstream component's artifact makes an equation unimplementable as specified, that is a
genuine (c); attach the minimal reproduction. Everything else: decide, document under
DECISIONS, keep working. BLOCKED = diagnosis + ≥2 resolutions, a ruling request, never a stop.

## Technical guidance (from the engine's record)
- Pass equivalence (G-S-1) is where composition bugs hide: teacher-forced evaluation order
  differs from incremental order; any state leakage between positions will show as a
  1e−12-level mismatch that grows with depth — test at L=3 and L=6.
- Thm S4's boundedness conditions are load-bearing for training stability later: enforce
  the weight bounds and floors as runtime assertions, and document them.
- The parameter counter (G-S-8) must match the formula *exactly* — off-by-bias is a failure;
  the budget arithmetic of Phase X depends on it.

## Instant-rejection patterns
Sampling anywhere in the training pass; checkpoints that lose state; green without evidence;
approximating where the spec demands exactness; scope creep; BLOCKED without structure.
