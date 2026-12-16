
## E1 — Appendix A replication and evidence-dependent counterfactual

- **n**: 4,000,000
- **MC mean (target 3.0)**: 3.00058  (error 0.00058; SE 0.00050)
- **MC var  (target 1.0)**: 1.00037  (error 0.00037)
- **v1 claims**: mean 2.99953, var 1.00041 -> replicated within MC error (errors < 1 SE): PASS
- **abduction posterior U2|e: mean**: 0.00058 (target 0)
- **abduction posterior U2|e: var**: 1.00037 (target 1)
- **strong test: evidence (X,Y)=(0.7,2.5)**: analytic point counterfactual = 4.100000, AAP = 4.100000, pathwise error = 0.00e+00
- **A1 pathwise (X_{do(X:=x)}=x)**: error 0.00e+00 (trivially 0: X set exogenously)
- **verdict**: Appendix A numbers HONEST (replicated), but the test is WEAK: with X-only evidence U2 is evidence-independent, so the query never tests abduction through evidence. The strong (X,Y)-evidence version passes exactly.
- **KS test Ycf ~ N(3,1), 200k samples**: stat=0.00196, p=0.422

## E2 — Theorem 3.1 (AAP) on nonlinear ANM, partial evidence + Def 2.2 literal-reading test

- **correct AAP: E[X_cf], Var**: 0.69318, 0.50269
- **literal Def 2.2: E[X_cf], Var**: 0.82305, 0.54826
- **W1( correct AAP , literal Def 2.2 )**: 0.52565
- **verdict on Def 2.2**: LITERAL formula P^{M_a}(V | X=x) conditions on the wrong event (the post-intervention value of the evidence). Difference is 0.5257 — far above grid/quadrature error — so the formula as written is FALSE whenever evidence lies downstream of the intervention. The parenthetical 'world-sharing' reveals the right intent; the formula must be rewritten in U-space.
- **max |X_cf(AAP) - X_cf(factual recursion)|**: 8.88e-16
- **verdict on Thm 3.1**: PASS — the 3-step AAP equals the twin-network semantics, and equals the factual recursion f(z1)+[X_f-f(Z_f)] to grid precision (0). The *proof* of Thm 3.1 invokes 'Bayes + change of variables' where the correct tool is the coarea formula; the resulting density P_U(u)/|J(u)| on the level set is nonetheless correct.

## E3 — Falsification of Def 4.2 / Prop 4.3 / Thm 8.1 as literally stated

- **Case 1: q=pi*, F wrong by +0.5**: risk(Def 4.2)=0.2500  vs  Thm 8.1 RHS=0.0000  -> bound VIOLATED by 0.2500
- **Case 2: q=pi*+0.3 shift, F=F***: risk(Def 4.2)=0.0000 with W1(q,pi*)=0.3 -> 'iff' of Prop 4.3 FALSE (risk independent of phi)
- **root cause**: Def 4.2 draws u from pi* (the TRUE posterior) instead of from q_phi (the model posterior that actually drives the served pushforward 4.1). Consequences: (a) the risk cannot see amortization error; (b) Thm 8.1's proof couples u~q_phi with u'~pi*, which is not the risk it purports to bound. Both must be rebuilt (see SPECS v2 Thm 8.1').

## E4 — Identifiability regime map (corrects Thm 7.1 / Remark 7.3)

- **(a) monotone gauge invariance |Ycf_true - Ycf_gauge|**: 0.00e+00
- **(a) KS test same observational law**: stat=0.00147, p=0.778
- **(a) verdict**: PASS — for scalar-noise mechanisms monotone in u (fixed orientation), the counterfactual map h_{pa'} o h_{pa}^{-1} = Q_{v|pa'} o Q_{v|pa}^{-1} is invariant to the exogenous base measure: identification needs only the conditionals P(v_i|pa_i).
- **(b) parameter pairs (X->Y, Gaussian) matching the joint**: count=1, value(s) beta=[0.8]
- **(b) cov(M1) - cov(M3 flipped graph)**: max|diff|=0.00e+00 (joint laws coincide)
- **(b) counterfactual M1 vs flipped M3**: 3.2400 vs 2.4400 (differ)
- **(b) P(Y|do(X=2)) M1 vs M3**: N(1.6,1.0) vs N(0.0,1.64) (differ)
- **(b) verdict**: With G KNOWN, the linear-Gaussian mechanism + noise are uniquely pinned by the joint (covariance factorization), so counterfactuals ARE identified — Remark 7.3's claim that 'only interventional marginals are identifiable' conflates graph uncertainty with mechanism uncertainty. The real ambiguity appears when G is unknown (Markov-equivalent flip), or when mechanisms are non-monotone in their noise — see (c).
- **(c.i) KS uniform-level equality at x=-1.5**: stat=0.00128, p=0.805
- **(c.i) KS uniform-level equality at x=-0.2**: stat=0.00112, p=0.913
- **(c.i) KS uniform-level equality at x=+0.2**: stat=0.00244, p=0.102
- **(c.i) KS uniform-level equality at x=+1.5**: stat=0.00281, p=0.038
- **(c.ii) counterfactual Y_(do(X:=-1.0)) | X=1.0,Y=1.8353**: model A = 0.23531, model B = -0.51322, |diff| = 0.74854
- **(c.ii) counterfactual Y_(do(X:=2.0)) | X=1.0,Y=1.8353**: model A = 2.63531, model B = 2.63531, |diff| = 0.00000
- **(c) verdict**: FAIL of unrestricted identification: models A and B agree on the observational law, agree on every interventional law, yet disagree on cross-regime counterfactuals. Hence monotonicity (a fixed parent-independent noise interface) is not merely sufficient but NECESSARY for point identification — v1's C2 allowed general (non-monotone, multi-noise) mechanisms while citing an ANM-only theorem.

## E5 — Corrected Thm 8.1' (risk <= L_F*W1 + simulator gap) vs v1 one-term bound

- **true risk (E|cf_model - cf_true|)**: 0.11850
- **two-term bound  E h + L_F * W1**: 0.17762   (h-term=0.08218, W1-term=0.09545)
- **v1 one-term bound L_F*W1 alone**: 0.09545  -> violated by 0.02306
- **risk with exact simulator = L_F*W1?**: risk=0.09545 vs L_F*W1=0.09545 (bound holds, slack 0.00000 = Jensen gap)
- **verdict**: PASS for the corrected two-term decomposition (tight within Jensen slack); v1's single-term Theorem 8.1 is FALSE unless F_psi = F* is assumed explicitly.

## E6 — Thm 8.2 (finite-sample guarantee): v1 formula falsified, corrected form validated

- **(a) n=1e6, constant bad simulator (R_n(H)=0)**: v1 bound=0.004074, true risk=0.5000 -> VIOLATED (deterministically)
- **(b) corrected uniform bound coverage (target >= 0.95)**: 1.0000 over 5000 trials
- **verdict**: v1 Thm 8.2 as stated is FALSE (a deterministic counterexample exists: no empirical loss term). The corrected two-class bound with explicit McDiarmid + symmetrization constants holds empirically at the nominal level. Also: v1's g_theta compares q_phi to pi_theta (the MODEL posterior), which certifies amortization consistency, not counterfactual risk against the true pi* — the adequacy gap must appear as a separate term (SPECS v2 Thm 8.2').

--- continued in run_experiments2.py ---

## E7 — Theorem 8.3 (PL convergence of phase II)

- **quadratic (mu=L=1, eta=1): J_3 after GD**: 0.00e+00 (envelope (1-mu*eta)^3 = 0): PASS
- **anisotropic quadratic (mu=0.4, L=2.0, eta=0.450)**: max_t [ (J_t-J*)/(J_0-J*) - (1-mu*eta)^t ] = 0.00e+00  -> envelope respected: PASS
- **eta = 2.05/L (beyond quadratic stability edge)**: ||theta_60|| = 3.736e+00 (diverged): step-size condition is load-bearing
- **non-PL saddle f=0.5(x^2-1)^2, init at saddle**: J_1000 = 0.5000 (PL envelope would force -> 0): PL assumption is a REAL restriction, honestly stated in v1
- **T-6 protocol: fitted mu from sliding window**: mu_fit=0.4000 (true 0.4), envelope violation 0.00e+00: PASS (but NOTE: J*_2 is unknown in production — v1's monitor needs a J* estimator; SPECS v2 mandates a lower-bound estimator)
- **verdict on Thm 8.3**: MATHEMATICS CORRECT (standard PL result, constants check out exactly; eta<=1/L load-bearing; PL is a genuine restriction). Only the operational monitor needs a J* estimate.

## E8 — Lemma 8.4 (MMD dominates W1) falsification

- **setup**: P = delta_0, Q = delta_4 (domain diameter 4, ||k||_inf = 1): W1 = 4 exactly
- **sigma =    0.5**: MMD^2 analytic = 2.000e+00 (empirical 2.000e+00); W1/sqrt(MMD^2) = 2.83
- **sigma =    1.0**: MMD^2 analytic = 1.999e+00 (empirical 1.999e+00); W1/sqrt(MMD^2) = 2.83
- **sigma =    5.0**: MMD^2 analytic = 5.477e-01 (empirical 5.477e-01); W1/sqrt(MMD^2) = 5.40
- **sigma =   20.0**: MMD^2 analytic = 3.960e-02 (empirical 3.960e-02); W1/sqrt(MMD^2) = 20.10
- **sigma =  100.0**: MMD^2 analytic = 1.599e-03 (empirical 1.599e-03); W1/sqrt(MMD^2) = 100.02
- **verdict**: FALSE as stated: with characteristic kernel, fixed ||k||_inf = kappa and fixed diameter Delta, the ratio W1/sqrt(MMD^2) grows without bound as the kernel bandwidth sigma grows (sigma=100 already needs C >= 141). Any constant C_{Delta,kappa} independent of the kernel's length scale cannot exist. The cited Sriperumbudur et al. result gives a TOPOLOGICAL equivalence (MMD metrizes weak convergence on compacts), not this quantitative modulus. Moreover Lemma 8.4 is never used elsewhere in v1 — it is decorative. SPECS v2 removes it and replaces it with a measured, kernel-explicit domination constant protocol.

## E9 — Thm 6.1 (ELBO identity), exact likelihood, and the degenerate-likelihood problem

- **(i) change-of-variables log p vs multivariate-normal logpdf**: -2.0078770664 vs -2.0078770664  |diff| = 0.00e+00
- **(i) verdict**: With an invertible (m=d, triangular, unit-diagonal) structural map the v1 'intractable' integral of J_1 is EXACTLY computable by change of variables — the ELBO is unnecessary for fully-observed corpora (it is needed only under partial observation).
- **(ii) log p(x~,y~) by quadrature**: -2.33894813
- **(ii) ELBO + KL(q || p(u|obs))**: -2.33894813   |diff| = 5.86e-14
- **(ii) verdict**: Thm 6.1's IDENTITY is correct (verified to quadrature precision). What v1 overstates is the interpretation: the gap KL(q||pi_omega(.|x)) is the gap to the MODEL's own posterior; it bounds the counterfactual risk only jointly with model adequacy (identification + estimation), which must be certified separately (SPECS v2 Thm 6.1').
- (iii) deterministic structural likelihood p(x|u) = delta_F(u), closed form E_q log p_eps = -log(eps*sqrt(2pi)) - s^2/(2 eps^2):
  - q width s=0.5: eps=0.01: -1.246e+03; eps=0.0001: -1.250e+07; eps=1e-08: -1.250e+15
  - q width s=0.1: eps=0.01: -4.631e+01; eps=0.0001: -5.000e+05; eps=1e-08: -5.000e+13
  - q width s=0.02: eps=0.01: 1.686e+00; eps=0.0001: -1.999e+04; eps=1e-08: -2.000e+12
- **(iii) verdict**: For any positive-variance q the expected log-likelihood of a noiseless structural model diverges to -inf as the observation noise epsilon -> 0: v1's J_1^{ELBO} as literally written (log p_{omega,psi}(x|u) with a deterministic F) is ill-posed. SPECS v2 mandates the exact change-of-variables objective for full observation, ELBO only with explicit observation noise or partial observation.

## E10 — T-3 estimator power analysis (K=512 Sinkhorn vs eps_w = 0.05)

- **exact sorted W1, K=512**: mean = 0.0901 (true 0.05; two-sample upward bias +0.0401), SD = 0.0362
- **exact sorted W1, K=2048**: mean = 0.0602 (true 0.05; two-sample upward bias +0.0102), SD = 0.0231
- **exact sorted W1, K=8192**: mean = 0.0524 (true 0.05; two-sample upward bias +0.0024), SD = 0.0146
- **entropic Sinkhorn eps=0.01, K=512, CONVERGED (1200 it)**: mean = 0.0812 (>= empirical OT as theory requires)
- **debiased Sinkhorn divergence, K=512**: mean = 0.0740 (removes entropic, NOT sampling bias)
- **entropic Sinkhorn at 200 iterations (under-converged)**: mean = 0.0458 — silently ~half the converged value
- **verdict**: Certification power is dominated by SAMPLING error at K=512: the two-sample empirical W1 carries an upward bias ~+0.04 and SD ~0.035 (jointly ~0.05 = the threshold eps_w itself), and v1's J_2 default K=256 is worse. The entropic estimator additionally requires solver convergence guarantees at eps=0.01 (>1000 iterations; an under-converged solver silently halves the estimate). SPECS v2 mandates: exact per-coordinate sorted W1 (zero entropic bias, O(K log K)) + bootstrap bias correction, K from the power formula K >= (1.645*SD/eps_w)^2, debiased Sinkhorn only for multivariate u, and reporting the estimator SD and solver residual alongside every estimate.

## E11 — INV-1 vacuity and the strengthened INV-1' (factual-consistent intervention)

- **INV-1' with exact abduction**: max|cf - factual| = 0.00e+00  (theory: identically 0)
- **INV-1' with simulator perturbed by delta=0.01**: max error = 0.0012
- **INV-1' with simulator perturbed by delta=0.05**: max error = 0.0060
- **INV-1' with simulator perturbed by delta=0.1**: max error = 0.0120
- **INV-1' with simulator perturbed by delta=0.5**: max error = 0.0600
- **v1 INV-1 (identity intervention, copy construction)**: error = 0.00e+00 for ANY u and ANY simulator perturbation -> test is vacuous under the sanctioned implementation
- **verdict**: v1's INV-1 as specified cannot fail under the copy implementation (the identity intervention copies every coordinate). The binding invariant is INV-1': with full evidence, setting each intervened variable to its FACTUAL value must reproduce the factual vector pathwise — this is exactly axiom A1 extended, and it actively detects simulator/abduction mismatch. Adopted in SPECS v2 (with the lambda_3 regularizer rewritten to match).

## E12 — INV-3 (cut) HSIC semantics

- **HSIC(pa, X_a) after hard cut**: -6.99e-21 (trivially 0: X_a is constant)
- **HSIC(u, X_a) after hard cut**: 8.38e-21 (also trivially 0)
- **HSIC(Z, X) before cut**: 0.0490 (test has power)
- **HSIC(Z, X) with a LEAKY 'intervention' (0.95*X + 0.05*a)**: 0.0490 -> leak detected
- **verdict**: INV-3 as stated is a valid regression guard against soft/leaky interventions, but it is trivially satisfied by any correct hard cut (the intervened node is constant, so independence holds vacuously). SPECS v2 keeps it as a regression test and adds the non-trivial INV-3': the intervened node's model output must also be independent of the exogenous u (catches u-leakage through the decoder path), tested with varying a.

## E13 — Root-node constant-shift quotient (harmless non-identifiability)

- **max |cf_A - cf_B| over 20 evidence points**: 0.00e+00
- **verdict**: The root split v_1 = c + u_1 is identified only up to the constant shift (v1's Thm 7.1 base case claims P_{v_1} 'identifies f_1 and P_{u_1}' — strictly false), but the shift is counterfactually inert: it cancels in every abduction because u_1 enters the rest of the network only through the observed v_1. SPECS v2 states this as an explicit quotient lemma rather than an incorrect identification claim.

## E6b′ — Composed two-class Thm 8.2′ bound (added at spec-finalization)

- **setup**: G = {x → Δ·1{x>t}}, H = {x → M·1{x>s}} threshold classes, n=300, L_F=1.5, δ=0.05, empirical Rademacher (400 σ-reps), true means analytic
- **composed coverage over 5000 trials**: 1.0000 (target ≥ 0.95)
- **verdict**: the exact composed statement of SPECS v2 Thm 8.2′ (both empirical terms present, log(4/δ) constants) holds at the nominal level.
