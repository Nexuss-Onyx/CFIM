# SPECS/C2 — MEM: Hierarchical Memory Substrate

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

MEM owns everything about *what the next token's mechanisms can see*: the recency window, the
topic bank (families × slots), slot compression, and the O(1) update discipline that keeps the
architecture linear in sequence length. MEM provides `MemoryView` — the parent set of position
`t` at layer `ℓ` — and nothing else. It does not generate, route, or abduce.

## 2. Sub-components

1. **Window registers** — `W` most recent positions (default 8, Phase V), each holding the
   layer's per-position record `(z^{(ℓ−1)}, u^{(ℓ−1)}, c^{(ℓ−1)})`.
2. **Topic bank** — `F` families × `m` slots (defaults 2 × 16), each slot a vector `m_j ∈ R^d`.
3. **Compression nets** — `C_ℓ : R^d × record → R^d` per layer (small MLP, shared across slots
   of the same type), producing the slot state from a position record or from a bank slot.
4. **Bank updater** — EMA write rule with write-attention (who gets written), O(1) per token.
5. **View assembler** — packs the parent set `(slot states + type tags)` for MECH/ROUTE.

## 3. Formal specification

### 3.1 Slot state and view

At layer `ℓ`, position `t`: `P_t^{(ℓ)} = {W-typed slots for positions t−1..t−W} ∪ {T-typed slots
(bank)}`. Each slot exposes `m = C_ℓ(record)` for window slots, `m` directly for bank slots, plus
a discrete type tag `τ ∈ {WINDOW, BANK_f}`.

### 3.2 Bank update rule (EMA with evidence-gated writes)

After position `t` is abduced (C5), for each family `f`:
`m̃_j ← α·m̃_j + (1−α)·C_ℓ(z_t, u_t, c_t)` for the elected slot `j* = argmax_j g_write(m̃_j, summary)`
(write election by a small score net), `α = 1 − 1/T_topic` (default half-life 64 tokens).
Families partition the write: each family elects its own slot; no cross-family writes.

**Proposition (bounded state).** The bank state is a deterministic contraction: `‖m̃ − m‖`
evolves under a convex combination rule; total state per layer is `O((W + F·m)·d)` floats —
constant in sequence length. Gate G-C2-1 asserts memory does not grow with N.

### 3.3 Complexity theorem

Per token, MEM performs `O(W + F)` MLP evaluations of width `d→d` (compression) plus `O(F·m)`
dot products for write election: `O((W+F·m)·d·H_c)` flops. **The sequence cost of MEM is `O(N)`
with no `N²` term** — the structural replacement of attention's score matrix.

### 3.4 Identifiability of slots (honest statement)

**Proposition (slot semantics).** Window slots are *position-identified*: slot `k` always refers
to `t−k`; their semantics are fixed by construction (this breaks the permutation symmetry that
plagues unconstrained mixture models). Topic slots are identified only up to permutation within
a family (label-switching); the architecture embraces this: slot identity is a write-election
emergent property, and no downstream component may depend on the *index* of a topic slot — only
on its state. (Referenced by C4 §7.)

### 3.5 Determinism

All MEM operations are pure functions of (state, inputs) with fixed-order arithmetic; the bank
carries no stochasticity. Re-running a stream reproduces identical views. Gate G-C2-2.

## 4. Interface contract (normative)

```
namespace cfiml::mem {
  struct Record { double z[d]; double u[d]; int c; };        // produced by C3/C5
  struct MemoryBank {                                        // per layer
    void push(const Record&);                                // O(1): window shift + bank EMA
    MemoryView view() const;                                 // parent set for next position
    void reset();  size_t bytes() const;                     // for the memory gate
  };
  struct MemoryView {                                        // read-only parent set
    int n_slots() const;                                     // W + F*m
    const double* slot_state(int j) const;                   // m_j ∈ R^d
    int slot_type(int j) const;                              // type tag τ
    const Record* window_record(int k) const;                // positions t−1..t−W
  };
}
```

## 5. Objectives

1. `push/view` run in O(1) per token; a 10⁵-token stream leaves `bytes()` constant (G-C2-1).
2. Full determinism: two identical streams produce bit-identical views (G-C2-2).
3. Write-election stays inside its family; cross-family write attempts are structurally
   impossible (unit test) (G-C2-3).
4. Long-range probe harness: with a synthetic stream containing a marked token at position 0,
   the bank retains measurable trace at position ≥ 1000 (normalized trace norm ≥ θ_lr) — the
   L-LR *harness*; the θ_lr threshold is a Phase-V measured quantity, reported as NOT-RUN until
   training is authorized (G-C2-4 / L-LR).
5. Cycle-friendliness: `push` of a *factually identical* record reproduces identical views —
   prerequisite verified for L-CY (G-C2-5).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C2-1 | constant memory in N | `bytes()` flat over 10⁵ tokens |
| G-C2-2 | determinism | bit-identical views |
| G-C2-3 | family isolation | 0 cross-family writes |
| G-C2-4 / L-LR | long-range retention harness | runs; verdict gated to Phase V |
| G-C2-5 | factual-rewrite stability | identical views |

## 7. Non-goals

No content addressing, no similarity search, no attention of any form. Slots are addressed by
position (window) or by write-election evidence (bank) — never by query-key similarity.
