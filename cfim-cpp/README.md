# CFIM — Counterfactual Flow Identification & Intervention Model

**A C++17, dependency-free implementation of CFIM-SPEC v2.0 (`../SPECS.md`): every theorem
implemented, every gate machine-checked on the trained model, shipped as a live decision engine.**

In one sentence: *the system learns the causal machinery of a business from observation data,
and then answers — in microseconds, with a measured error certificate — "what would have
happened to this exact segment if we had acted differently?", while refusing to bluff when
asked outside its experience.*

---

## Quick start

```bash
make all            # builds cfim_selftest, cfim_run, cfim_server
make selftest       # 22/22 numerical kernel checks (exit ≠ 0 on any failure)
make run            # full pipeline: train both scenarios → 13 gates + 5 adversarial
                    # controls → results.json / REPORT.html / checkpoints/
                    # process exit code 0 = SHIP  (~4 min, single-threaded, deterministic)
make server         # live decision engine on http://localhost:8080 (checkpoint A)
                    # scenario B:  make server ARGS="8080 checkpoints/model_scmB.txt"
```

No external libraries. No network at build or serve time. One compiler, one binary per concern.

## What "GO" means

`cfim_run` trains the model from raw observational data, then evaluates the spec's full gate
suite **on the trained model, against ground truth**. The process exit code *is* the ship
decision (§9.2′): 0 only if every gate is green on both scenarios and every v1 failure mode
reproduces and is caught by the v2 machinery.

| Gate | What it certifies | Final result (A / B) |
|---|---|---|
| T-1′ | INV-1′ factual consistency (cycle), INV-2 composition, INV-3/3′ cuts | cycle 0, drift 0, cut 0 — **PASS** |
| T-2′ | non-degeneracy + orientation-constant monotone mechanisms | min ∂f/∂u 0.597 / 0.201, \|det J\| 0.47 / 0.16 — **PASS** |
| T-3′ | abduction accuracy vs analytic posteriors (exact 1-D W₁) | mean 0.0165 / 0.0112 ≤ 0.05, p99.5 reported — **PASS** |
| T-5 | counterfactual holdout vs ground truth (moments + MMD vs null) | mean\|err\| 0.0094 / 0.0056 ≤ 0.01 — **PASS** |
| T-6′ | phase-II convergence monitor (Thm 8.3, floor stability + alignment) | J1 drift 0.00075 / 0.00070, corrective steps 0/25 — **PASS** |
| T-7′ | amortized vs certified-compiled agreement (metrology-corrected) | model-vs-truth 0.0103 / 0.0054 ≤ 0.02 — **PASS** |
| T-8′ | identification witness: class cannot express the adversarial pair | law gap 0.0032, cf divergence 0.749 — **PASS** |
| NC-1..NC-5 | v1 failure modes must reproduce and be caught | all **PASS** (see `REPORT.html`) |

Held-out NLL vs the true data-generating process: gap **0.00038 / 0.00043** nats — the model
is statistically indistinguishable from the truth it was inferred from.

Serving latency: full-evidence counterfactual **2.8 µs**; partial-evidence ~0.6–0.8 ms;
population query ~1.1–1.3 ms; certified-compiled comparator ~0.5 ms.

## Theorem → code map

| Spec item (SPECS.md v2.0) | Where it lives | Verified by |
|---|---|---|
| **Def 2.1/2.2′** SCM + twin-network counterfactual semantics | `include/cfim/scm.h` (ground-truth SCMs, exact AAP counterfactuals) | T-5, T-8′ |
| **Axiom A1 consistency → INV-1′** factual-consistent intervention cycle | `include/cfim/trainer.h` (λ₃ cycle loss), `model.h` (exact inverse) | T-1′ |
| **Thm 3.1′** soundness of abduction–action–prediction; level-set posterior | `scm.h` (exact quadrature posterior), `model.h` (analytic triangular inverse) | T-3′, T-5 |
| **§4.1′/4.2′** amortized CFI problem + counterfactual risk | `include/cfim/api.h` (CfQuery/CfAnswer contract) | T-5, T-7′ |
| **§5.1′ NAAP architecture** (transport mechanisms g+s·u) | `include/cfim/model.h` (Mechanism, [p, p²] feature nets, softplus scale) | T-2′ |
| **§5.3 INV-2/3/3′/4** composition, cut, positivity | `model.h` + `metrics.h` (HSIC) | T-1′ |
| **§5.4′ non-degeneracy** (s ≥ c, det J, orientation) | `model.h` (analytic Jacobians) | T-2′ |
| **§6.1′ Phase I** exact change-of-variables likelihood, no ELBO | `include/cfim/trainer.h` (CoV-NLL, Adam, cosine decay) | held-out NLL gap 0.0004 |
| **Thm 6.1′** ELBO identity / amortization gap interpretation | `cfim_run.cpp` NC-4 (noiseless-ELBO degeneracy demonstrated) | NC-4 |
| **§6.2′ Phase II** MMD alignment + λ₃ cycle; §6.3′ regime-based existence | `trainer.h` (significance-guarded MMD: split-half null, fires iff model-MMD > 2×null) | T-6′ |
| **Lemma 7.5′** monotone transport / gauge invariance | `analytic.h` (conditional-quantile machinery) | T-7′ |
| **Thm 7.1′ + Cor 7.2′** identification; counterfactual recursion Φₐ | `include/cfim/analytic.h` (CompiledRecursion, k=3000) + `scm.h` (exact full-evidence CFs) | T-7′, T-8′ |
| **Thm 7.4′** identification frontier (E-4 regimes) | `cfim_run.cpp` (regime field, E-4a envelope in api.h) | T-8′ |
| **Thm 8.1′** two-term risk decomposition | `cfim_run.cpp` NC-1 (risk vs one-term bound, tight two-term) | NC-1 |
| **Thm 8.2′** finite-sample guarantee (corrected PAC) | `cfim_run.cpp` NC-2/NC-3 (v1 formula counterexample; corrected coverage 1.000) | NC-2, NC-3 |
| **Thm 8.3** phase-II convergence; PL envelope monitor | `trainer.h` (smoothed-J2 PL fit + floor-stability branch) | T-6′ |
| **§9.3′ estimator power mandates** (exact 1-D W₁, MMD nulls, reported SDs) | `include/cfim/metrics.h` | all gates |
| **§10.1′/10.2′** data + serving contract | `include/cfim/api.h` (E-1 support validation, three query modes, regime field, measured certificate) + `src/cfim_server.cpp` | live demo |
| **§10.3 monitoring** | `trainer.h` (J1/J2 monitor, MMD drift vs null) | T-6′ |
| **§12 normative suite** | `src/cfim_run.cpp` — gates + negative controls, exit code = ship decision | `make run` |

Numerical kernels (RNG, MLP with analytic gradients, W₁/MMD²/HSIC, Φ⁻¹) are verified
independently by `cfim_selftest` (22/22, ASan/UBSan clean).

## Repository layout

```
SPECS.md                     the normative contract (v2.0)
cfim-cpp/
  include/cfim/
    rng.h mlp.h metrics.h    verified numerical kernels
    scm.h                    ground-truth SCMs + exact counterfactuals (the oracle)
    model.h                  NAAP transport model + analytic inversion + checkpoint I/O
    analytic.h               certified compiled comparator (Thm 7.1′ recursion)
    trainer.h                Phase I (CoV-NLL) + Phase II (guarded MMD) + monitors
    api.h                    serving contract: three query modes, E-1 validation, certificate
    report.h                 SVG charts, results.json, business REPORT.html
  src/
    cfim_selftest.cpp        kernel self-test (22 checks)
    cfim_run.cpp             the certification pipeline (gates + controls, exit code = decision)
    cfim_server.cpp          dependency-free HTTP server (the shipped product)
    cfim_page.cpp            the interactive demo page (embedded, zero external assets)
  bin/ checkpoints/          built binaries + certified models (with measured error bound)
  REPORT.html results.json   the run's evidence, generated by C++ from live results
```

## The business surface (start here if you don't read code)

Open `REPORT.html` — written for a non-technical reader, generated from the live run — or run
`make server` and ask questions in the browser:

- **"This segment bought at price 0.75 in a soft market (0.4) and generated 1.1. Would price
  1.8 have lifted revenue?"** → *2.44 (certified: 95% of such answers are within 0.028 of the
  truth)*, in ~3 µs.
- **"What if the market crashes to −1.2?"** → the segment-specific answer, not the market average.
- **"Price 2.9 in a boom town we've never seen."** → the engine **says it is extrapolating**:
  numbers shown as an honest range, flagged, no fake confidence.

## Reproducibility

Deterministic end to end: fixed seeds (20261201/7001 scenario A, 55501111/8101 B), fixed
monitor batches, platform-independent RNG. Two runs on the same compiler produce bit-identical
gates. Scenario A: homoscedastic additive-noise SCM; scenario B: heteroscedastic transport SCM
(the harder, non-ANM regime).
