# SPECS/C0 — CCC: Certified Causal Core (frozen component)

**Status: IMPLEMENTED & CERTIFIED (18/18 gates, exit-code ship decision). This specification
formalizes its standing inside CFIM-L and its freeze contract.**
Authority: L1 (below `Design.md`). Normative contract of record: `SPECS.md` (CFIM-SPEC v2.0).

## 1. Scope

CCC is the *numeric reasoning organ* of the conversational system: the certified counterfactual
engine over continuous business variables, shipped in `cfim-cpp/` (C++17, dependency-free).
Inside CFIM-L it has exactly two roles: (i) the **sole source of numbers** in conversation (the
iron rule); (ii) the reference implementation of the CFIM organs (transport mechanisms, exact
likelihood, abduction, support validation, certificates) whose mathematical pattern the language
components (C2–C7) instantiate over token streams.

## 2. Responsibilities

1. Serve `CfQuery → CfAnswer` (FULL / PARTIAL / POPULATION modes) with regime field, measured
   certificate, latency; reject out-of-support evidence (E-1).
2. Hold the shipped guarantees: INV-1′/INV-2/INV-3′ invariants; T-1′–T-8′ gates; NC-1..NC-5
   adversarial controls; deterministic builds; checkpoint certificates.
3. Remain binary- and interface-stable for C9 (SERVE).

## 3. Interface contract (binding; implemented — verbatim from `cfim-cpp/include/cfim/api.h`)

```
struct CfQuery  { CfMode mode; double z, x, y; int ivar; double ival; };
struct CfAnswer { bool ok; double mean, sd, q05, q25, q50, q75, q95;
                  std::vector<double> hist; double hist_lo, hist_hi;
                  double factual_y, cert_full_err, latency_us; int n_particles;
                  bool in_support; std::string regime, message; };
CfAnswer counterfactual(const CfQuery&);
NaapModel::load(path) → model with embedded measured certificate (p95 holdout error).
```

## 4. Freeze contract

- **Frozen:** public headers `cfim/*.h` semantics; checkpoint format (`CFIMCKPT1` + `cert`);
  gate thresholds of record; `make run` exit-code semantics.
- **Change procedure:** any modification requires (a) a written amendment in this file, (b) a new
  or tightened gate passing, (c) re-run of the full suite (exit 0), (d) Architect sign-off.
- Agents **may not** edit `cfim-cpp/` to make their own gates pass. Read-only dependency.

## 5. Mathematics of record (established; referenced by language components)

- Transport mechanisms `v = g(pa) + s(pa)·u`, softplus scale ⇒ monotone, orientation-constant,
  `|det J| = Π s` exact (C3 re-instantiates this).
- Exact change-of-variables likelihood; no ELBO (C4, C8 re-instantiate).
- Abduction = exact triangular inversion (C5 re-instantiates).
- do-semantics with factual-consistency cycle INV-1′ (C6 re-instantiates).
- E-1 support validation with measured certificates (C7 re-instantiates).
- Identification theory (Thm 7.1′, Lemma 7.5′) — the reason a consistent Phase-I fit certifies
  the interventional law; the language components inherit the *pattern*, not the claim: token
  mixtures get their own honest identifiability statements (see `SPECS/C4-ROUTE.md` §7).

## 6. Objectives (achieved; verified by the freeze gate)

1. `cd cfim-cpp && make run` exits 0 with SHIP DECISION: GO (all gates + controls green).
2. Both checkpoints load and carry measured certificates (p95 error: A 0.0279, B 0.0154).
3. The serving binary answers the §10.2′ contract, including refusal of out-of-support evidence.
4. Determinism: two runs produce bit-identical gate lines.

## 7. Gates

| Gate | Verifies | Threshold | Status |
|---|---|---|---|
| G-C0-1 | full pipeline ship decision | exit 0, 18/18 PASS | green (of record) |
| G-C0-2 | checkpoint certificate integrity | `cert` present, > 0, ≤ 1 | green |
| G-C0-3 | freeze: `git diff cfim-cpp/` clean under any agent PR | no changes | enforced by C10 |

## 8. Non-goals

CCC does not process text, does not train, does not change. It computes and certifies.
