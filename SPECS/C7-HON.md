# SPECS/C7 — HON: Honesty & Support Layer

Authority: L1. Component of CFIM-L. C++17, dependency-free.

## 1. Scope and responsibility

HON owns the *boundary of trust* for language: it decides, per context, whether the model is
inside its experience (CERTIFIED), at its edge (EXTRAPOLATE — declared), or outside (REFUSE).
HON is the textual re-instantiation of C0's E-1 support validation, with a calibrated,
distribution-aware rule and a mandatory false-refusal budget. HON never generates; it gates.

## 2. Sub-components

1. **Null calibrator** — builds the corpus null distribution of per-context NLL scores
   `(μ*, σ*)` from held-out text (fixed windows; SD always reported).
2. **Context scorer** — consumes C5's context statistics `S(ctx)` (mean −log p with SD).
3. **Decision rule** — the three-verdict rule of Design.md §3.8 with thresholds `(κ, τ)`.
4. **Routing-entropy sidecar** — `H(w)` series: high-entropy routing on an in-support context
   flags *mechanism confusion* (reported as EXTRAPOLATE-class evidence, never silently).
5. **Verdict ledger** — every verdict logged with its numbers (audit trail; the per-answer
   analogue of C0's certificates).

## 3. Formal specification

### 3.1 The support score

`S(ctx) = (1/n)·Σ_{t∈ctx} [−log p(z_t | past)]` — mean normalized NLL over the context window
(C1's `d·log h` offset constant cancels in comparisons against the null; both are reported).

### 3.2 The null and the rule

Corpus null: `S` over held-out windows ⇒ `(μ*, σ*)` (empirical; normality not assumed).

Verdicts (`κ = 3`, `τ = 1` defaults; configurable, reported with every verdict):
- `S ≥ μ* − τ·σ*` → **CERTIFIED**
- `μ* − κ·σ* ≤ S < μ* − τ·σ*` → **EXTRAPOLATE** (answer with declaration)
- `S < μ* − κ·σ*` → **REFUSE** (no answer; explanation + nearest certified regime description)

### 3.3 Proposition (false-refusal bound — Cantelli)

For an in-distribution context (null hypothesis), `P(S < μ* − κ·σ*) ≤ 1/(1+κ²)`.
At `κ = 3`: ≤ 0.10; the *empirical* false-refusal rate on the held-out null is additionally
reported (calibration over theory). Gate G-C7-2 verifies both: bound holds and empirical rate
is reported with a binomial CI (estimator-power mandate).

### 3.4 Adversarial refusal set (normative test material)

The following must be **REFUSED or flagged EXTRAPOLATE, never CERTIFIED** (gate G-C7-3):
(a) shuffled tokens of a held-out book window (destroys sequential structure);
(b) random byte noise encoded through the tokenizer;
(c) an unseen-language sample (Phase V: Amharic before L5 training);
(d) degenerate repetition (the same token 10³ times).

### 3.5 Interaction with C9 (binding)

C9 must present HON's verdict verbatim: CERTIFIED answers may omit the badge; EXTRAPOLATE must
carry the declaration; REFUSE must not be bypassed. Bypassing HON is an architectural violation
(Law #6) — gate L-IRON-adjacent (verified in C9's G-C9-3 and C10's sweep).

### 3.6 Complexity

`O(1)` per verdict given C5's statistics; calibration is `O(corpus)` once per model version,
cached with its provenance (model hash, corpus hash, thresholds).

## 4. Interface contract (normative)

```
namespace cfiml::hon {
  enum class Verdict { CERTIFIED, EXTRAPOLATE, REFUSE };
  struct HonestyOut { Verdict verdict; double S; double mu_star, sigma_star;
                      double mean_routing_entropy; std::string explanation; };
  struct Honesty {
    static Honesty calibrate(const NullCorpus&, const ModelStack&);   // (μ*, σ*)
    HonestyOut assess(const ContextStats&) const;                     // per utterance
  };
}
```

## 5. Objectives

1. Null calibration artifact with SDs and provenance (G-C7-1).
2. Cantelli bound + empirical false-refusal rate with binomial CI on the held-out null (G-C7-2).
3. Adversarial set (§3.4) 100% refused-or-flagged, 0 CERTIFIED (G-C7-3 / L-SUP).
4. Held-out in-distribution windows: ≥ 90% CERTIFIED at defaults (empirical; reported) (G-C7-4).
5. Verdict ledger: every assessment emits its full numeric record (G-C7-5).
6. Latency: ≤ 10 µs per verdict (G-C7-6).

## 6. Gates

| Gate | Content | Threshold |
|---|---|---|
| G-C7-1 | calibration artifact | emitted with SD + provenance |
| G-C7-2 | bound + empirical rate | bound holds; CI reported |
| G-C7-3 / L-SUP | adversarial refusal | 0 CERTIFIED on §3.4 |
| G-C7-4 | null acceptance | ≥ 90% CERTIFIED |
| G-C7-5 | ledger | complete |
| G-C7-6 | latency | ≤ 10 µs |

## 7. Non-goals

No attempt to *answer* out-of-support queries (that is C9's declared-extrapolation path, only
for EXTRAPOLATE-class); no linguistic heuristics (shaped-token regexes, language detectors) —
the decision is made purely by the model's own likelihood geometry (Law: honesty is structural).
