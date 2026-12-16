# CFIM-SPEC v1.0 — Line-by-Line Rigorous Validation Report

**Scope:** full audit of `uploads/SPECS.md` (CFIM-SPEC v1.0), component by component, claim by claim.
**Method:** every mathematical statement was (a) re-derived from first principles, (b) where falsifiable, subjected to a decisive mechanical counterexample attempt, and (c) where true, verified numerically with Monte-Carlo / quadrature error budgets. 13 experiment groups (E1–E13), 82 recorded measurements — see `validation/RESULTS.md`; code in `validation/run_experiments*.py`, `validation/val_lib.py`. All seeds fixed; all comparisons reported with their own standard errors.

**Verdict codes:** ✅ VERIFIED · ⚠️ IMPRECISE (substance right, statement/proof defective) · ❌ FALSE (counterexample exists) · 🔴 GAP (missing necessary component).

---

## 1. Executive summary

The v1.0 specification is **partially sound**. Its semantic core is correct and its convergence theorem is exactly right, but **six binding mathematical statements are false as written**, the identification theory mislocates the non-identifiability frontier, and the validation record covers only 1 of the 9 theorems. The failures are not cosmetic: three of them (risk definition, the one-term risk bound, the PAC bound) are load-bearing for the acceptance gates in §9, and the architecture/theory mismatch (C2 vs §7) undermines the central guarantee of the whole document.

| Category | Count | Items |
|---|---|---|
| ✅ Verified | 14 | Thm 3.1 (statement), Thm 6.1 identity, Thm 8.3, axioms A1–A3, CoV likelihood, gauge invariance, root-shift inertness, Appendix A numbers |
| ⚠️ Imprecise | 9 | Def 2.2 formula, Thm 3.1 proof tool, Thm 7.1 (3 defects), Cor 7.2, Thm 8.2 constants, T-4 target, INV-3, §6.3 policy |
| ❌ False | 7 | Def 4.2, Prop 4.3, Thm 8.1, Thm 8.2 (formula), Lemma 8.4, Remark 7.3, Thm 7.1 base case |
| 🔴 Gap | 9 | graph input G, mechanism-class restriction, m=d, support/extrapolation, estimator power, J\* monitor, π_θ vs π\*, INV-1' , validation coverage |

**The single most consequential finding** (E4): with a known graph and scalar noise entering each mechanism monotonically, counterfactuals are identified from the observational law alone — *including the linear-Gaussian case v1 declares non-identifiable* — while v1's unrestricted architecture class (C2) is strictly *non-identified* even given all interventional data. v1's §7 has the frontier backwards in both directions. The upgrade fixes this and thereby makes the "counterfactual intelligence" goal more attainable than v1 claimed.

---

## 2. Line-by-line audit

### §Abstract
| Item | Verdict | Evidence |
|---|---|---|
| "Every theorem below has been mechanically validated" | ❌ overclaim | The validation record (Appendix A) covers **only** Thm 3.1's semantics. Thms 6.1, 7.1, 8.1, 8.2, 8.3, Lemma 8.4, Prop 4.3 had **no** numerical record. Two of them (8.1, 8.2) are actually false — a validation suite would have caught this. |
| MC numbers (mean 2.99953, var 1.00041; posterior mean −0.00047, var 1.00041) | ✅ replicated | E1: mean 3.00058 (err 0.00058, SE 0.00050), var 1.00037; posterior 0.00058/1.00037. All within ~1.2 SE of the claimed values. |
| "consistency axiom held with error 0.0" | ⚠️ true but weak | A1 holds by construction (intervened variable set exogenously); the deeper consistency test (factual-consistent intervention, INV-1') is absent — see E11. |

### §2 Notation, Definitions, Axioms
| Item | Verdict | Notes |
|---|---|---|
| Def 2.1 (SCM) | ✅ | Standard; unique induced joint under Markovianity, correct. |
| **Def 2.2 formula** $P(V_a\mid X=x)\triangleq P^{\mathcal M_a}(V\mid X=x)$ | ❌ **FALSE** | As literally written it conditions on the *post-intervention* value of the evidence inside the mutilated model. E2 (nonlinear ANM, partial evidence, evidence downstream of intervention): correct twin-network answer E[X_cf]=0.693, Var=0.503; literal-formula answer E=0.823, Var=0.548; **W₁ = 0.526** between the two semantics — far beyond quadrature error. The parenthetical "(world-sharing)" states the right intent; the formula must condition on $\{u: X^{\mathcal M}(u)=x\}$ and push through $\mathcal M_a$. |
| (A1) Consistency | ✅ | Pathwise, standard. |
| (A2) Composition | ✅ | True for Markovian SCMs (restriction to non-descendants is stronger than needed but sound). |
| (A3) Effectiveness | ✅ | By construction of mutilation. |

### §3 Semantics (AAP)
| Item | Verdict | Notes |
|---|---|---|
| Procedure (AAP) 3 steps | ✅ | E2: AAP = twin-network semantics = factual-recursion identity to 8.9e−16. |
| Thm 3.1 statement | ✅ | AAP computes the (intended) counterfactual exactly. |
| Thm 3.1 proof: "regular conditional exists **by Markovianity**" | ⚠️ | Existence of r.c.p.'s follows from standard-Borel/Polish assumptions, not Markovianity. Markovianity is irrelevant to existence. |
| Thm 3.1 proof: "Bayes … change of variables … $|J|^{-1}$" | ⚠️ | The correct tool is the **coarea formula** (the level-set density $P_U(u)/\lvert J_X(u)\rvert$ w.r.t. Hausdorff measure, with $\lvert J_X\rvert=\sqrt{\det(DX\,DX^\top)}$). The displayed formula is nonetheless the correct one — imprecise attribution, right constant. |
| "Validated numerically" (§3) | ⚠️ | Appendix A's test is evidence-independent (with X-only evidence, $U_2$ keeps its prior, so the query never exercises abduction through evidence). E1's strengthened version (evidence on X **and** Y → point counterfactual 4.100000, pathwise error 0) passes exactly. |

### §4 Problem statement
| Item | Verdict | Notes |
|---|---|---|
| Def 4.1 (CFI problem) | ⚠️ | No mention of the **causal graph G** — the object on which the whole architecture (C2 "composed per G") and theory (§7 "topological order") depends. It is neither an input nor a learned output anywhere. 🔴 GAP carried into §10. |
| Admissibility: $F_\psi(x,u,a)$ takes $x$ | ⚠️ | Legitimate (non-descendants copy factual values under world-sharing), but creates a shortcut-learning risk: a simulator that ignores $u$ and copies $x$ satisfies INV-1 trivially. Must be paired with INV-1' (E11). |
| **Def 4.2 (risk, $u\sim\pi^\star$)** | ❌ **FALSE** | The inner expectation draws $u$ from the *true* posterior, so the risk **cannot see $q_\phi$ at all** — the very object the spec exists to certify. E3 Case 2: $q_\phi$ shifted by 0.3, $F_\psi=F^\star$ ⇒ risk ≡ 0 while $W_1(q_\phi,\pi^\star)=0.3$. |
| **Prop 4.3 ("iff")** | ❌ **FALSE** | Because of Def 4.2, risk 0 does not require $q_\phi=\pi^\star$ (E3 Case 2), and conversely risk > 0 with $q_\phi=\pi^\star$ when $F_\psi\neq F^\star$ (E3 Case 1). Also "pushforward is injective" conflates injectivity of $F$ (monotone ⇒ true) with injectivity of the pushforward map on measures (false in general). |
| "ℓ a divergence (default: squared loss)" vs (H1) bounded/Lipschitz | ⚠️ | Squared loss is neither bounded nor Lipschitz on unbounded $\mathcal X$; §8's assumptions silently restrict to compact $\mathcal X$. Must be stated. |

### §5 Architecture (NAAP)
| Item | Verdict | Notes |
|---|---|---|
| C1 conditional flow for abduction | ⚠️ | With $m=d$ and invertible mechanisms, the full-evidence posterior $\pi^\star(\cdot\mid x)$ is a **point mass** on the level set — a deterministic inverter is the correct target; a flow is needed only for partial evidence. v1 doesn't distinguish. |
| **C2 "SHOULD be monotone in $u_i$"** | 🔴 **CRITICAL GAP** | Monotonicity must be **SHALL + scalar noise ($m=d$) + orientation independent of parents** in the point-identified regime. E4(c): two models agreeing on the observational law **and every interventional law** disagree on counterfactuals by **0.749** when the noise interface is parent-dependent (non-monotone). v1's architecture class is strictly non-identified while citing an ANM-only theorem. |
| C3 learned exogenous prior $\pi_\omega$ | ⚠️ | E4(a): the counterfactual map $h_{pa'}\circ h_{pa}^{-1}=Q_{v\mid pa'}\circ Q_{v\mid pa}^{-1}$ is **invariant to the base measure** (gauge freedom). A learned prior flow is unnecessary parameters; fixing $\pi_\omega=\mathcal N(0,I)$ loses nothing. |
| C4 aggregation, K ≥ 256 | ⚠️ | K=256 for *certification* is statistically under-powered (E10); fine for training gradients. |
| IF-1 … IF-4 | ✅ | Sound contracts; IF-1's $\det J>10^{-8}$ fine. |
| **INV-1** `intervene(x, abduct(x), id_a) = x` | ❌ **vacuous** | E11: under the copy construction (non-descendants copied — the sanctioned implementation per A3), the identity intervention copies **every** coordinate, so the test returns 0.0 for *any* $u$ and *any* (even broken) simulator. It cannot fail. Strengthened INV-1' (factual-consistent intervention) detects simulator error linearly (δ=0.01 → 0.0012; δ=0.5 → 0.060) while INV-1 stays at 0.0. |
| INV-2 composition | ✅ | Sound. |
| INV-3 (HSIC cut) | ⚠️ | Trivially satisfied by any hard cut (intervened node is constant ⇒ independence vacuous; E12: HSIC = −7e−21). Valuable only as a regression guard against soft/leaky interventions (leak detected: HSIC 0.049). Missing the non-trivial companion: independence of the intervened node from $u$. |
| INV-4 positivity | ✅ | Sound and needed. |
| §5.4 non-degeneracy | ⚠️ | (i)–(iii) correct in substance; (iii) should be phrased via the coarea rank condition; missing: **orientation consistency** of $\partial f/\partial u$ across parents (the actual failure mode of E4c), and the level-domain caveat (manipulating noise couplings on the *value* axis is not measure-preserving for non-uniform bases — a real implementation trap discovered during this audit). |

### §6 Training protocol
| Item | Verdict | Notes |
|---|---|---|
| $\mathcal J_1$: "the integral is intractable in general" | ⚠️ → ❌ in context | With the mandated invertible architecture and full observation the integral is **exactly computable** by change of variables (E9(i): CoV log-likelihood ≡ multivariate-normal log-pdf to 0.0). "Intractable" holds only under partial observation. |
| $\mathcal J_1^{ELBO}$ as written ($\log p_{\omega,\psi}(x\mid u)$ with deterministic $F$) | ❌ **ill-posed** | E9(iii): $E_q[\log p_\varepsilon]$ → −∞ as ε→0 for any positive-variance $q$ (closed form $-\log(\varepsilon\sqrt{2\pi}) - s^2/2\varepsilon^2$: −46 at s=0.1, ε=0.01; −5e13 at ε=1e−8). The ELBO needs explicit observation noise or partial observation. |
| Thm 6.1 identity | ✅ **VERIFIED** | E9(ii): $\log p = \mathrm{ELBO} + \mathrm{KL}(q\|p(u\mid x))$ to **5.9e−14** (log-space quadrature; MC cross-check 1.6e−14). Exactly right. |
| Thm 6.1 "the amortized gap … is the dominant term of counterfactual risk" | ⚠️ | The gap is KL to the **model's own** posterior — an amortization gap, not the adequacy gap to $\pi^\star$. Bounding counterfactual risk needs identification (§7) + estimation consistency separately. |
| $\mathcal J_2$ terms and λ defaults | ✅ | Sound design. Note $\pi_\theta(\cdot\mid x)$ becomes a point mass under invertibility, so λ₂ is computable as $\lVert E_\phi(x)-F_\psi^{-1}(x)\rVert$ — v1 leaves this implicit. |
| λ₃ INV-1 regularizer | ⚠️ | Inherits INV-1's vacuity under the copy construction; must be the INV-1' cycle loss. |
| §6.3 (no $D^{do}$ ⇒ E-4, bounds) | ⚠️ | Over-conservative under the corrected theory: with known G + monotone mechanisms, observational data alone point-identifies counterfactuals (E4a/E4b). The E-4 trigger should be regime-based (graph/mechanism/support), not merely "no interventional data". |

### §7 Identifiability
| Item | Verdict | Notes |
|---|---|---|
| Thm 7.1 core (PJS-style ANM identifiability) | ⚠️ | The bivariate ANM machinery is real (Peters et al. 2014), but three defects: (1) **G is silently assumed known** ("process nodes in topological order") — the hardest part of the problem is an unstated hypothesis; (2) base case "$P_{v_1}$ identifies $f_1$ and $P_{u_1}$" is **false** — the root split $v_1=c+u_1$ is identified only up to the constant shift (E13), though the shift is counterfactually inert (verified: max cf difference 0.0); (3) "faithful to the ANM" is not a defined condition. |
| **Remark 7.3 (linear-Gaussian ⇒ only interventional marginals identifiable)** | ❌ **mislocated** | E4(b): with G **known**, the Gaussian linear mechanism + noise are uniquely pinned by the joint (parameter search: exactly 1 match, β=0.8; counterfactual unique: 3.24). The non-identifiability is **graph uncertainty** (Markov-equivalent flip agrees on the joint but differs in counterfactual 3.24 vs 2.44 **and** in interventional law N(1.6,1) vs N(0,1.64)) — not Gaussianity. This changes the E-4 trigger policy entirely. |
| Missing theorem (the one that should be there) | 🔴 | **Monotone-scalar-coupling identification:** given G, each mechanism strictly monotone in its scalar noise with orientation independent of parents, atomless conditionals, interventions within support ⇒ **every counterfactual is identified from the observational law** via the quantile recursion $v^a_i=Q_{v_i\mid pa^a_i}(F_{v_i\mid pa_i}(v_i))$. Verified: E4(a) gauge invariance (difference 0.0), E2 recursion≡AAP (8.9e−16), E4(b) as the linear-Gaussian special case. This *strengthens* the spec's goal and simultaneously shows the necessity of the monotonicity restriction (E4c). |
| Cor 7.2 | ⚠️ | Requires the model class to contain the truth — only guaranteed when C2 is restricted (see the C2 gap). |

### §8 Generalization and stability
| Item | Verdict | Notes |
|---|---|---|
| **Thm 8.1** (risk ≤ $L_\ell L_F\,W_1$) | ❌ **FALSE as stated** | Silently assumes $F_\psi=F^\star$; the proof couples $u\sim q_\phi$ while Def 4.2 draws $u\sim\pi^\star$. E3 Case 1: risk 0.25 vs bound 0.0. E5: true risk 0.1188 vs one-term bound 0.0954 (violated by 0.023). Corrected two-term form (abduction + simulator gap) holds and is tight: bound 0.1776, and with exact simulator risk = $L_F W_1$ exactly (0.0954 = 0.0954, Jensen slack 0). |
| **Thm 8.2 formula** | ❌ **FALSE** | The RHS contains no empirical-loss term for the simulator class $\mathcal H$. E6(a): deterministic counterexample — constant bad simulator ($\mathfrak R_n(\mathcal H)=0$), true risk M/2, bound claims 3M√(log(2/δ)/2n) = 0.0041M at n=10⁶. Also $g_\theta$ compares $q_\phi$ to $\pi_\theta$ (**model** posterior), certifying amortization consistency, not risk against $\pi^\star$; and the "3M" constant is not derivable from the stated proof steps. Corrected two-class bound (empirical terms present, δ split by union bound) achieves empirical coverage **1.0000** over 5000 trials (E6b). |
| Cor 8.2a (O(n^{-1/2}) rate) | ✅ | Standard Rademacher/VC theory, correctly applied. |
| **Thm 8.3 (PL convergence)** | ✅ **VERIFIED EXACTLY** | E7: envelope $(1-\mu\eta)^T$ respected with zero violation (anisotropic quadratic, η=0.45≤1/L); η=2.05/L diverges (‖θ‖→3.7); the PL restriction is real (saddle point stalls at J=0.5 forever); sliding-window (μ,L) fit recovers μ=0.4000 (true 0.4) with zero envelope violation. The mathematics is exactly the Karimi–Nutini–Schmidt result. |
| Thm 8.3 normative consequence (T-6 monitor) | ⚠️ | Monitors the ratio $(\mathcal J_2-\mathcal J_2^\star)/\ldots$ but $\mathcal J_2^\star$ is **unknown in production** — the monitor is not implementable as written. Needs a lower-bound estimator. |
| **Lemma 8.4** ($W_1\le C_{\Delta,\kappa}\sqrt{\mathrm{MMD}^2}$) | ❌ **FALSE** | The constant cannot depend only on (Δ, κ). E8: with $\lvert k\rvert_\infty=1$ and diameter 4 fixed, $W_1/\sqrt{\mathrm{MMD}^2}$ = 2.83, 5.40, 20.10, **100.02** as bandwidth σ = 0.5, 5, 20, 100 → unbounded. The cited Sriperumbudur result gives a *topological* equivalence, not this quantitative modulus. The lemma is also referenced nowhere else — it is decorative. |

### §9 Verification & validation
| Item | Verdict | Notes |
|---|---|---|
| T-1 (invariants) | ⚠️ | Sound protocol; the invariant set itself has the INV-1/INV-3 defects above. |
| T-2 (non-degeneracy) | ✅ | $\det J>10^{-8}$, $\partial f/\partial u \ge c$ — fine; add orientation-across-parents. |
| **T-3 (abduction discrepancy, K=512 Sinkhorn)** | ⚠️ under-powered | E10: two-sample empirical $W_1$ at K=512 has bias +0.040 and SD 0.036 (jointly ≈ the threshold ε_w=0.05 itself); v1's J₂ default K=256 is worse. The prescribed **entropic** Sinkhorn (ε=0.01) needs >1000 iterations — at 200 iterations it **silently returns ~half** the converged value (0.046 vs 0.081). Debiasing removes entropic, not sampling, bias. Certification at 95% is not achievable as specified. |
| **T-4 (Gaussianity ⇒ E-4)** | ❌ mis-targeted | Per E4(b): Gaussianity+linearity is a *graph*-identification obstacle only. The real E-4 regimes: graph ambiguity, non-monotone interfaces (E4c), multi-noise nodes, atoms, out-of-support interventions. |
| T-5 (holdout) | ✅ | Sound. |
| T-6 (rate conformance) | ⚠️ | J\* unknown (see Thm 8.3). |
| §9.2 "Rademacher estimate on 64 replicates" | ⚠️ | 64 replicates ⇒ ~12.5% relative SE on the complexity estimate itself — the certification bound inherits noise that is not accounted. |
| §9.3 tolerances | ⚠️ | Values reasonable; not power-matched to the estimators (E10). |

### §10 Production
| Item | Verdict | Notes |
|---|---|---|
| Data contract | 🔴 | Missing **G** (causal graph), mechanism-class declaration, and support metadata; the field $w$ (weights) appears once and is never used — dangling. |
| Serving contract, E-1…E-5 | ✅ | Sensible error taxonomy; E-4 needs splitting into the actual regimes (E-4a graph ambiguity, E-4b extrapolation). |
| §10.3 monitoring | ✅ | Good design (W₁ drift, INV spot checks, MMD drift). |

### §11 Research directions — ✅ sound; partial identification should be OT-coupling-based (Fréchet class over couplings), not only Fréchet–Hoeffding margins.

### References — ✅ accurate (one year inconsistency: Sriperumbudur et al. cited as 2010 in Lemma 8.4's proof and 2012 in the bibliography; the EJS paper is 2012).

### Appendix A — numbers replicated (E1) ✅; test weak; claims of coverage overstated ❌.

---

## 3. Bug ledger (the seven false statements, with numbers)

| # | Statement | Counterexample | Measured violation |
|---|---|---|---|
| 1 | Def 2.2 formula | 3-node nonlinear ANM, evidence downstream of intervention | W₁ = **0.526** between literal and intended semantics |
| 2 | Def 4.2 risk | $q_\phi$ arbitrary, $F_\psi=F^\star$ | risk ≡ 0 with $W_1(q_\phi,\pi^\star)=0.3$ |
| 3 | Prop 4.3 "iff" | same as #2 / Case 1 | risk 0.25 with $q_\phi=\pi^\star$ exact |
| 4 | Thm 8.1 | $q_\phi=\pi^\star$, $F_\psi=F^\star+0.5$ | 0.25 ≤ 0.0 violated; E5: 0.1188 vs 0.0954 |
| 5 | Thm 8.2 formula | constant bad simulator, R̂=0, n=10⁶ | true 0.5 vs bound 0.0041 |
| 6 | Lemma 8.4 | δ₀ vs δ₄, σ→∞ with ‖k‖∞=1, Δ=4 | ratio 100.02 → ∞ |
| 7 | Remark 7.3 / Thm 7.1 base | G-known linear-Gaussian; root constant | unique identification (1 parameter match); root shift inert (0.0) but non-identified |

Plus one architectural falsification: **the identification frontier** — models A/B agreeing on observational **and** interventional laws with counterfactuals differing by **0.749** (E4c) — proving monotone scalar coupling is necessary, not merely sufficient, and that v1's C2 class sits on the non-identified side.

## 4. What survives unchanged into v2.0

Def 2.1; axioms A1–A3; the AAP procedure and Thm 3.1 statement; Thm 6.1's identity; Thm 8.3 in full; Cor 8.2a; the error-taxonomy and monitoring design; the two-phase training protocol shape; the tolerance magnitudes; the reference list.

## 5. Disposition

Every defect above is repaired in **CFIM-SPEC v2.0** (`SPECS.md`), with each repaired theorem tied to a mandatory numerical regression experiment (§12 of the spec), so the claim "every theorem mechanically validated" becomes true and stays true.
