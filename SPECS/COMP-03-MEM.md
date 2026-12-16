# SPEC — COMP-03 MEM: Hierarchical Memory & Slot System

**Document class:** normative formal specification (independent)
**Architecture reference:** Design.md §3.2 (ATN-3, ATN-10); Law L6
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/mem.h`, `cfim-l/src/mem*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01 KERN (workspaces). MEM owns slot *state*; MECH owns slot *functions*.

---

## 1. Scope and responsibility

MEM owns everything about slot state: the recency window (W most-recent compressed states,
offset-coded), the per-level topic banks (F families × m slots, EMA-written, cursor-based),
the compression nets C^(ℓ), the deterministic write policy, slot standardization, and bank
persistence. MEM provides MECH and STACK with an ordered slot array per (t, ℓ) and nothing
else — it computes no densities.

**Responsible for:** O(1) per-token updates, determinism, exact serialization, the EMA
mathematics below. **Not responsible for:** mechanisms, routing, likelihoods, generation.

## 2. Definitions

For level ℓ (1..L), with input states h^(ℓ−1) ∈ R^d (provided by STACK):

- **Window slots (family 0).** At token t: slot k = 1..W holds
  m_{t,k} = C^(ℓ)( h^(ℓ−1)_{t−k} , e_k ) ∈ R^{d_m}, where e_k ∈ R^{c_c} is a learned offset
  code (one per offset; c_c = 16). Positions t−k ≤ 0 hold a learned BOI (beginning-of-input)
  state — no padding with zeros, no positional encodings (order is structural: offsets).
- **Topic slots (families f = 1..F).** Bank B^(ℓ)[f, j] ∈ R^{d_m}, j = 1..m, initialized to
  learned cold-start states. Writes follow **(ATN-10) policy W**: after processing token t,
  for each family f with routing weight β_f ≥ 1/F′ (β supplied by MECH at query time):
  B^(ℓ)[f, cursor_f] ← α_B · B^(ℓ)[f, cursor_f] + (1−α_B) · C^(ℓ)( h^(ℓ−1)_t , e_f ),
  then cursor_f ← (cursor_f + 1) mod m. One write per eligible family per token.
- **Standardization.** Every slot state is standardized per-dimension with running statistics
  (Welford, COMP-01 K9) computed over training states; inference uses the frozen statistics.
  The running-stat update is disabled in generation mode (determinism, Law L6).

## 3. Mathematical foundations

**Theorem M1 (EMA as exponential smoothing).** For the update m_t = α m_{t−1} + (1−α) v_t:
(i) m_t = (1−α) Σ_{i≥0} α^i v_{t−i} + α^t m_0; (ii) the effective averaging horizon is
H_eff = 1/(1−α); (iii) for i.i.d. v with variance σ², Var(m_t) = σ²·(1−α)/(1+α) for t large.
*Proof.* (i) unrolls the recurrence; (ii) the weights sum to 1 − α^t and the mean lag is
Σ i·(1−α)α^i = α/(1−α); (iii) Var = σ²(1−α)² Σ α^{2i} = σ²(1−α)²/(1−α²). ∎

**Theorem M2 (EMA fixed point).** If v_t ≡ v for all t, then ‖m_t − v‖ ≤ α^t ‖m_0 − v‖ → 0
exponentially; after t ≥ ln(1/η)/ln(1/α) steps the deviation is below η‖m_0 − v‖.
*Proof.* Directly from M1(i). ∎

**Theorem M3 (data-processing bound).** The compression C is deterministic, hence
I( m ; h ) ≤ H(m) ≤ log |range|; the slot cannot carry more information about the past than
the entropy of its own state — the d_m-dim compression is an information bottleneck by
construction. *Reference:* data-processing inequality (Cover & Thomas, Thm 2.8.1). ∎

**Lemma M4 (update cost).** Per token per level: W slot reads (shift register, O(1) each),
≤ F EMA writes, O(1) cursor arithmetic. Total memory update cost is O(W + F), independent of
sequence length N. *Proof.* Structural: no operation touches more than the window shift and
the eligible family cursors. ∎

**M5 (capacity caveat, honest).** Distinct retrievable topics are bounded by the covering
capacity of F·m d_m-dimensional EMA slots under interference; no closed-form capacity theorem
is claimed for this architecture — long-range binding is **measured** by gate L-LR in Phase V
(Design.md §3.7), not asserted. This is the disclosed price of dropping all-pairs attention.

**M6 (determinism).** The write policy W is a deterministic function of (β supplied per
token, h sequence, seed-free): replaying the same h sequence reproduces the banks bit-exactly
(proof: every operation is deterministic arithmetic; gate G-MEM-3).

## 4. Normative requirements (SHALL)

- R-M-1 updates and reads are O(1) per token (M4); no O(N) scans anywhere.
- R-M-2 slot arrays are handed to MECH in a fixed layout: [window 1..W; family 1 slots 1..m;
  …; family F slots], with family and slot codes derivable from index.
- R-M-3 α_B configurable per level, default 0.9; persisted.
- R-M-4 bank/window persistence bit-exact (serialization with %.17g or binary doubles).
- R-M-5 standardization statistics persisted with the bank (training) and frozen at inference.
- R-M-6 zero allocation in the per-token path (arena-owned storage, capacity = L·(W+F·m)·d_m).
- R-M-7 BOI and cold-start states are learned parameters (persisted), not constants.

## 5. Sub-components

1. `window` — shift-register of compressed states + BOI handling
2. `bank` — families, cursors, EMA writes (M1, M2, policy W)
3. `compress` — the C^(ℓ) nets: input (d + c_c) → H_c → d_m, tanh activations; heredity:
   offset codes e_k, family codes e_f learned
4. `standardize` — running moments, freeze/reload
5. `persist` — save/load of the full MEM state

## 6. Interfaces (binding)

```cpp
namespace cfiml::mem {
  struct MemConfig { int L, W, F, m, d, d_m, c_c=16; double alpha_B=0.9; };
  struct Memory {                                  // one model's memory system
    explicit Memory(const MemConfig& cfg);
    // Per (level, token): produce the slot array for MECH (layout R-M-2).
    void slots(int level, const double* h_prev /* d */, int t,
               double* out /* (W + F*m) * d_m */,      // window from internal ring buffer
               const double* beta /* F' supplied by MECH, may be null in pure-read mode */);
    void advance(int level, const double* h_prev, const double* beta); // policy W write
    void reset();                                   // BOI / cold-start states
    void save(const std::string& base) const;  static Memory load(const std::string& base);
    int  n_slots(int level) const;                  // W + F*m
  };
  struct CompressNet {                              // C^(ℓ): shared per level
    // params: (d + c_c) x H_c -> d_m ; forward + backward declared for STACK
    void forward(const double* h, const double* code, double* out) const;
  };
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-MEM-1 | EMA identities | constant input: ‖slot − v‖ ≤ α^t·‖init‖ for t = 5/ln(1/α) steps (M2); i.i.d. input: measured Var(slot) matches σ²(1−α)/(1+α) within MC error 3σ (M1iii) |
| G-MEM-2 | window shift | after T tokens, slot k equals C(h_{T−k}) exactly for k=1..W |
| G-MEM-3 | replay determinism | two identical h sequences → identical banks (bit-exact) |
| G-MEM-4 | O(1) update cost | update time independent of T (measure at T = 10³, 10⁴, 10⁵: ratio ≤ 1.2) |
| G-MEM-5 | persistence | save→load→slots bit-identical |
| G-MEM-6 | standardization | post-standardization states have per-dim mean ∈ ±0.01, std ∈ [0.9, 1.1] on calibration stream; frozen stats reproduce exactly at inference |
| G-MEM-7 | no-allocation | peak heap during 10⁵ tokens = arena capacity (instrumented) |

## 8. Plain objectives

1. Memory system with window + F·m topic slots per level, all 7 gates green, exit code 0.
2. Measured evidence files: EMA identity plots/tables, replay hashes, timing table (G-MEM-4).
3. Persistence round-trips including learned BOI/cold-start/codes.
4. Interface consumed cleanly by MECH/STACK (compile-against test in the harness).

## 9. Non-goals

Density/likelihood computation (MECH); anything about u, c, or counterfactuals (CFE); global
attention-like addressing (dropped by law); capacity guarantees beyond M5's honest caveat.
