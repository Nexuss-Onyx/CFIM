# CFIM-L ARCHITECTURE v0.3 — Abductive Addressing + Transport Generation

**The core principle that replaces attention.** CFIM-L routes context by **explanatory
evidence**, not by similarity, and generates through **invertible transport mechanisms**, not
additive mixing.

v0.3 changelog (design-review output):
- §0 added: the component decision record (DROP / TRANSFORM / KEEP / ADD) — the architecture
  is now *derived* from an explicit component verdict, not assembled by intuition.
- §2 upgraded: **hierarchical evidence routing** (slot families → mechanisms) — fixes mixture
  dilution and the flat-memory scale risk found in review.
- §8 added gate **L-LR** (long-range binding probe) — the honest test of the one capability we
  knowingly gave up (attention's all-pairs reach).
- Scalability section sharpened: linear cost, MoE-style expert scaling, parameter path to 135M.

Status: DESIGN — frozen after user sign-off; then validated at 2–8M params (Phase V) before
the 135M build (Phase X).

## 0. Component decision record (the DROP / TRANSFORM / KEEP / ADD verdict)

The transformer's genuinely proprietary parts are: QK-similarity softmax routing, additive
value mixing, and the O(N²) all-pairs score matrix (plus the FFN knowledge-sandwich built on
that bus). **All of it is dropped.** Every function that remains is sourced from pre-2017
public mathematics or from CFIM itself — so no capability of CFIM-L is bounded by attention's
ceiling (the "not under the transformer" requirement).

| Decision | Component | Replacement / source |
|---|---|---|
| DROP | QK-similarity softmax routing | → evidence routing (abductive posterior over mechanisms) |
| DROP | additive value mixing | → transport generation g + s·u (invertible, exact) |
| DROP | O(N²) all-pairs scores | → hierarchical slot memory, linear cost |
| DROP | FFN knowledge-sandwich | → mechanisms that know (g/s nets per slot family) |
| TRANSFORM | content routing (function) | evidence routing: "which parent makes this word least surprising" |
| TRANSFORM | long-term context state (KV-cache function) | hierarchical topic memory bank, O(1) updates |
| TRANSFORM | dialogue shaping (SFT/RLHF function) | CFIM Phase II alignment on dialogue pairs |
| TRANSFORM | sampling (speaking act) | conditional transport sampling + likelihood decode |
| KEEP | autoregressive factorization | Shannon 1948 — public math, not transformer property |
| KEEP | BPE tokenizer, embedding codebooks | pre-transformer (BPE 1994) |
| KEEP | weight sharing across positions | convolution-era idea (1989) |
| KEEP | Adam, normalization, scale practice | generic optimization tools |
| ADD | transport mechanisms per slot; exogenous u; exact abduction; do() on words and routing; support refusal; measured certificates; INV-1′ cycle on text | CFIM organs — absent from every transformer at any size |

Conversation requires (a) autoregressive factorization, (b) content-dependent computation,
(c) scale. Only (b)'s transformer implementation was proprietary; it is the dropped part.

## 1. The principle in one paragraph

Every context slot (a recent token's state, or a compressed topic-memory slot) offers a
**hypothesis** about the next token: a transport mechanism z = g(slot) + s(slot)·u,
u ~ N(0,I). The router weighs slots by **how well their mechanism explains the observed
token** — the exact Bayesian posterior over mixture components. Reading is abduction (which
parent explains this word?); writing is generation (sample u, transport through the winning
mechanism, decode to a token). Attention asks *"which tokens are similar to me?"* — CFIM-L
asks *"which parent, acting as a cause, makes this word least surprising?"*

## 2. Layer anatomy (per position t, per layer ℓ) — hierarchical routing

```
z_t        continuous embedding of token t  (z = E[x_t] + dequant noise, dim d)
slots      P_t = {W recent positions} ∪ {topic bank: F families × m slots}
           slot state m = C_ℓ(state of source position)  — compression net (small MLP)
( g , s )  = MechNet_ℓ([m, slot-type])     — shared weights; g ∈ R^d, s > 0 softplus
β_f        = FamilyNet_ℓ(context summary)  — level-1 routing (over F families) — BEFORE z_t
π_j        = PriorNet_ℓ(family summary)    — level-2 routing (within family) — BEFORE z_t
w_j(z_t)   ∝ β_f π_j N(z_t; g_j, s_j)      — abductive posterior AFTER seeing z_t
p(z_t|past) = Σ_j β_f π_j N(z_t; g_j, s_j) — EXACT closed-form hierarchical mixture
next layer: slots carry (z_i, u_i, c_i) — depth conditions on abduced latents
```

- **Exact training objective:** NLL = − Σ_t log Σ_j β_f π_j N(z_t; g_j, s_j). No ELBO, no
  sampling, no surrogate (R4).
- **Exact inversion (abduction):** u_t = (z_t − g_{c_t}) / s_{c_t}, coordinate-wise (R3).
- **Generation:** c_t ~ hierarchical π (temperature), u_t ~ N(0,I), z_t = g_{c_t} + s_{c_t}·u_t,
  x_t = nearest codebook embedding, likelihood tie-break; feed z_t forward.
- **Slot updates:** recent window shifts O(1); topic slots are EMA-updated from abduced states
  O(1) per token; families compete (MoE-style) so specialists emerge instead of dilution.
- **Mixture entropy H(w)** is the per-token uncertainty — reported, and used by the honesty layer.

## 3. Counterfactual semantics (retained behavior — R2, R7)

For an observed utterance, abduce the latent trace {(u_t, c_t)} for every token.

- **do(word_s = w̃):** rewrite the slot at s, keep the SAME {(u_t, c_t)} for t ≥ s, re-run
  forward — "same inner choices, different cause."
- **do(route_s = f):** force the level-1 routing at s, keep everything else — interventional
  routing; impossible in any transformer.
- **INV-1′ analog (gate L-CY):** do(x) = x (factual rewrite, same u, same c) must reproduce
  the entire subsequent sequence — machine-checked.
- **Iron rule:** numeric quantities in conversation come ONLY from the certified CfEngine;
  CFIM-L verbalizes. Unchanged from the shipped system.

## 4. Honesty layer (R6)

Per-context mean log p(z_t | past) vs the corpus null (per-token entropy floor). Below floor
by margin κ → **out-of-support**: refuse or declare "outside my experience" (E-1 pattern on
text). Adversarial contexts (shuffled tokens, unseen language, random bytes) must be refused —
gate L-SUP.

## 5. Complexity & scalability (R5, R8)

- Per token per layer: O((W + F·m)·d·H) flops — **constant in sequence length**; total O(N).
- Memory: O(N·d) slot states (KV-cache order); no N² matrix anywhere.
- Expert scaling: slot families are mixture-of-experts; competition concentrates posterior
  mass — the known mechanism that scales to thousands of experts.
- Parameter path to 135M: depth × width × families (see §6) — the generic deep-scaling axis.
- **The honest price:** attention's exact all-pairs reach is dropped. Compressed memory gives
  topic-level long reach; verbatim long copying is the expected weak spot. Gate L-LR measures
  it; if Phase V falsifies topic-level reach, the design is revisited, not excused.

## 6. Parameter budget → 135M (SUPERSEDED — see Design.md §9, the arithmetic of record;
this v0.3 table under-counted; the formula and the counting gate live in SPECS/COMP-05/09)

| Block | Config | Params |
|---|---|---|
| Codebook embeddings | V = 32k, d = 512 | 16.4M |
| Compression nets C_ℓ | d→d, per layer | 16 × 0.26M = 4.2M |
| Family + prior routing nets | summary → family/slot scores | 16 × 1.4M = 22M |
| Mechanism nets MechNet_ℓ | [m, slot-type] → 1024 → (g, s) | 16 × 2.2M = 35M |
| Topic memory banks | 4 families × 64 slots × d, per layer | 16 × 0.33M = 5.3M |
| Decoder head + norms + biases | | ~12M |
| Depth margin + codebook growth | | ~40M |
| **Total (Phase X target)** | d=512, L=16, V=32k, W=16, F=4, m=64 | **≈ 135M** |

Flops/token ≈ 2×params — transformer-comparable; generation linear in N.

## 7. What is deliberately NOT in this architecture

- No query/key similarity softmax, no value mixing, no attention heads, no per-position FFN
  sandwich, no residual bus, no positional encodings (order enters through the causal window
  and slot structure).
- Nothing downloaded: tokenizer, weights, corpora — all ours.
- Only generic optimization plumbing is shared with the deep-learning world (Adam, norms) —
  tools, not transformer components.

## 8. Training & validation plan

- **Phase V (this CPU machine):** 2–8M params (d=96–128, L=2–3, V=8–16k, W=8, F=2, m=16) on
  the collected corpus. Gates:
  - **L1** held-out NLL falls; live sample generation during training.
  - **L2** terminal conversation: greetings/questions/honest "I don't know."
  - **L-BIND** pronoun-resolution probe (dynamic binding works via evidence routing).
  - **L-CF** word-swap counterfactual changes replies sensibly; L-CY cycle invariant ≤ ε.
  - **L-SUP** adversarial contexts refused.
  - **L-LR** long-range binding probe (topic-level reach measured, not asserted).
- **Phase X (GPU machine):** frozen v0.3 design at the §6 budget, multi-billion-token corpus;
  honest cost order 1–4 GPU-weeks on one modern GPU. Same code, dimension flags only.

## 9. Honesty about expected standing

At equal parameters, first-generation CFIM-L will likely generate worse prose than a
transformer tuned by ten years of engineering. What CFIM-L has that no transformer has
structurally: abduction, intervention, refusal, certificates. The bet: for business
conversation, **trustworthy beats fluent**. The Phase-V gates are built to falsify that bet —
and if they do, we say so and revisit.
