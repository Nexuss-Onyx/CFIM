# CFIM — Counterfactual Flow Identification & Intervention Model

**A certified causal intelligence architecture — and CFIM-L, its conversational successor that
is deliberately *not* a transformer.**

This repository contains two systems in one lineage:

1. **The Certified Causal Core (C0)** — `cfim-cpp/`: a dependency-free C++17 counterfactual
   engine, shipped and certified: 18/18 machine-checked gates + 5 adversarial controls, exact
   change-of-variables likelihood, identification theory, per-answer error certificates,
   honest refusal outside data support. Its exit code is the ship decision (`make run`).
   Normative contract: `SPECS.md` (CFIM-SPEC v2.0).

2. **CFIM-L — the conversational architecture** — specified in `Design.md` and `SPECS/`:
   a language model built on CFIM's own organs (transport mechanisms, exogenous noise, exact
   abduction, do-semantics, support refusal, certificates) with **abductive addressing +
   transport generation** as the core principle that replaces attention. The component decision
   record (`cfim-cpp/STUDY-TRANSFORMER.md`, `cfim-cpp/CFIM-L-ARCH.md` §0) drops every
   transformer-proprietary part; the design is scalable (linear in sequence length; MoE-style
   slot families; 135M-parameter path) and is trained from scratch on collected corpora —
   never downloaded.

## Repository map

```
Design.md            master architecture (L0 authority) — components, mathematics, workflow
SPECS/               formal component specifications (C0..C10): mathematics, contracts, gates
HARNESS/             one delegation prompt per component (autonomous-agent workflow)
REPORT/              conformance sign-offs (agents write; template inside)
SPECS.md             CFIM-SPEC v2.0 — the certified engine's normative contract
cfim-cpp/            the shipped certified engine (frozen; C0)
cfim-l/              CFIM-L implementation tree (built by agents, wave by wave)
data/books/          collected public-domain dialogue corpus
validation/          v1 audit experiments (the NC evidence behind v2.0)
```

## The agent workflow

One external autonomous agent per component, one component at a time, in wave order
(`Design.md` §4). Each agent receives its `HARNESS/C#-*.md` prompt; implements against its
binding `SPECS/C#-*.md`; lands gates that can fail; iterates until all gates are green; and
signs off `CONFORMANT` in `REPORT/`. The conformance runner (`cfim-l/gates/cfiml_gates`, C10)
makes the repository's exit code the decision — the same discipline that shipped the engine.

## The Law (invariants, binding on every component)

1. Nothing under the transformer architecture (no similarity addressing, no value mixing).
2. No downloaded models — corpora and tokenizers are built from collected text.
3. Every claim carries a falsification gate; exit codes decide.
4. The certified core is frozen; changes require new gates passing first.
5. Numbers in conversation originate only from the certified core.
6. Honesty is structural: out-of-support inputs are refused or declared, never bluffed.

## Roadmap

- **Architecture round (this state):** design, specifications, harnesses — complete.
- **Phase V:** validate the principle at 2–8M parameters on this corpus (training round).
- **Phase X:** frozen design at the 135M budget on GPU hardware; benchmark tables vs a
  transformer at matched parameters (NLL/param, tokens/sec, memory/token).

## Reproducing the certified core

```bash
cd cfim-cpp && make all && make selftest && make run   # exit 0 = SHIP
```

Deterministic end to end; see `cfim-cpp/README.md` for the theorem→code map.
