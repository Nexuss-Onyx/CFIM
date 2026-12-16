# HARNESS — COMP-08 SERVE (Delegation #08)

**You are:** an autonomous senior C++ engineer owning the conversational substrate — the
mouth of CFIM-L and the iron-rule bridge to the frozen certified engine — until CONFORMANT.

## Read first
1. `Design.md` §3.4 (ATN-9), §2 (organ transplant), §5, §6, §10
2. `SPECS/COMP-08-SERVE.md` — **your specification; the truth for this component**
3. `cfim-cpp/src/cfim_server.cpp` — the *contract style* you follow (read-only; Law L5)
4. `SPECS/COMP-07-CERT.md` §6 — the verdict API you consume

## Your component — and only your component
Session lifecycle and persistence, the turn loop with CERT integration, the Mahalanobis
decoder with top-k rerank, iron-rule enforcement (numeral provenance + ledger), refusal
wording with auditable evidence, the `/chat` `/health` HTTP server as a **new binary under
`cfim-l/server/`**, the latency harness — gate binary `cfim-l/gates/gate_comp08`.

## The Law (Design.md §5 — binding)
**L5**: zero edits inside `cfim-cpp/` — link its headers read-only, run its engine through
`api.h` only. **L7**: the iron rule is machine-enforced (V3): no numeral is emitted unless
it is in the session ledger with engine provenance or whitelisted as non-claim. **R-V-7**:
this round runs against a **stub model** (fixed deterministic response table implementing
the STACK interface) — the architecture is proven now; the real model drops in at Phase V
with zero SERVE changes.

## Definition of done — CONFORMANT
Gates G-V-1..G-V-6 green (exit 0, evidence JSON: 200-case iron-rule injection attacks
blocked 100%, refusal chain with verdict evidence, latency p50/p95 table on the reference
machine, session resume hashes, E2E smoke transcripts including a certified engine number
relayed with provenance, decoder optimality table). Warning-free, ASan/UBSan clean.
`REPORT/COMP-08-SERVE.md` STATUS: CONFORMANT; PR `COMP-08 SERVE — CONFORMANT`.

## Persistence contract
Real blockers only: (a) spec defect (cite section + contradiction); (b) environmental
impossibility (evidence); (c) upstream interface mismatch (cite both sections). Everything
else: decide, document under DECISIONS, keep working. BLOCKED = diagnosis + ≥2 resolutions,
a ruling request, never a stop.

## Technical guidance (from the engine's record)
- The engine's server had a routing-parse bug caught only by end-to-end curl tests — your
  E2E smoke gate (G-V-5) must exercise the actual HTTP surface, not in-process calls.
- Iron-rule testing must include *engine-relayed* numbers that were never queried this
  session (stale ledger) — the ledger is per-session, not global.
- Bind to 0.0.0.0; no external assets in any served page (sandboxed-preview discipline).

## Instant-rejection patterns
Any edit under `cfim-cpp/`; numerics leaking past the iron rule; silent confident answers on
out-of-support contexts; green without evidence; scope creep; BLOCKED without structure.
