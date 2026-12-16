# SPECS/C6 — CF: Counterfactual Semantics Engine (language)

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

CF owns *what-if on text*. Given a latent trace (C5) and an intervention, CF produces the
counterfactual stream by interventional replay — the same inner choices, a different cause. CF
enforces the twin-network/world-sharing semantics of CFIM on token streams, including the cycle
invariant (A1) and the routing intervention `do(route)` that no transformer can express. CF
does not decide whether to answer (that is C7) and never emits numbers as facts (iron rule, C9).

## 2. Sub-components

1. **Intervention language** — typed interventions: `do(token_s = x̃)`, `do(route_s = family f
   forced)`, `do(scale_s = s̃)` (temperature-style scale override, disclosed as approximation),
   with admissibility checks.
2. **Replay engine** — re-runs the forward stack from the intervention point with the recorded
   `{(u_t, c_t)}` held fixed for `t > s`.
3. **Divergence measurer** — counterfactual divergence metrics between factual and
   counterfactual streams (token-level edit distance, embedding distance, NLL shift).
4. **Cycle verifier** — A1: factual rewrite reproduces the factual stream (L-CY).
5. **Replay report** — provenance: intervention, seed, trace id, divergence numbers.

## 3. Formal specification

### 3.1 Interventional replay (binding definition)

For trace `T = Abd(x, Θ)` and intervention `ι = do(x_s = x̃)` at position `s`:

`Replay(T, ι)`: set `x̃_s`, dequantize `z̃_s = E[x̃] + h·v_s` (same recorded `v_s`), update the
memory from `s` forward with the modified stream, and for `t > s` **keep `u_t` and `c_t` fixed**
— each position's state is `z̃_t = g_{c_t}(slots̃) ⊕ s_{c_t}(slots̃) ⊙ u_t`, with mechanisms
re-evaluated on the counterfactual slot states.

**Theorem (well-definedness).** `Replay` is a deterministic total function of `(T, ι, Θ)`;
furthermore it is *causal*: no position `t < s` is affected (the stream is autoregressive).

**Axiom A1 (consistency; gate L-CY).** `ι₀ = do(x_s = x_s)` (factual rewrite): `Replay(T, ι₀) = T`
in every coordinate, `max_t ‖z̃_t − z_t‖_∞ ≤ ε_cons` with `ε_cons = 10⁻¹²` (double precision,
deterministic code; any larger value is an implementation defect — this gate exists precisely
to catch faithfulness bugs, as INV-1′ did for the engine).

### 3.2 The semantics of "same inner choices"

Keeping `(u_t, c_t)` fixed is the world-sharing/twin-network commitment: the *unit* (conversation
history) is the same; only the cause changed. The noise `u` plays the role CFIM's exogenous
noise played for business segments — the fortune of the unit, held invariant under intervention.

**Proposition (non-triviality).** Under `do(x_s = x̃)` with `x̃ ≠ x_s`, the mechanism parameters
`(g, s)` at positions `t > s` change (they condition on modified slots), so `z̃_t ≠ z_t` in
general — the reply genuinely differs while choices stay fixed. Divergence is measurable
(sub-component 3) and is reported, never asserted. (The *quality* of counterfactual replies is a
Phase-V measured outcome: gate L-CF.)

### 3.3 Routing intervention

`do(route_s = f)`: force `β_s` to the indicator of family `f` (keep `π`, keep `u`). This
intervenes on the *decision* variable rather than the content — expressible only because
routing is an explicit, recorded variable (C4/C5). Transformer structural absence: there is no
variable to intervene on (Design.md, STUDY G1–G2).

### 3.4 Admissibility

Interventions on positions inside the current context window only (`s ≤ current length`);
`do(token)` values must be in `V`; `do(route)` families in range; `do(scale)` in `[½, 2]`.
Inadmissible interventions are rejected with a typed error — never silently coerced.

### 3.5 Complexity

Replay cost `O(N − s)` (a suffix forward pass). The cycle gate runs ≥ 10⁴ probes within the
component's latency budget (≤ 10 s total at Phase-V dimensions).

## 4. Interface contract (normative)

```
namespace cfiml::cf {
  struct Intervention { enum Type { TOKEN, ROUTE, SCALE } type; int pos;
                        uint32_t token; int family; double scale; };
  struct ReplayResult { std::vector<uint32_t> tokens;        // counterfactual suffix
                        double max_deviation;                // A1 residual (for factual ι₀)
                        double divergence;                    // edit/embedding distance
                        std::string provenance; };
  struct Counterfactual {
    ReplayResult replay(const StreamTrace&, const ModelStack&, const Intervention&) const;
    bool admissible(const Intervention&, int ctx_len) const;
  };
}
```

## 5. Objectives

1. A1/cycle: over ≥ 10⁴ random factual-rewrite probes, `max deviation ≤ 10⁻¹²` (L-CY, G-C6-1).
2. Causality: positions before `s` are byte-identical after any admissible intervention (G-C6-2).
3. Determinism: same `(T, ι)` → bit-identical replay (G-C6-3).
4. Non-triviality harness: `do(token)` with `x̃ ≠ x` changes the suffix measurably on a
   *random-init* stack (sanity that wiring is live; the semantic-quality gate L-CF executes in
   Phase V) (G-C6-4).
5. Routing intervention executes and is recorded in provenance (G-C6-5).
6. Admissibility rejects out-of-range interventions with typed errors, 100% of probes (G-C6-6).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C6-1 / L-CY | cycle invariant | ≤ 1e−12, ≥ 10⁴ probes |
| G-C6-2 | causality (prefix untouched) | byte-identical |
| G-C6-3 | determinism | bit-identical |
| G-C6-4 / L-CF | non-triviality harness | runs; verdict gated to Phase V |
| G-C6-5 | do(route) | executes + provenance |
| G-C6-6 | admissibility | 0 silent coercions |

## 7. Non-goals

No free-form "editing" of traces beyond the typed intervention language; no numeric what-if
computation (C0's exclusive right, reached only through C9); no claim of reply quality before
the Phase-V L-CF verdict.
