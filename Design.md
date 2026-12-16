# CFIM — Master Architecture Design
**Document authority level: L0 (highest). Supersedes and incorporates `cfim-cpp/CFIM-L-ARCH.md` v0.3.**
Version 1.0 · Architecture round (design only — training runs are gated to later rounds)

---

## 0. Mission and standing

**Mission.** Transform the shipped, certified counterfactual engine (`cfim-cpp/`, 18/18 gates,
exit-code ship decision) into **CFIM-L**: a sophisticated, scalable, *conversational* model that
is architecturally independent of the transformer (not under it, per the DROP/TRANSFORM/KEEP/ADD
record in `cfim-cpp/STUDY-TRANSFORMER.md`), is trained from scratch on collected corpora (never
downloaded), and is shaped, end to end, as counterfactual intelligence: abduction, intervention,
refusal, certificates. Final success is measured against the transformer on **performance and
cost**, not on prose polish.

**Principle (one sentence).** *Attention routes by similarity; CFIM-L routes by evidence — every
context slot offers an invertible transport mechanism as a hypothesis about the next token, the
router weighs hypotheses by exact Bayesian posterior, reading is abduction, writing is transport
sampling, and every answer carries a measured boundary of trust.*

**This round's scope.** Architecture only: every component specified formally
(`SPECS/`), every agent delegation contract written (`HARNESS/`), every conformance gate defined.
Training pipelines are specified (objectives, monitors, gates) but **no large training run is
authorized in this round**; Phase V execution is a later, separately-gated round.

---

## 1. Roles and workflow

| Role | Held by | Responsibility |
|---|---|---|
| **Architect** | this agent (specification owner) | owns `Design.md`, `SPECS/`, `HARNESS/`, gate definitions; adjusts instructions when agents block; monitors start→success |
| **Implementer agents** | external autonomous agents (one component at a time) | implement exactly one component per `HARNESS/C#-*.md`; open PRs; iterate until all gates green; sign off `CONFORMANT` in `REPORT/` |
| **Courier** | the user | relays harness prompts to agents and results back |

**Conformance model.** A component is *conformant* iff (i) its specification `SPECS/C#-*.md` is
implemented in full, (ii) its gate binary runs all listed gates green, (iii) the repo-level gate
runner exits 0, (iv) the sign-off report `REPORT/C#-*.md` records the evidence. Agents merge
their own PR **only** at conformance. A blocked agent reports `BLOCKED` citing the exact
specification clause and attempted alternatives — weak blockers are rejected by the harness
contract; the agent is bound to make a better decision and continue.

**The Law (invariants; non-negotiable, travel inside every harness prompt):**
1. Nothing under the transformer architecture: no QK-similarity softmax routing, no additive
   value mixing, no per-position FFN sandwich, no attention heads (binding record: `cfim-cpp/STUDY-TRANSFORMER.md`).
2. Nothing downloaded that is a model: no pretrained weights, no external model APIs. Corpora
   and tokenizer vocabularies are built from collected text only.
3. Every claim carries a falsification gate; every gate is machine-checked; exit codes decide.
4. The certified causal core (`cfim-cpp/`) is **frozen**; changes require new gates passing first.
5. Numbers in conversation originate **only** from the certified core (the iron rule).
6. Honesty is structural: out-of-support inputs are refused or flagged, never silently answered.

---

## 2. System overview

```
                        ┌────────────────────────────────────────────────────┐
 user sentence ──► C1 SYM ──► tokens ──► codebook embeddings z_t (+dequant)  │
                        │                                                     │
                        ▼                                                     │
              C2 MEM  hierarchical memory: window slots + topic families     │
                        │  (O(1) updates; linear in sequence length)         │
                        ▼                                                     │
              C3 MECH  transport mechanisms (g_j, s_j) per slot              │
                        │  s_j > 0 softplus; monotone; exact diagonal Jacobian│
                        ▼                                                     │
              C4 ROUTE hierarchical evidence routing                         │
                        │  p(z_t|past) = Σ_f β_f Σ_j π_j N(z_t; g_j, s_j)    │
                        ▼                                                     │
     ┌──────────┐   C5 ABD   abduce latent trace {(u_t, c_t)} per token      │
     │ C7 HON   │◄──────────  support verdict: CERTIFIED/EXTRAPOLATE/REFUSE  │
     └──────────┘                                                        │     │
                        ▼                                                     │
              C6 CF    counterfactual semantics on language:                 │
                        do(word), do(route), interventional replay           │
                        │                                                     │
                        ▼                                                     │
              C8 TRAIN exact-NLL trainer + guarded Phase-II dialogue align   │
                        │ (architecture now; execution gated to later round)  │
                        ▼                                                     │
              C9 SERVE conversational runtime ── numbers ──► C0 CCC (frozen) │
                        │  iron rule: C9 verbalizes, C0 computes              │
                        ▼                                                     │
              C10 GATES conformance harness: repo exit code = conformance    │
                        └────────────────────────────────────────────────────┘
```

---

## 3. The mathematical core (shared formal framework)

Full details live in the component specifications; this section fixes notation once.

### 3.1 Data, codebook, dequantization

Vocabulary `V` (byte-level BPE, ours), corpus token stream `x_1..x_N ∈ V^N`. Codebook
`E ∈ R^{|V|×d}`. Dequantization: `z_t = E[x_t] + h·v_t`, `v_t ~ U([−½,½]^d)`, lattice width `h`.

**Theorem (DQ, dequantization bound).** With `N(x_t) ≡ −log p(x_t | past) + d·log h`
(normalized discrete NLL),
`N(x_t) = −log E_{v_t}[p(E[x_t]+h·v_t | past)] ≤ E_{v_t}[−log p(z_t | past)] = J_t`.
Training minimizes the Jensen upper bound `J = (1/T)Σ_t J_t` (exact, sampling-free in
parameters); certification additionally reports the unbiased MC estimate of `N` with its SD
(estimator-power mandate, cf. SPECS.md v2.0 §9.3′).

### 3.2 Hierarchical memory (C2)

At layer `ℓ`, the parent set of position `t` is `P_t = {window slots t−1..t−W} ∪ {topic bank:
F families × m slots}`. Window slots shift O(1); topic slots update by EMA from abduced states,
O(1) per token. Slot state `m ∈ R^d` is produced by a compression net `C_ℓ`.

### 3.3 Transport mechanisms (C3)

Per slot `j`: `(g_j, s_j) = Mech(m_j, type_j)`, `g_j ∈ R^d`, `s_j ≥ s_min > 0` by softplus.
The token state is `z = g + s ⊙ u`, `u ~ N(0, I_d)`. Monotone, orientation-constant,
diagonal Jacobian, `|det J| = Π_k s_{j,k}` exact (the CFIM transport theorem, restated for
layer-conditional token states).

### 3.4 Evidence routing and exact likelihood (C4)

Predictive routing (computed from state at `t−1`, before seeing `z_t`):
`β = softmax(FamilyNet(summary))` over `F` families; `π^{(f)} = softmax(PriorNet(summary_f))`
within family. The exact conditional:

`p(z_t | z_{<t}) = Σ_{f=1}^{F} β_f · Σ_{j∈fam(f)} π_j · N_d(z_t; g_j, diag(s_j²))`.

**Theorem (exactness).** The training objective `J` is the exact negative log-likelihood of the
dequantized token stream under the hierarchical mixture — no ELBO, no surrogate, no sampling in
the objective (R4).

**Abductive posterior (responsibility):** `w_j(z_t) = β_{f(j)} π_j N(z_t; g_j, s_j) / p(z_t)`.

### 3.5 Depth = causal hierarchy

Layer `ℓ` models `p(z^{(ℓ)}_t | z^{(ℓ−1)}_{≤t})`; layer-1 input is the codebook embedding with
dequantization; the full-stack likelihood is `Π_ℓ Π_t p(z^{(ℓ)}_t | ·)` — a Markovian hierarchy
of CFIMs, each layer conditioning on the *abduced* latents `(u, c)` of the layer below.

### 3.6 Abduction (C5)

Given observed `z_t`: `c_t = argmax_j w_j(z_t)` (default; posterior sampling configurable) and
`u_t = (z_t − g_{c_t}) ⊘ s_{c_t}` coordinate-wise — exact inversion. The **latent trace**
`{(u_t, c_t)}_{t=1..N}` is the unit's "inner choice" record.

### 3.7 Counterfactual semantics (C6)

**Definition (interventional replay).** For intervention `do(x_s = x̃)` at token `s`: replace
the slot state at `s`, **keep `{(u_t, c_t) : t > s}` fixed**, re-run the forward stack. The
resulting stream is the counterfactual reply — same inner choices, different cause.

**Axiom A1 (consistency / cycle, gate L-CY).** `do(x_s = x_s)` (factual rewrite) must reproduce
the factual stream: `max_t ‖z̃_t − z_t‖_∞ ≤ ε_cons` over ≥10⁴ probes.

**Theorem (well-definedness).** Interventional replay is a deterministic total function of the
trace and the intervention; A1 holds exactly in exact arithmetic (implementation gate verifies
numerical faithfulness — the INV-1′ role).

**do(route):** forcing `β`/`π` at a position is an intervention on the *routing* variable —
impossible in any transformer (structural absence), first-class here.

### 3.8 Honesty layer (C7)

Per-context score `S(ctx) = mean_t [−log p(z_t | past)]`; corpus null `(μ*, σ*)` from held-out
text. Verdicts: `S ≥ μ* − κσ*` → CERTIFIED; `μ*−κσ* > S ≥ μ*−τσ*` → EXTRAPOLATE (declared);
`S < μ*−κσ*` → REFUSE (κ=3, τ=1 defaults).

**Proposition (false-refusal bound, Cantelli).** For in-distribution contexts,
`P(REFUSE) ≤ 1/(1+κ²)` ≈ 0.10 at κ=3; the empirical rate is reported (calibration, not just theory).

### 3.9 Complexity (scalability theorem)

Per token: `O(L·(W + F·m)·d·H)` flops, **constant in sequence length**; per sequence `O(N)`;
slot memory `O(L·(W+F·m)·d)`; no `N²` term exists anywhere in the design. Parameter scaling is
the generic depth×width×families axis; the 135M budget table is in `cfim-cpp/CFIM-L-ARCH.md` §6.

### 3.10 Disclosed approximations (no hidden cousins)

1. Dequantization is the discrete→continuous bridge (Theorem DQ bounds the gap).
2. Decoding (`argmin_i ‖z − E_i‖`) induces a pushforward token law, a disclosed approximation
   to cell-mass (reported alongside, never silently).
3. Topic-level (not verbatim) long-range reach — gate **L-LR** measures the truth.
4. Mixture label-switching: window slots are position-identified; topic slots are identified
   only up to permutation (stated as a Proposition in `SPECS/C2-MEM.md`).

---

## 4. Component decomposition (one agent per component)

| ID | Component | Path | Spec | Harness | Depends on | Wave |
|---|---|---|---|---|---|---|
| C0 | **CCC** — Certified Causal Core (frozen, exists) | `cfim-cpp/` | `SPECS/C0-CCC.md` | `HARNESS/C0-CCC.md` | — | 0 |
| C1 | **SYM** — Symbolizer & codebook | `cfim-l/sym/` | `SPECS/C1-SYM.md` | `HARNESS/C1-SYM.md` | — | 1 |
| C2 | **MEM** — Hierarchical memory substrate | `cfim-l/mem/` | `SPECS/C2-MEM.md` | `HARNESS/C2-MEM.md` | C1 | 2 |
| C3 | **MECH** — Transport mechanism bank | `cfim-l/mech/` | `SPECS/C3-MECH.md` | `HARNESS/C3-MECH.md` | C2 | 2 |
| C4 | **ROUTE** — Hierarchical evidence router | `cfim-l/route/` | `SPECS/C4-ROUTE.md` | `HARNESS/C4-ROUTE.md` | C2, C3 | 3 |
| C5 | **ABD** — Abduction & latent trace | `cfim-l/abd/` | `SPECS/C5-ABD.md` | `HARNESS/C5-ABD.md` | C3, C4 | 4 |
| C6 | **CF** — Counterfactual semantics engine | `cfim-l/cf/` | `SPECS/C6-CF.md` | `HARNESS/C6-CF.md` | C5 | 5 |
| C7 | **HON** — Honesty & support layer | `cfim-l/hon/` | `SPECS/C7-HON.md` | `HARNESS/C7-HON.md` | C4, C5 | 4 |
| C8 | **TRAIN** — Training pipeline (architecture) | `cfim-l/train/` | `SPECS/C8-TRAIN.md` | `HARNESS/C8-TRAIN.md` | C1–C5 | 6 |
| C9 | **SERVE** — Conversational runtime | `cfim-l/serve/` | `SPECS/C9-SERVE.md` | `HARNESS/C9-SERVE.md` | C0–C7 | 7 |
| C10 | **GATES** — Conformance harness & certification | `cfim-l/gates/` | `SPECS/C10-GATES.md` | `HARNESS/C10-GATES.md` | all | 1 (runner) & final |

Agents receive **one component at a time**, in wave order. C10's runner skeleton lands in wave 1
(each component then contributes its gates to the runner; the final C10 pass certifies the whole).

---

## 5. Inter-component interface summary (contracts are normative in SPECS/)

```
C1 SYM    : text ⇄ tokens; codebook E; dequantize(x, v) → z; quantize(z) → x
C2 MEM    : MemoryBank init(); push(z,u,c); MemoryView view(t) — O(1) per op
C3 MECH   : (g, s) = eval(SlotView) — s ≥ s_min; diag Jacobian; invert(z, c) → u
C4 ROUTE  : RouteOut {β, π, log p(z_t|past), w, entropy} = route(MemoryView, z_t)
C5 ABD    : Trace = abduce(TokenStream, Stack) — {(u_t, c_t, w_t)} exact
C6 CF     : TokenStream = replay(Trace, Intervention) — do(word) / do(route)
C7 HON    : Verdict {CERTIFIED, EXTRAPOLATE, REFUSE} = assess(ContextStats)
C8 TRAIN  : TrainingReport = fit(Corpus, Config) — exact NLL; guarded Phase II
C9 SERVE  : Reply = converse(Utterance, Session) — iron-rule bridge to C0
C10 GATES : repo exit code — 0 iff every component's gate binary is green
```

Language: C++17, dependency-free (the repo's standing rule). All numerics deterministic
(fixed-seed RNG, `cfim-cpp/include/cfim/rng.h` is the shared kernel).

---

## 6. Conformance gates (the machine-checked truth)

Gate IDs are defined in each `SPECS/C#-*.md` (with thresholds) and implemented once per
component. Repo-level: `cfim-l/gates/cfiml_gates` runs every component's gate binary; **exit 0
= the architecture is conformant**. Representative gates: exactness of NLL vs numeric
integration (C4), gradient check vs finite differences (C3/C4), cycle invariant L-CY (C6),
false-refusal calibration L-SUP (C7), complexity assertion L-LIN (C2), pronoun-binding probe
L-BIND (C5/ROUTE, Phase V), long-range probe L-LR (C2, Phase V), iron-rule enforcement L-IRON
(C9), freeze verification of C0 (C10).

**Phase note.** Gates that require a trained model (L-BIND, L-LR, quality gates) are *defined
now*, implemented now, and *executed* in the Phase V round; their gate binaries must run and
report `NOT-RUN (gated)` — never silently pass — until training is authorized.

---

## 7. Success definition (measured, not asserted)

1. **Architecture conformance (this round):** all `SPECS/` implemented, all gates green or
   correctly gated, `cfiml_gates` exits 0.
2. **Phase V (validation, later round):** 2–8M parameters trained on the collected corpus;
   held-out NLL falls; live generation; L-BIND, L-CF, L-CY, L-SUP, L-LR measured and reported.
3. **Phase X (scale, GPU round):** frozen design at the 135M budget; benchmarks vs a
   transformer at matched parameters: NLL/parameter, tokens/second on CPU, memory/token,
   long-context cost curve — **the performance-and-cost claim is a benchmark table, not an
   adjective**.
4. **End state:** conversational CFIM — abduces, intervenes, refuses, certifies; numbers only
   from the certified core.

---

## 8. Repository layout (after this round)

```
Design.md                 this document (L0 authority)
SPECS/                    formal component specifications (academic register)
HARNESS/                  one agent delegation prompt per component
REPORT/                   conformance sign-offs (agents write; template inside)
SPECS.md                  CFIM-SPEC v2.0 — the certified engine's normative contract (C0)
cfim-cpp/                 the shipped certified engine (C0, frozen)
cfim-l/                   the CFIM-L implementation tree (agents build here)
data/books/               collected public-domain corpus
validation/               v1 audit experiments (NC evidence)
```

## 9. Reference chain

`cfim-cpp/STUDY-TRANSFORMER.md` (why we are not under the transformer) →
`cfim-cpp/CFIM-L-ARCH.md` v0.3 (the principle) → **this document** (the system) →
`SPECS/C#-*.md` (the contracts, mathematics, objectives, gates) →
`HARNESS/C#-*.md` (the delegations) → `REPORT/C#-*.md` (the evidence).
