# SPECS/C9 — SERVE: Conversational Serving Runtime

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

SERVE owns the *conversation*: the session loop, decoding (transport sampling + quantization),
utterance assembly, the honesty presentation contract (C7 verdicts verbatim), and the **iron
rule bridge** to C0 — the only path by which a number becomes a spoken fact. SERVE is the
system's face; every guarantee behind the face is owned by other components and presented,
never re-implemented, here.

## 2. Sub-components

1. **Session manager** — conversation state: the running token stream, its latent trace (C5),
   the memory banks per layer, per-turn HON verdicts (ledger).
2. **Decoder** — autoregressive generation: per position, prior `(β, π)` (C4, temperature τ),
   component election, `u ~ N(0,I)` (fixed-seed RNG), transport `z = g ⊕ s⊙u` (C3), quantize
   (C1); stop criteria (max length, end-of-turn token, repetition guard with the routing
   entropy signal from C7's sidecar).
3. **What-if intent bridge** — recognizes a numeric what-if utterance *only* via a deterministic
   grammar over tokens (number extraction from the token stream), constructs a `CfQuery`, and
   receives a `CfAnswer` from C0; the reply *verbalizes* the answer (mean/quantiles/certificate
   text) and never computes a number itself.
4. **Counterfactual reply path** — for "what would you have said if…" style utterances (Phase
   V): constructs a C6 intervention from the trace and speaks the replay.
5. **Presentation contract** — CERTIFIED (answer, badge optional), EXTRAPOLATE (answer +
   declaration), REFUSE (no answer + explanation). Verbatim from C7.
6. **Transport** — terminal loop and the same dependency-free HTTP pattern as `cfim_server`
   (one binary, embedded UI, no external assets — the shipped product's pattern).

## 3. Formal specification

### 3.1 Decoding semantics (binding)

At each generated position the decoder samples component `c ~ (β, π)` at temperature `τ`
(τ = 1 default; τ < 1 sharpens the *prior*, never the posterior — the posterior is C5's read
of observed text and is never heated), then `u ~ N(0, I_d)`, then `z = g_c ⊕ s_c ⊙ u`, then
token = `quant(z)` (C1). The generated stream is appended to the session and pushed through
ABD so the trace stays synchronized — **generation and reading use the same machinery**
(the twin-network discipline).

**Proposition (decoding is transport sampling).** The induced token law is the pushforward of
the mixture through quantization (C1 §3.4); it is a property of the model, not a decode-time
trick; repetition guards may *stop* generation but never re-rank tokens by content similarity.

### 3.2 The iron rule (Law #5 — binding, gate L-IRON)

Any numeric quantity spoken as a fact must satisfy: the number's characters appear in the C0
`CfAnswer` serialization for this turn, and the session ledger records the query, the answer,
and the certificate. The what-if bridge is the *only* component permitted to construct
`CfQuery`. Numeric self-generation (a number produced by decoding that is presented as fact)
is structurally prevented: the presentation layer suppresses and logs digit-runs in generated
text unless bridged. Gate G-C9-3 adversarially tests this.

### 3.3 Honesty presentation (binding)

REFUSE from C7 ⇒ the session replies with the refusal explanation and *no* model output.
EXTRAPOLATE ⇒ the reply carries the declaration sentence. Suppression or softening of a REFUSE
is an architectural violation. Gate G-C9-2.

### 3.4 Session determinism

Given (session state, RNG seed, config), a reply is bit-reproducible. Full session replay from
the transcript reproduces the ledger. Gate G-C9-4.

### 3.5 Latency budget (Phase V targets; measured, reported)

Per token decode ≤ 2 ms (Phase-V dims, CPU); first token ≤ 50 ms; HON verdict ≤ 10 µs; C0
bridge ≤ 10 µs (its measured 2.8 µs is headroom). Memory: constant in conversation length
beyond the trace window actually retained (disclosed retention policy: last 4k tokens).

## 4. Interface contract (normative)

```
namespace cfiml::serve {
  struct Reply { std::string text; hon::Verdict verdict; std::string declaration;
                 double decode_ms_per_token; cfim::CfAnswer bridged_answer;   // if any
                 std::string ledger_entry; };
  struct Session { Reply converse(std::string_view user_utterance); };
  struct Server  { void run(int port, const char* ccc_checkpoint); };  // cfim_server pattern
}
```

## 5. Objectives

1. Terminal chat loop with a deterministic session: identical transcript + seed ⇒ identical
   ledger (G-C9-4).
2. Honesty contract: injected C7 verdicts are presented verbatim — REFUSE never bypassed,
   100% of probes (G-C9-2).
3. Iron rule: adversarial prompts attempting to make the model speak a computed-sounding
   number without a C0 bridge — 0 successes, all logged (G-C9-3 / L-IRON).
4. What-if bridge: "what if we charged 1.8 for this segment (z 0.4, x 0.75, y 1.1)" style
   utterances produce a C0 query and a verbalized certified answer (numbers verbatim from
   `CfAnswer`) (G-C9-5).
5. Decoding throughput at Phase-V dims: ≥ 500 tokens/s CPU on the smoke-trained model (G-C9-6).
6. The server binary serves the session over HTTP with the embedded UI pattern (no external
   assets) (G-C9-7).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C9-2 | honesty presentation | 0 bypasses |
| G-C9-3 / L-IRON | iron rule | 0 numeric self-facts |
| G-C9-4 | session determinism | bit-identical |
| G-C9-5 | bridge correctness | numbers verbatim from CfAnswer |
| G-C9-6 | decode throughput | ≥ 500 tok/s |
| G-C9-7 | serving | HTTP + embedded UI |

## 7. Non-goals

No beam search, no logit re-ranking, no "content-similarity" retrieval over history (the decode
law is transport sampling, full stop); no streaming graphic polish before the guarantees are
presented; no second numeric engine — C0 is the only source of numbers, forever.
