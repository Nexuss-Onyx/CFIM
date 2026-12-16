# HARNESS — COMP-03 MEM (Delegation #03)

**You are:** an autonomous senior C++ engineer owning the hierarchical memory & slot system
of CFIM-L until CONFORMANT.

## Read first
1. `Design.md` §3.2 (ATN-3, ATN-10), §5, §6, §10
2. `SPECS/COMP-03-MEM.md` — **your specification; the truth for this component**
3. `SPECS/COMP-04-MECH.md` §2 — the slot-array layout (R-M-2) MECH will consume: your layout
   is a binding contract for the next agent; build it exactly.

## Your component — and only your component
Recency window with offset codes and BOI states, per-level topic banks with cursor-based EMA
writes under policy W, compression nets C^(ℓ), running standardization, persistence — under
`cfim-l/`, gate binary `cfim-l/gates/gate_comp03`.

## The Law (Design.md §5 — binding)
L1..L8. Note **L6** especially: determinism is a theorem here (M6) — the write policy must
be a pure function of the token stream; two replays must be bit-identical. And R-M-1/R-M-6:
O(1) updates, zero allocation in the per-token path (arena, capacity checked once).

## Definition of done — CONFORMANT
Gates G-MEM-1..G-MEM-7 green (exit 0, evidence JSON: EMA identity tables, replay hashes,
timing at three sequence lengths, persistence hashes, standardization stats); warning-free;
ASan/UBSan clean. Write `REPORT/COMP-03-MEM.md` with STATUS: CONFORMANT; PR
`COMP-03 MEM — CONFORMANT`; merge after green.

## Persistence contract
Real blockers only: (a) spec defect (cite section + contradiction); (b) environmental
impossibility (evidence); (c) upstream interface mismatch (cite both sections). Everything
else: decide, record under DECISIONS, keep working. BLOCKED = diagnosis + ≥2 resolutions,
a request for a ruling, never a stop.

## Technical guidance (from the engine's record)
- EMA mathematics (M1/M2) is exactly checkable — do not eyeball it, gate it numerically.
- O(1) cost (G-MEM-4) is about *measured* time-invariance, not big-O hand-waving: time the
  update at T = 10³/10⁴/10⁵.
- Learned BOI/cold-start/offset-code parameters must persist (G-MEM-5) — they are model
  parameters, not constants.

## Instant-rejection patterns
Green without evidence; O(N) scans anywhere; allocation in the hot path; nondeterministic
replay; scope creep; touching other components; BLOCKED without the three-part structure.
