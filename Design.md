# Design.md — CFIM-L v1.0: The Conversational Counterfactual Architecture

**Document class:** normative architecture (the high-order design of record)
**Owner:** the lead (specification + harness authority). Implementation is delegated, one
component at a time, to autonomous agents under the conformance protocol of §6.
**Status:** FROZEN for the architecture round. Supersedes the parameter budget of
`cfim-cpp/CFIM-L-ARCH.md` v0.3 §6 (arithmetic corrected here); v0.3's principle and DROP/KEEP
decision record remain binding.
**Scope of this round:** architecture and its component implementations with synthetic
conformance gates. **No training campaign in this round** (Phase V is a separate round).

---

## 1. Purpose and lineage

CFIM shipped as a certified counterfactual engine over quantitative causal nodes (Z, X, Y):
transport mechanisms, exact likelihood, exact abduction, `do()` semantics, support refusal,
measured certificates — 18/18 gates green, exit code = ship decision.

CFIM-L extends the *same architecture family* to language. The thesis of this design:

> **A conversation is a causal graph.** Each token is a node generated from its context by an
> invertible transport mechanism driven by exogenous noise; reading is abduction; speaking is
> transport sampling; "what would the reply have been if that word had differed" is an
> intervention; and "I have never seen this kind of sentence" is support validation.

Nothing is borrowed from the transformer's proprietary core. The component decision record
(`cfim-cpp/CFIM-L-ARCH.md` §0) is binding law: similarity-softmax routing, additive value
mixing, O(N²) all-pairs scoring, and the per-position FFN knowledge-sandwich are **dropped**.
The functions they served are provided by **evidence routing** and **transport generation**.

## 2. From the certified engine to CFIM-L (organ transplant)

| Engine organ (shipped, frozen) | CFIM-L organ (this design) |
|---|---|
| Causal graph over Z, X, Y | causal graph over tokens: each token's parents = its memory slots |
| Transport mechanism g(pa)+s(pa)·u | per-slot transport mechanisms on embeddings (ATN-4) |
| Exogenous noise u (the fortune) | exogenous noise per token (the "choice" behind a word) |
| Exact change-of-variables likelihood | exact closed-form mixture likelihood (ATN-6/7) |
| Abduction = exact triangular inverse | abduction = per-level inversion (ATN-8) |
| `do(x)`, `do(z)` + INV-1′ cycle | `do(token)`, `do(route)` + text cycle invariant (ATN-12) |
| E-1 support validation | context NLL floor + refusal (ATN-14) |
| p95 measured certificates | calibrated NLL certificates, DKW/binomial CIs |
| Phase II guarded MMD alignment | dialogue-pair alignment, same guard theorem |
| `cfim_server` + business demo | conversation substrate on the same server contract |

The engine itself is **frozen** (§5, Law L5). CFIM-L integrates with it through its published
serving contract only, and inherits its iron rule: **numbers are spoken only if the certified
engine produced them.**

## 3. The formal architecture — Abductive Transport Network (ATN)

### 3.1 Notation

| Symbol | Meaning |
|---|---|
| V, d | vocabulary size; embedding dimension |
| x_t ∈ V | token at position t; z_t ∈ R^d its embedding (ATN-1) |
| E ∈ R^{V×d} | codebook (trained) |
| L | number of levels (depth); ℓ = 1..L |
| W, F, m | recency window size; topic families; slots per family |
| F′ = F+1 | families including family 0 = the recency window |
| d_m, H | compressed state dimension; MLP hidden width |
| h^(ℓ)_t ∈ R^d | abduced state of token t at level ℓ |
| B^(ℓ) | level-ℓ topic memory bank: F families × m slots × d_m |
| g, s | mechanism location and (positive) scale vectors |
| β, π | family routing; within-family routing (a priori, before seeing z_t) |
| r_j | abductive posterior responsibility of slot j |
| α_ℓ | level pooling weights (learned, softmax) |

### 3.2 The generative model

```
(ATN-1)  z_t = E[x_t] + δ_t,                    δ_t ~ U[0, ε)^d  (dequantization)
(ATN-2)  h^(0)_t = z_t ;
         h^(ℓ)_t = Ψ^(ℓ)( z_t , u^(ℓ)_t , e_c(c^(ℓ)_t) )            (abduced state)
(ATN-3)  window slot k:   m^(ℓ)_{t,k} = C^(ℓ)( h^(ℓ−1)_{t−k} , e_k ),  k = 1..W
         topic slot (f,j): state = B^(ℓ)[f,j]                        (EMA-written, ATN-10)
(ATN-4)  ( g_j , s_j ) = M^(ℓ)( m_j , e_type(j) ),  s_j = s_min + γ·softplus(·) > 0
(ATN-5)  β_t  = softmax( FamNet^(ℓ)( C^(ℓ)(h^(ℓ−1)_{t−1}, e_1) ) )   over F′ families
         π_{j|f} = softmax( PriNet^(ℓ)( summary_t , e_f ) )          over m slots
         p_j = β_{f(j)} · π_{j|f}                                    (hierarchical prior)
(ATN-6)  p^(ℓ)( z_t | z_{<t} ) = Σ_j p_j · N( z_t ; g_j , diag(s_j²) )
(ATN-7)  p_θ( z_t | z_{<t} )  = Σ_{ℓ=1}^{L} α_ℓ · p^(ℓ)( z_t | z_{<t} )   (linear opinion pool)
(ATN-10) topic write: for each family f ≥ 1 with β_f ≥ 1/F′:
             B^(ℓ)[f, cursor_f] ← α_B · B^(ℓ)[f, cursor_f] + (1−α_B) · C^(ℓ)(h^(ℓ−1)_t , e_f)
         (cursor_f advances cyclically per write; deterministic)
```

**Training objective (exact, closed-form, surrogate-free):**

```
(ATN-11)  L(θ) = −(1/N) Σ_t log p_θ(z_t | z_{<t})   [ + λ_aux Σ_ℓ aux-level NLL, optional ]
```

No ELBO, no sampling, no score-function estimators anywhere in the training path. Gradients
of log-mixtures are exact via the responsibility identity (Thm R2, SPECS/COMP-04).

### 3.3 Reading: abduction

```
(ATN-8)  r_{t,j} = p_j N(z_t; g_j, s_j) / Σ_k p_k N(z_t; g_k, s_k)   (posterior responsibility)
         c^(ℓ)_t = argmax_j r^(ℓ)_{t,j}  (or posterior sample; mode is normative default)
         u^(ℓ)_t = ( z_t − g_{c} ) ⊘ s_{c}                            (exact, coordinate-wise)
```

The latent trace {(u^(ℓ)_t, c^(ℓ)_t)} of an utterance is its causal explanation: which slot
explained each word, and what inner choice each mechanism expressed.

### 3.4 Writing: generation and decoding

```
(ATN-9)  c ~ Cat(p_j) (temperature τ) ;  u ~ N(0, I_d)
         z = g_c + s_c ⊙ u ;  x = argmin_v ‖ (E[v] − g_c) ⊘ s_c ‖₂   (Mahalanobis decode)
         [optional: rerank top-k candidates by full mixture likelihood]
```

### 3.5 Intervention and counterfactuals

```
(ATN-12) do(token_s := w̃):  substitute z^(0)_s = E[w̃] + δ_s; keep {(u^(ℓ)_t, c^(ℓ)_t)}_{t>s}
         fixed; re-run the forward pass; read the continuation.
         do(route^(ℓ)_s := f): force the level-ℓ family routing at s; keep everything else.
         Cycle invariant (INV-1′ analog): do(token_s := x_s) must reproduce the factual
         sequence exactly (Theorem A3, SPECS/COMP-06; gate L-CY).
```

### 3.6 Honesty

```
(ATN-14) context score  s(ctx) = mean_t [ −log p_θ(z_t | z_{<t}) ]  over the context
         flag REFUSAL if  s(ctx) > μ_null + κ·σ_null   (corpus floor, SPECS/COMP-07)
```

Certified quantities: calibrated NLL with confidence intervals, probe accuracies with exact
binomial intervals, and — for every numeric value spoken — the engine's own measured
certificate (iron rule, Law L7).

### 3.7 Complexity and scalability

- Per token per level: O((W + F·m)·(d_m·H + H·d)) flops — **constant in sequence length**.
- Training pass: L sequential level computations, each parallel over N positions (Thm S2) —
  the same training-parallelism class as the dropped architecture, without its O(N²) matrix.
- Generation: O(L·(W+F·m)) per token, incremental state (Thm S3); memory O(N·d) per level.
- Scale axes: depth L, width d/H, slot count, codebook V — all linear-composable; mixture
  dilution is controlled by family competition (Thm R8).
- **Knowingly dropped:** all-pairs exact reach. Topic memory gives topic-level long reach;
  verbatim long-range copying is the expected weak spot, measured by gate L-LR (not assumed).

### 3.8 Expressiveness and honest standing

The class contains context-dependent Gaussian mixtures over embeddings: universal approximators
of conditional densities on compact sets (Thm R6). At equal parameters, first-generation CFIM-L
will likely generate **less fluent prose** than a decade-tuned transformer. What it has that no
transformer has structurally: exact abduction, interventional `do()` on words and routes, a
refusal boundary, and calibrated certificates. The bet: **for business conversation,
trustworthy beats fluent.** Phase-V gates exist to falsify this bet, not to flatter it.

## 4. Component decomposition (delegation units)

Nine major components, each owned end-to-end by one agent, delegated **one at a time** in
dependency order:

| ID | Component | One-line responsibility | Spec | Harness |
|---|---|---|---|---|
| COMP-01 | KERN | numerical kernel foundation: RNG, distributions, Φ⁻¹, W₁/MMD², stable primitives | SPECS/COMP-01-KERN.md | HARNESS/COMP-01-KERN.md |
| COMP-02 | TOK | byte-BPE tokenizer trained in-repo, codebook, dequantization bridge | SPECS/COMP-02-TOK.md | HARNESS/COMP-02-TOK.md |
| COMP-03 | MEM | hierarchical slot memory: recency window, topic banks, EMA writes | SPECS/COMP-03-MEM.md | HARNESS/COMP-03-MEM.md |
| COMP-04 | MECH | transport mechanisms, family/prior routing, exact mixture likelihood | SPECS/COMP-04-MECH.md | HARNESS/COMP-04-MECH.md |
| COMP-05 | STACK | level composition, pooled density, training & generation passes, checkpoints | SPECS/COMP-05-STACK.md | HARNESS/COMP-05-STACK.md |
| COMP-06 | CFE | abduction, do(token)/do(route), cycle invariant, counterfactual engine | SPECS/COMP-06-CFE.md | HARNESS/COMP-06-CFE.md |
| COMP-07 | CERT | support validation, refusal, calibrated certificates | SPECS/COMP-07-CERT.md | HARNESS/COMP-07-CERT.md |
| COMP-08 | SERVE | conversation substrate, decode, session state, iron-rule engine integration | SPECS/COMP-08-SERVE.md | HARNESS/COMP-08-SERVE.md |
| COMP-09 | TRAIN | trainer architecture: exact NLL loop, schedules, alignment, scaling plan | SPECS/COMP-09-TRAIN.md | HARNESS/COMP-09-TRAIN.md |

Dependency DAG (an arrow means "implements against the upstream interface"):

```
KERN ──► TOK ──► MEM ──► MECH ──► STACK ──► CFE ──► CERT ──► SERVE
                   ▲                 ▲                  │
                   └─────────────────┴──── TRAIN ────────┘
(TRAIN consumes TOK+MEM+MECH+STACK; SERVE integrates the frozen certified engine via its
 published contract api.h — read-only dependency, no modification.)
```

## 5. The Law (invariants binding every agent)

- **L1.** No transformer-proprietary components: no query/key similarity softmax, no additive
  value mixing, no O(N²) all-pairs score matrix, no per-position FFN sandwich. (Binding
  decision record: `cfim-cpp/CFIM-L-ARCH.md` §0.)
- **L2.** Nothing downloaded: no pretrained weights, vocabularies, tokenizers, or libraries.
  C++17, standard library only. Corpora = the collected public-domain text in `data/` and
  authored dialogue labeled as authored.
- **L3.** Every mathematical claim in SPECS/ carries either a proof or a citation, and every
  normative behavior carries a machine-checkable gate.
- **L4.** Exactness: training objective is the closed-form NLL (ATN-11); any approximation
  must be gated against the exact baseline and disclosed.
- **L5.** The certified engine `cfim-cpp/` is frozen. Integration through its published
  contract (`include/cfim/api.h`) only; no edits inside `cfim-cpp/`.
- **L6.** Determinism: fixed seeds; two runs bit-identical; ASan/UBSan clean.
- **L7.** Iron rule: numeric values in generated conversation come only from the certified
  engine; violations are machine-detected (gate L-IRON).
- **L8.** This round is architecture: no training campaign on real corpora. Trainer gates are
  synthetic-scale exactness checks only.

## 6. Conformance protocol

1. The lead issues **one** component at a time: the agent receives `HARNESS/COMP-XX-*.md`.
2. The agent implements its component under `cfim-l/` (self-contained; may adapt kernel code
   from `cfim-cpp/include/cfim/` with attribution comments, no cross-includes).
3. The agent runs its gates (`cfim-l/gates/` binaries; exit code 0/1; evidence in
   `cfim-l/gates/evidence/`). **Gates are the only truth.**
4. When every gate is green the agent writes `REPORT/COMP-XX-*.md` (template in
   `REPORT/README.md`): STATUS **CONFORMANT**, gate table with exit codes, evidence,
   decisions, deviations. Then PR → merge.
5. **Blocked is the exception, not a state.** A report may carry STATUS **BLOCKED** only for
   (a) a specification defect (exact section cited), (b) environmental impossibility (evidence
   attached), or (c) an upstream interface mismatch (both sections cited) — and it must
   propose at least two resolutions. Everything else the agent decides itself, documents under
   DECISIONS, and keeps working until conformant.
6. The user relays prompts and reports; the lead adjusts specifications or re-delegates.

## 7. Gate catalog

Component gates (`G-<COMP>-n`, normative per spec) are this round's conformance criteria.
Integration gates (`L-*`) run in the Phase-V round on the trained model:

| Gate | Certifies | Owner |
|---|---|---|
| L1 | held-out NLL falls during training | TRAIN |
| L2 | terminal conversation works | SERVE |
| L-BIND | pronoun-resolution probe (dynamic binding) | TRAIN |
| L-CF / L-CY | word-swap counterfactual sensibility / cycle exactness | CFE |
| L-SUP | adversarial contexts refused | CERT |
| L-LR | long-range topic binding measured | TRAIN |
| L-IRON | numbers only from the certified engine | SERVE |

## 8. Phase plan

- **Architecture round (this one):** Design.md + SPECS/ + HARNESS/ + REPORT/ + component
  implementations with green synthetic gates.
- **Phase V (next):** train 2–8M parameters on `data/` (config C_V below) on CPU; all L-gates.
- **Phase X:** frozen design at the C_X budget (~135M) on GPU hardware; multi-billion-token
  corpus; honest cost: order of 1–4 GPU-weeks on one modern GPU.

## 9. Parameter budget (arithmetic of record)

```
N(θ) = V·d                                     (codebook)
     + L·[ (d + c_c)·d_m                       (compression C)
         + (d_m + c_t)·H + H·2d                (mechanism net M)
         + (2d + c_e)·d                        (abduced-state net Ψ)
         + routing nets (FamNet, PriNet) ]     (≈ (d_m+c_f)·H_r + H_r·(F′+m))
```

| Config | d | d_m | H | L | V | W | F | m | N(θ) |
|---|---|---|---|---|---|---|---|---|---|
| C_V (Phase V) | 128 | 128 | 512 | 4 | 16k | 8 | 2 | 16 | ≈ 3.1M |
| C_X (Phase X) | 640 | 640 | 2560 | 16 | 30k | 16 | 4 | 64 | ≈ 131M ± 5% |

Exact arithmetic and the counting gate (G-TR-6: counted parameters match the formula) are
normative in SPECS/COMP-09. Topic banks are state, not parameters.

## 10. Repository layout

```
CFIM/
  Design.md  SPECS/  HARNESS/  REPORT/        ← this architecture round
  SPECS.md  validation/                       ← v2.0 engine contract + audit (frozen)
  cfim-cpp/                                   ← certified engine (FROZEN, Law L5)
  data/books/                                 ← collected public-domain corpus
  cfim-l/                                     ← agent implementations
    include/cfiml/<comp>.h … src/ … gates/ … checkpoints/
```

## 11. Glossary

slot · mechanism · family · responsibility · abduction · dequantization · opinion pool ·
topic bank · cycle invariant · iron rule — as defined in §3 and in each spec's Definitions.

## 12. Document map

- SPECS/COMP-01..09 — independent formal specifications (mathematics, interfaces, gates).
- HARNESS/COMP-01..09 — one delegation harness per component.
- REPORT/README.md — the conformance-report protocol and template.
