# CFIM-L — CFIM becomes conversational in its own architecture

> **Superseded in part:** the fixed-window design in §2 below was the v0 sketch; it fails
> requirement R1 (fixed wiring = pre-attention capability). The live design is
> **`CFIM-L-ARCH.md` v0.2 — Abductive Addressing + Transport Generation**, derived from
> `STUDY-TRANSFORMER.md`. This document remains as history and for its data plan (§5).

**Mission (the user's words):** make CFIM conversational as quick as possible — not by adapting a
transformer, not by downloading/swapping any open-weight model, but by extending CFIM's own
architecture to language. No attention, no transformer components, nothing borrowed but mathematics
CFIM already owns.

## 1. Core idea

CFIM was never about price and revenue. It is a machine for **causal nodes with honest
uncertainty**: each node is generated from its parents by a transport mechanism
`v = g(pa) + s(pa)·u` with exact likelihood, exact inversion, identification theory, and measured
certificates. Language fits that machine:

> A conversation is a causal graph. Each token's node is generated from the previous K tokens
> (its parents) by the same transport mechanisms. The exogenous noise u is the "choice" behind
> the word. Training is the same exact Phase-I likelihood on real text. Generation is conditional
> transport sampling. And the support/honesty layer makes it refuse contexts outside its
> experience — the chatbot that says "I don't know this kind of sentence" instead of bluffing.

## 2. Architecture (normative for this build)

| # | Component | Spec | CFIM file reused |
|---|---|---|---|
| 1 | Tokenizer | our own byte-level BPE, vocab ~8–16k, trained on our corpus | new `lang/tok.h` (same style as rng/mlp) |
| 2 | Node value | token → continuous embedding, dim d ≈ 48–64, **+ uniform dequantization noise** (discrete→continuous bridge; disclosed, standard flow technique) | embeddings table in `lang/model.h` |
| 3 | Graph | chain with window: node t has parents = embeddings of tokens t−1 … t−K (K ≈ 6–8) | parent structure as in `scm.h`/`model.h` |
| 4 | Mechanism | shared conditioner MLP (K·d → H → 2d), per-coordinate transports `v_j = g_j(pa) + s_j(pa)·u_j`, s > 0 by softplus — monotone, diagonal Jacobian, **\|det J\| = Π s_j exact** | `mlp.h`, `model.h` mechanism pattern |
| 5 | Training | Phase I: exact change-of-variables NLL over the token stream; Adam + cosine (same trainer); Phase II (later): dialogue alignment + cycle invariant | `trainer.h` |
| 6 | Generation | sample u ~ N(0, I) → transport → embedding → token (temperature over NLL-weighted candidates); feed back into the window | conditional sampling as in `api.h` |
| 7 | Honesty layer | per-context NLL vs corpus null: contexts far below the floor → **refusal**, exactly like E-1 support validation | `api.h` pattern |
| 8 | Cycle invariant (INV-1′ analog) | reply–abduce round trip: invert the generated reply's nodes; the abduced parent latents must reconstruct the context (drift ≤ ε) | INV-1′ cycle monitor, `trainer.h` |
| 9 | The iron rule | numbers in conversation come ONLY from the certified CFIM engine (`cfim_server`); the language layer verbalizes, never invents | `api.h` CfEngine |

## 3. What is deliberately NOT in here

- No self-attention, no attention heads, no positional encodings, no transformer block.
- No downloaded weights, no pretrained anything, no API calls at train or serve time.
- No pretending fluency: the window K limit is real (reads a few words of context), the CPU
  training scale is real (~1–10M parameters, tens of MB of real text, hours not GPU-weeks).

## 4. Honest expectations

- It will converse in **plain, simple sentences** — question → answer, small talk, honest "I
  don't know" — not GPT-2-level prose. Every word it speaks comes from its own training on data
  we collected, and the training loss/samples are visible live while it learns.
- English first (public-domain corpora are abundant). The architecture is language-agnostic:
  Amharic is the planned second language (Unicode byte-level BPE needs no change).
- Unique capability vs any transformer chatbot: **counterfactual language** — change a word in
  the context, re-run the transports from the same abduced noise, and get "what the reply would
  have been" — with the same AAP semantics as the business engine.

## 5. Data plan (real, collected, no tricks)

- Dialogue-rich public-domain books (Project Gutenberg): teaches English and conversation rhythm.
- An authored business Q&A corpus (analyst ↔ businessperson, what-if questions): teaches it its
  job — like the SCMs, worlds we author, labeled as such.
- Corpora stored under `data/` with source list; tokenizer trained only on what we collected.

## 6. Milestones

- **L0** — corpus collected (10–20 MB), our BPE tokenizer trained, stats verified.
- **L1** — CFIM-L model + exact NLL training loop running; loss falling on held-out text.
- **L2** — generation + terminal chat; live samples during training.
- **L3** — honesty layer (out-of-support refusal) + cycle invariant test.
- **L4** — wire numeric what-if questions to the certified engine; mouth speaks brain's numbers.
- **L5** — (optional) Amharic second language.
