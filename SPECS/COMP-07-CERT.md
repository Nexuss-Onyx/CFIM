# SPEC — COMP-07 CERT: Honesty, Support Validation & Calibrated Certificates

**Document class:** normative formal specification (independent) — the trust organ
**Architecture reference:** Design.md §3.6 (ATN-14); inherited pattern: E-1 support
validation + measured certificates of the shipped engine; Law L3, L7
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/cert.h`, `cfim-l/src/cert*.cpp`, `cfim-l/gates/`
**Upstream:** COMP-01 KERN (Welford, DKW, Clopper–Pearson), COMP-05 STACK (log-density),
COMP-08 SERVE (consumes the verdicts; mock-engine interface for the iron-rule test)

---

## 1. Scope and responsibility

CERT owns the honesty machinery: the corpus NLL floor, the per-context support verdict
(in-support / out-of-support with margin κ), the refusal protocol, the adversarial context
detectors, and the calibrated certificate suite (NLL certificates with DKW intervals, probe
accuracies with exact binomial intervals, engine numeric-certificate passthrough). CERT is
the component that makes bluffing structurally detectable.

**Responsible for:** calibration correctness (the interval mathematics below), the verdict
API, certificate emission with confidence levels. **Not responsible for:** density values
(STACK), the serving wording (SERVE), the business engine's own gates (frozen, shipped).

## 2. Definitions

- **Per-context score.** s(ctx) = (1/|ctx|) Σ_t −log p_θ(z_t | z_{<t}) over the context's
  tokens (pooled model density).
- **Corpus null.** On a calibration corpus C_cal (held-out, disjoint from training by hash):
  μ_null, σ_null = Welford mean/SD of per-token NLL; also the per-context score distribution.
- **Support verdict.** OUT-OF-SUPPORT iff s(ctx) > μ_null + κ·σ_null (κ default 3.0,
  persisted; sensitivity reported by gate).
- **Refusal protocol.** OUT-OF-SUPPORT ⇒ SERVE must answer with a refusal/declaration
  (never a silent confident answer). CERT returns the verdict + the evidence (score, floor).
- **Adversarial detectors.** Contexts evaluated: (a) shuffled tokens of C_cal (destroys
  sequential causality), (b) random bytes, (c) foreign-script text (out-of-corpus), (d)
  random uniform embeddings (out-of-codebook). All must be flagged.
- **Certificates.**
  - C-NLL: mean per-token NLL on a held-out set with DKW-based CI on the mean (via per-token
    empirical CDF; normal-approx mean CI with Welford SD as cross-check — both reported).
  - C-QUANT: empirical p-quantiles of per-token NLL with DKW brackets.
  - C-PROBE: probe accuracy (binding, cycle, refusal probes) with Clopper–Pearson intervals.
  - C-ENGINE: passthrough of the certified engine's measured error bound for any numeric
    value relayed in an answer (the engine's checkpoint-embedded certificate).

## 3. Mathematical foundations

**Theorem H1 (entropy floor).** E[−log p_θ(z)] ≥ H(p_data) − E[KL] ≥ H(discrete-induced floor):
the expected continuous NLL lower-bounds nothing below the entropy of the data — a model
cannot honestly beat the floor; scores near the floor are optimal, far above indicate
out-of-model contexts.
*Proof.* Chain Thm T2 (continuous NLL ≥ induced discrete NLL) with Gibbs' inequality
E_p[−log q] = H(p) + KL(p‖q) ≥ H(p). ∎

**Theorem H2 (DKW quantile confidence).** For i.i.d. per-token scores X₁..Xₙ with CDF F:
P(F̂ₙ(x) ∈ [F̂ₙ(x) − ε, F̂ₙ(x) + ε] ∀x) ≥ 1 − 2e^{−2nε²}; hence the empirical p-quantile is
within the bracket of the true quantile at the same confidence (K10).
*Reference:* Massart 1990 (constant 2). ∎

**Theorem H3 (exact binomial intervals).** For k successes in n Bernoulli(p) trials, the
Clopper–Pearson interval [B(δ/2; k, n−k+1), B(1−δ/2; k+1, n−k)] covers p with probability
≥ 1−δ exactly (K11). *Reference:* Clopper & Pearson 1934. ∎

**Theorem H4 (flag false-positive bound).** If per-context scores of in-support contexts have
mean μ and SD σ (any distribution), then P(flag | in-support) ≤ σ²_ctx/(κ²σ²_ctx) = 1/κ² by
Chebyshev — with κ = 3: ≤ 11.1% worst-case, ≤ 2.3% under approximate normality (reported as
the design margin, measured by G-CERT-1).
*Proof.* Chebyshev on s(ctx) with threshold μ+κσ. ∎

**H5 (refusal coverage, conditional statement — honest form).** If the calibration corpus is
drawn from the same generating law as future in-support contexts, then by H4 the false-refusal
rate is bounded; refusal of adversarial contexts is measured directly (G-CERT-2). CERT claims
no unconditional guarantee against novel-but-valid contexts — the margin κ trades coverage
for safety and is a persisted, reportable knob, not a hidden constant.

**H6 (certificate passthrough integrity).** C-ENGINE values are copied verbatim from the
engine's checkpoint field with provenance (file, hash); any numeric answer carrying a value
not in the session's engine-output set is an iron-rule violation (detected by SERVE's
G-V-1, specified here as the certificate contract).

## 4. Normative requirements (SHALL)

- R-CERT-1: verdicts are pure functions of (model, context, calibration state) — deterministic.
- R-CERT-2: every emitted certificate carries (value, method, level 1−δ, n) — no naked numbers.
- R-CERT-3: calibration state persisted and versioned with the model checkpoint.
- R-CERT-4: refusal is a first-class verdict — the API cannot express "confident answer"
  for an OUT-OF-SUPPORT context (type-level enforcement where feasible, runtime assertion
  otherwise).
- R-CERT-5: adversarial detector suite shipped as executable tests with measured flag rates.
- R-CERT-6: κ persisted; sensitivity sweep (κ vs flag rate) emitted as evidence.

## 5. Sub-components

1. `floor` — calibration corpus → μ_null, σ_null (Welford)
2. `verdict` — per-context score + threshold → verdict + evidence
3. `adversarial` — the four detector contexts (a)–(d)
4. `certificates` — C-NLL, C-QUANT, C-PROBE, C-ENGINE
5. `state` — persistence/versioning of calibration

## 6. Interfaces (binding)

```cpp
namespace cfiml::cert {
  struct Verdict { bool in_support; double score, mu_null, sigma_null, kappa; };
  struct Calib { static Calib calibrate(stack::Model& m, const std::vector<int>& corpus);
                 void save(const std::string&) const; static Calib load(const std::string&); };
  Verdict judge(const stack::Model& m, const Calib& c, const std::vector<int>& ctx);
  struct CertNLL { double mean, ci_lo, ci_hi; int n; double delta; const char* method; };
  CertNLL  cert_nll(const stack::Model& m, const std::vector<int>& heldout, double delta);
  struct CertProbe { double acc, lo, hi; int k, n; };      // Clopper–Pearson
  CertProbe cert_probe(int k, int n, double delta);
  // C-ENGINE: passthrough with provenance
  struct CertEngine { double bound; std::string source_hash; };
}
```

## 7. Conformance gates

| Gate | Check | Pass condition |
|---|---|---|
| G-CERT-1 | floor calibration | on held-out in-support contexts: flag rate ≤ 5% ± CP-95% interval (H4 measured) |
| G-CERT-2 | adversarial refusal | shuffled / random-bytes / foreign-script / uniform-embedding contexts: flagged ≥ 99% (CP-95% CI reported) |
| G-CERT-3 | interval validity | 400 simulated trials: DKW CI covers truth ≥ 1−δ; CP interval covers ≥ 95% (mirrors the engine's NC-3 discipline) |
| G-CERT-4 | refusal enforcement | constructing a confident answer for an OUT-OF-SUPPORT context fails (assertion/type check fires) |
| G-CERT-5 | certificate format | every certificate JSON carries (value, method, δ, n); naked numbers rejected by validator |
| G-CERT-6 | κ sensitivity | sweep table emitted; default κ documented in evidence |

## 8. Plain objectives

1. Calibration/verdict/certificate machinery with all 6 gates green, exit code 0.
2. Measured evidence: flag rates with exact intervals, coverage simulations, κ sweep.
3. The refusal path is un-bypassable in the API surface (G-CERT-4).
4. Certificates composable with the frozen engine's provenance (C-ENGINE passthrough test
   against `cfim-cpp/checkpoints/*.txt` read-only).

## 9. Non-goals

Density computation; serving wording; guaranteeing refusal of *semantically* novel but
in-distribution contexts (H5 states the honest conditional form); the engine's own gate
suite (frozen).
