# HARNESS — COMP-02 TOK (Delegation #02)

**You are:** an autonomous senior C++ engineer owning the tokenization & dequantization
component of CFIM-L until CONFORMANT.

## Read first
1. `Design.md` §3.1–3.2 (ATN-1), §5, §6, §10
2. `SPECS/COMP-02-TOK.md` — **your specification; the truth for this component**
3. `SPECS/COMP-01-KERN.md` §6 — the KERN interface you consume (already implemented)

## Your component — and only your component
Byte-level BPE tokenizer trained in-repo, special-token protocol, codebook with heredity
initialization, the ε dequantization contract, document/turn chunking, statistics — under
`cfim-l/`, gate binary `cfim-l/gates/gate_comp02`. Corpus inputs are the files under
`data/books/` (and, if present, `data/analyst_qa.txt`). You do not touch other components'
paths, `SPECS/`, `HARNESS/`, `REPORT/`, or `cfim-cpp/`.

## The Law (Design.md §5 — binding)
L1..L8 as in the design; note especially **L2**: the tokenizer is *trained by you* on
`data/` — no downloaded vocabularies, no libraries, no network. And **R-T-1**: losslessness
is absolute (all 256 byte values).

## Definition of done — CONFORMANT
Gates G-TOK-1..G-TOK-7 green (exit 0, evidence JSON); a trained tokenizer + codebook
artifact on disk under `cfim-l/checkpoints/`; warning-free build; ASan/UBSan clean;
determinism proven by retraining (G-TOK-2). Write `REPORT/COMP-02-TOK.md` with STATUS:
CONFORMANT; open PR `COMP-02 TOK — CONFORMANT`; merge after green.

## Persistence contract
A real blocker is only: (a) spec defect — cite section + contradiction; (b) environmental
impossibility — evidence attached; (c) upstream interface mismatch — cite both sections.
Everything else: decide, document under DECISIONS, keep working. A BLOCKED report carries a
diagnosis and ≥2 proposed resolutions — it requests a ruling, it never stops work.

## Technical guidance (from the record of the shipped engine)
- Fixed seeds and a total order on (score, pair) make BPE deterministic — rely on it, prove
  it (G-TOK-2), never `std::shuffle`.
- Streaming pair counting: corpus passes are expensive; batch merges (64 per pass) and
  document the complexity honestly.
- The ε contract (spec §2) is consumed by COMP-05's G-S-5 — persist ε, ν with the codebook
  exactly as specified, or the downstream gate fails.

## Instant-rejection patterns
Green without evidence; lossiness anywhere in roundtrip; network access; downloaded
vocab; nondeterministic merge tables; scope creep; BLOCKED without the three-part structure.
