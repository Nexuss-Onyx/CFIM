# SPEC — COMP-08 SERVE: Conversation Substrate & Certified-Engine Integration

**Document class:** normative formal specification (independent) — the mouth
**Architecture reference:** Design.md §3.4 (ATN-9), §6; Law L5, L7; engine contract:
`cfim-cpp/include/cfim/api.h` (read-only)
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/serve.h`, `cfim-l/src/serve*.cpp`,
`cfim-l/server/`, `cfim-l/gates/`
**Upstream:** COMP-01..07 (model, CERT verdicts, CFE replay), COMP-02 TOK (turn framing)

---

## 1. Scope and responsibility

SERVE owns the conversational runtime: sessions (per-dialogue memory state), the turn loop
(user utterance → model conditioning → generated reply), the token decoder (Mahalanobis
nearest-codebook with optional top-k rerank), streaming emission, latency budgets, the HTTP
surface (extending the shipped server's contract style — **new binary, no edits inside
`cfim-cpp/`**, Law L5), session persistence, and the **iron-rule enforcement** between the
language layer and the frozen certified engine.

**Responsible for:** decode policy, session state lifecycle, latency measurement, iron-rule
checking (numeric provenance), refusal wording. **Not responsible for:** densities, verdicts
(CERT supplies them), interventions (CFE supplies replay), engine math (frozen).

## 2. Definitions

- **Session.** A dialogue = alternating turns framed `<user> … <eos> <agent> … <eos>` (TOK
  R-T-5). Session state = the STACK generation state (S_t) after the last token + CERT
  calibration reference + the session's engine-output ledger L_E.
- **Turn loop.** (1) encode user utterance, push tokens (updates state; per ATN the model
  conditions on the full dialogue history through its memory); (2) request CERT verdict on
  the context; (3a) if OUT-OF-SUPPORT → refusal wording, no generation of confident content;
  (3b) else generate to `<eos>` or horizon H_max at temperature τ; (4) iron-rule check
  (§2.1) before emission; (5) emit, update ledger.
- **Decoder (ATN-9).** Given the sampled (c, g_c, s_c, z): token = argmin_v
  ‖(E[v] − g_c) ⊘ s_c‖₂; optional rerank: among the k nearest, choose argmax_v
  log Σ_j p_j N(E[v]; g_j, s_j) (k default 8; both modes shipped; mode persisted).
- **Latency budget.** p50 ≤ 40 ms and p95 ≤ 150 ms per turn of ≤ 64 generated tokens at C_V
  scale on one CPU core (measured on the reference machine; reported honestly with hardware
  note — the budget scales with the parameter count per Design §3.7).

**2.1 Iron rule (numeric provenance).** Every numeral (regex `\d+(\.\d+)?` and spelled
small integers zero..twelve) appearing in an emitted reply must be (a) present in the
session's engine-output ledger L_E (values returned by the certified engine this session or
the declared constants of the dialogue template), or (b) part of a whitelisted non-claim
class (dates, ids). Violation ⇒ the turn is blocked and regenerated with numerals stripped —
never emitted. The engine is queried through the frozen `api.h` contract only (Law L5/L7).

**2.2 Refusal wording.** OUT-OF-SUPPORT ⇒ the reply template declares limited experience
(no fabricated confidence); the wording is a normative template with the CERT evidence
attached (score vs floor), so the refusal is itself auditable.

## 3. Mathematical foundations

**Theorem V1 (decoder optimality within the chosen mechanism).** For a single Gaussian
component (g_c, s_c), the Mahalanobis nearest codebook row v* = argmin_v Σ_k (E[v]_k − g_k)²/s_k²
maximizes the component likelihood N(E[v]; g_c, s_c) over v ∈ V.
*Proof.* −log N is that quadratic plus constants. ∎ (Pooled-mixture optimality is what the
optional rerank approximates exactly for the top-k candidate set.)

**Theorem V2 (latency is linear).** Per generated token the cost is O(L·(W+F·m)) mechanism
evaluations + O(V·d) decode (Thm S3 + V1) — independent of dialogue length; hence the p95
budget is a function of (config, hardware) only, measured by gate.
*Proof.* Sufficient-statistic state (S3) + linear scan over the codebook. ∎

**Theorem V3 (iron-rule decidability).** The numeral-provenance check is decidable in
O(len(reply)) with the ledger and whitelist as finite sets; a blocked turn cannot emit an
uncertified numeral. *Proof.* Regular-expression extraction over a finite alphabet; set
membership. ∎

**V4 (session-state sufficiency).** Persisting (S_t, L_E, session id) is sufficient to resume
a dialogue with identical continuations (determinism). *Proof.* S_t is a sufficient statistic
(S3); the decoder is deterministic given (c, z) and the RNG state is persisted. ∎

## 4. Normative requirements (SHALL)

- R-V-1: the conversation server is a **new** binary under `cfim-l/server/` linking the
  engine's headers read-only (Law L5); ports and routes follow the shipped server's contract
  style (`/chat`, `/health`).
- R-V-2: iron rule enforced on every turn, including counterfactual continuations relayed
  from CFE (numeric outputs of replayed counterfactuals are *model text*, not engine numbers
  — they must be stripped or declared non-certified; the whitelist does not cover them).
- R-V-3: refusal wording emitted iff CERT verdict is OUT-OF-SUPPORT (auditable chain).
- R-V-4: sessions persist/resume bit-exactly (V4).
- R-V-5: decode mode (nearest / top-k rerank), τ, H_max persisted per session.
- R-V-6: latency measured with monotonic clocks; p50/p95 reported per gate run.
- R-V-7: **this round uses a stub model** implementing the STACK interface with a fixed
  deterministic response table (architecture round, Law L8) — all SERVE gates run against the
  stub; the real model is dropped in at Phase V with zero SERVE changes.

## 5. Sub-components

1. `session` — state lifecycle, persistence, RNG state
2. `turn` — the turn loop with CERT/iron-rule integration
3. `decode` — V1 decoder + top-k rerank
4. `iron` — numeral extraction, ledger, whitelist, blocking
5. `http` — the `/chat`, `/health` server (contract style of the shipped engine)
6. `latency` — measurement harness

## 6. Interfaces (binding)

```cpp
namespace cfiml::serve {
  struct Session { std::string id; stack::Model* model; cert::Calib calib;
                   std::map<std::string,double> ledger; /* engine outputs this session */
                   void save(const std::string&) const; static Session load(const std::string&); };
  struct Reply { std::string text; bool refused; cert::Verdict verdict;
                 double p50_ms, p95_ms; int tokens_generated; };
  Reply turn(Session& s, const std::string& user_utterance);
  // engine bridge (frozen contract, read-only):
  //   cfim::CfQuery -> cfim::CfAnswer via cfim-cpp/include/cfim/api.h; numeric fields
  //   of CfAnswer are inserted into s.ledger with provenance before any wording.
}
```

## 7. Conformance gates (all against the stub model, R-V-7)

| Gate | Check | Pass condition |
|---|---|---|
| G-V-1 | iron rule | 200 adversarial replies with injected numerals: 100% blocked/regenerated; zero uncetified numerals emitted (V3) |
| G-V-2 | refusal chain | OUT-OF-SUPPORT stub contexts → refusal wording with verdict evidence, 100% |
| G-V-3 | latency | stub at C_V config: p50 ≤ 40 ms, p95 ≤ 150 ms per ≤64-token turn (single core) |
| G-V-4 | session resume | save/load mid-dialogue → identical continuation tokens (V4) |
| G-V-5 | E2E smoke | greeting→reply; question→answer; out-of-support→refusal; engine numeric relay→certified number in reply with ledger entry |
| G-V-6 | decode correctness | V1: nearest row = argmax component likelihood on 10⁴ synthetic (g, s) cases; rerank mode = exact argmax over the top-k set |

## 8. Plain objectives

1. A working `/chat` server binary with sessions, decode, refusal, iron rule — all 6 gates
   green, exit 0 — demonstrable end-to-end with the stub model.
2. Latency evidence table (p50/p95) on the reference machine.
3. Engine integration proven: a certified number flows from the frozen engine's API into a
   reply with provenance intact (G-V-5).
4. Zero modifications inside `cfim-cpp/` (audited by the harness reviewer).

## 9. Non-goals

Model training or quality (Phase V); CERT verdict logic (COMP-07); HTTP performance beyond
the stated budgets; multi-user concurrency (single-session correctness first; concurrency
is a Phase-X requirement with its own gates).
