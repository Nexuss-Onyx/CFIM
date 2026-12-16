# CFIM-L Plan of Record (conversational CFIM, own architecture)

**Acceptance:** CFIM — the counterfactual engine we shipped — converses in natural language,
trained from scratch by us on data we collected. No transformer, no downloaded weights. Numbers
spoken in conversation come only from the certified engine. Business-visible success: a person
types a sentence, the system answers in words, and refuses honestly outside its experience.

**Phase structure (post design-review):**
- **S — Study the transformer** → `STUDY-TRANSFORMER.md` (principle, P1–P4, gaps G1–G5, requirements R1–R8) — DONE
- **P — Our core principle** → `CFIM-L-ARCH.md` v0.2: Abductive Addressing + Transport Generation — DONE (design)
- **V — Validate the principle small** (this CPU machine): build + train 2–8M params, gates L1/L2/L-SUP/L-CY/L-BIND/L-CF
- **X — 135M build** (GPU machine): frozen Phase-V design at the §6 parameter budget, large corpora

## Milestones

### S/P — Study + principle (done)
- [x] Transformer study distilled to its principle and gaps (`STUDY-TRANSFORMER.md`)
- [x] Rival core principle specified: evidence routing + invertible transport generation (`CFIM-L-ARCH.md`)

### L0 — Data + tokenizer
- [ ] Collect corpus: dialogue-rich public-domain books (Gutenberg) → `data/books/`
- [ ] Author business what-if Q&A corpus → `data/analyst_qa.txt` (labeled authored-world)
- [ ] Our own byte-level BPE tokenizer (`lang/tok.h`), vocab 8–16k, trained on corpus
- [ ] Verified: encode/decode round trip lossless on held-out text; token stats reported

### L1 — Model + exact training
- [ ] CFIM-L transport model over token embeddings (chain window K, per-coordinate g/s, softplus scale)
- [ ] Exact CoV NLL training loop (reuse Adam/cosine from trainer.h)
- [ ] Loss curve: held-out NLL falling; live sample generation every N epochs
- [ ] Self-test: gradient check vs finite differences; |det J| = Π s_j exactness check

### L2 — Conversation
- [ ] Temperature/PLL-guided decoding; terminal chat loop
- [ ] Reply quality walkthrough: greetings, questions, honest "I don't know"
- [ ] Latency measured per reply

### L3 — Honesty + invariants (the CFIM signature)
- [ ] Out-of-support context refusal (NLL floor vs corpus null) — tested with adversarial contexts
- [ ] Cycle invariant (INV-1′ analog): reply → abduce → context reconstruction drift ≤ ε
- [ ] Gates recorded in run log; L-gates green before "conversational" is claimed

### L4 — The brain speaks through the mouth
- [ ] Route numeric what-if utterances to the certified CfEngine
- [ ] Verbalize certified answers (mean/range/certificate) in natural sentences
- [ ] End-to-end demo: "what if we charged 1.8 for this segment?" → words + certified number

### L5 — Second language (optional)
- [ ] Amharic corpus; same tokenizer/architecture; code-switching test
