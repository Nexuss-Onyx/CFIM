# CFIM-SPEC v2.0 — Counterfactual Intelligence over Trainable Sub-Symbolic Networks

**A Formal Mathematical Contract, Training Protocol, and Production Specification**

Document class: normative specification (theorems are binding; proofs are part of the contract; **every theorem is bound to a mandatory numerical regression experiment in §12**).
Compliance keywords: **SHALL** (mandatory), **SHOULD** (recommended), **MAY** (permitted), per RFC-2119 semantics.
Supersedes: CFIM-SPEC v1.0. The full line-by-line audit of v1.0 that motivated every change in this document is in `VALIDATION_REPORT.md`; the machine-readable experimental record is `validation/RESULTS.md` (experiments E1–E13, 82 recorded measurements).

---

## 0. Goal and changangelog

**Goal (counterfactual intelligence).** A conforming system answers per-unit counterfactual queries — "given that this unit was observed in state $x$, what *would* have happened under intervention $a$?" — with three simultaneous certifications:
1. **Sound semantics** — the served object equals the abduction–action–prediction counterfactual of the structural theory (Thm 3.1′);
2. **Certified identification** — the query is in a regime where the observational (+ interventional) data determine the answer, and the regime is detected and reported (Thm 7.1′–7.4′); partial-identification regimes are served as envelopes, never as point answers;
3. **Certified amortization** — the learned fast path is within a finite-sample risk bound of the certified path (Thm 8.1′, 8.2′), enforced by the gates of §9.

**Changelog v1.0 → v2.0** (each item cites the audit evidence):

| # | Change | Why (audit) |
|---|---|---|
| 1 | Def 2.2 rewritten in $U$-space (twin-network conditioning) | v1 formula conditions on the post-intervention evidence event; W₁ error 0.526 (E2) |
| 2 | Risk Def 4.2′ draws $u$ from the model posterior; distributional form added | v1 risk cannot see $q_\phi$ (E3) |
| 3 | Prop 4.3′ restated (sufficiency, not "iff"; injectivity of $F$, not of pushforward) | v1 "iff" false (E3) |
| 4 | Thm 3.1 proof now via the coarea formula; r.c.p. existence from standard-Borel | v1 proof tool misattributed |
| 5 | **§7 rebuilt**: monotone-scalar-coupling identification theorem (7.1′) with the quantile recursion; graph identification separated (7.2′); frontier theorem with machine-checked witness (7.4′); root-shift quotient lemma (7.3′); gauge-invariance lemma (7.5′) | v1 conflates graph and mechanism identification; Remark 7.3 false with known G (E4b); C2 class non-identified (E4c) |
| 6 | C2 restricted: mechanism classes `{ANM, TRANSPORT, GENERAL}` with identification status; $m=d$ scalar noise SHALL in point-identified regime | E4c: 0.749 counterfactual disagreement under identical observational+interventional laws |
| 7 | C3 gauge-fixed to $\mathcal N(0,I)$ | E4a: counterfactual invariant to exogenous base measure |
| 8 | Phase I: exact change-of-variables likelihood for full observation; ELBO only with observation noise / partial observation | E9(i): integral exactly computable; E9(iii): v1 ELBO ill-posed (−∞) |
| 9 | Thm 6.1′ kept (identity verified to 5.9e−14) with corrected interpretation (amortization vs adequacy gap) | E9(ii) |
| 10 | Thm 8.1′ two-term risk decomposition (abduction + simulator terms) | v1 one-term bound violated (E3/E5) |
| 11 | Thm 8.2′ corrected PAC bound with empirical terms and explicit constants | v1 formula deterministically false (E6a); corrected form covers at 1.0000 (E6b) |
| 12 | Lemma 8.4 **removed** (false); replaced by measured kernel-explicit domination protocol | E8: ratio → ∞ at fixed $\Delta,\kappa$ |
| 13 | INV-1 replaced by INV-1′ (factual-consistent intervention); INV-3′ added | E11: v1 INV-1 vacuous (0.0 under any perturbation); E12 |
| 14 | T-3′ exact 1-D $W_1$ + bootstrap bias correction + power-mandated $K$; solver-residual reporting | E10: bias+SD ≈ threshold at K=512; under-converged Sinkhorn silently halves |
| 15 | T-4′ regime classifier replaces Gaussianity trigger | E4b: Gaussianity is a graph-identification issue only |
| 16 | New tests T-7′ (amortized vs analytic agreement) and T-8′ (identification witness) | makes the goal verifiable at serve time |
| 17 | Data contract: graph $G$, mechanism class, support metadata; dangling $w$ field removed | v1 §10.1 silent on $G$ |
| 18 | Thm 8.3 kept verbatim (correct); T-6′ monitor gains a $\mathcal J_2^\star$ lower-bound estimator | E7: envelope exact; $\mathcal J^\star$ was unobservable |
| 19 | §12: mandatory per-theorem validation suite (E1–E13 normative) | v1 claimed "every theorem validated" while covering Thm 3.1 only |

---

## 1. Scope

This document fixes: (i) the semantic object a conforming system computes; (ii) the admissible architecture and its **identification regime**; (iii) the two-phase training protocol; (iv) identifiability conditions under which the trained object equals the semantic object; (v) generalization and optimization guarantees; (vi) verification, validation, and production acceptance criteria. It is a production specification first; Section 11 lists sanctioned research directions.

---

## 2. Notation and structural definitions

| Symbol | Meaning |
|---|---|
| $\mathbf{V}=(V_1,\dots,V_d)$ | endogenous variables, topological order $V_1\prec\cdots\prec V_d$ |
| $\mathbf{U}=(U_1,\dots,U_m)$ | exogenous variables, mutually independent (Markovianity) |
| $G$ | the causal DAG over $\mathbf{V}$ (**a required input**, §10.1) |
| $pa(v)$, $de(v)$ | parents / descendants of $v$ in $G$ |
| $x, a$ | evidence (factual observation), intervention value |
| $do(A{:=}a)$ / $\mathcal{M}_a$ | intervention / mutilated model |
| $\mathcal{W}_1$, $D_{TV}$, MMD | Wasserstein-1, total-variation, max-mean discrepancy |
| $\mathfrak{R}_n(\mathcal{H})$ | (empirical) Rademacher complexity of $\mathcal{H}$ |
| $F_{v\mid pa}$, $Q_{v\mid pa}$ | conditional CDF / quantile function of $v$ given $pa$ |
| $\mathbb{1}\{\cdot\}$ | indicator |

**Definition 2.1 (SCM).** A structural causal model is a tuple $\mathcal{M}=\langle\mathbf{U},\mathbf{V},G,\mathcal{F},P_{\mathbf{U}}\rangle$ with $\mathcal{F}=\{f_v\}_{v\in\mathbf{V}}$, $v:=f_v(pa(v),u_v)$, and $P_{\mathbf{U}}=\prod_j P_{U_j}$. A recursive $\mathcal{M}$ induces a unique joint $P^{\mathcal{M}}_{\mathbf{V}}$.

**Definition 2.2′ (Counterfactual semantics — twin-network / world-sharing).** Given evidence $\mathbf{X}=x$ ($\mathbf{X}\subseteq\mathbf{V}$) and intervention $do(\mathbf{A}{:=}a)$,
$$P(\mathbf{V}_{a}\mid \mathbf{X}=x)\;\triangleq\;\big(F^{\mathcal{M}_{a}}_{\mathbf{V}}\big)_{\#}\;P_{\mathbf{U}}\!\big(\cdot\,\big|\,\{\mathbf{u}:\mathbf{X}^{\mathcal{M}}(\mathbf{u})=x\}\big).$$
The conditioning event is defined by the **pre-intervention** (factual) map $\mathbf{X}^{\mathcal{M}}$; the pushforward runs through the **mutilated** map. (v1's $P^{\mathcal{M}_a}(\mathbf{V}\mid \mathbf{X}=x)$ conditioned on the post-intervention value of the evidence and is wrong whenever evidence lies downstream of the intervention — audit E2, $\mathcal{W}_1=0.526$.)

**Axioms (binding).**
- **(A1) Consistency.** $\mathbf{X}_x=x$ pathwise. *Operational form (INV-1′, §5.3): with full evidence, an intervention that sets every intervened variable to its factual value reproduces the entire factual vector.*
- **(A2) Composition.** If $do(\mathbf{A}{:=}a)$ and $do(\mathbf{B}{:=}b)$ with $\mathbf{B}\notin de(\mathbf{A})$, then $(\mathbf{Y}_a)_b=\mathbf{Y}_{a,b}$.
- **(A3) Effectiveness.** Intervened variables are set exogenously; incoming edges are cut.

---

## 3. Semantics: the Abduction–Action–Prediction theorem

**Procedure (AAP).** Counterfactual queries SHALL be computed in three steps:
1. **Abduction:** form the exogenous posterior $\pi^\star(\mathbf{u}\mid x)=P_{\mathbf{U}}(\cdot\mid \mathbf{X}^{\mathcal{M}}(\mathbf{u})=x)$.
2. **Action:** mutilate $\mathcal{M}\to\mathcal{M}_a$ per (A3).
3. **Prediction:** pushforward $P(\mathbf{V}_a\mid x)=\big(F^{\mathcal{M}_a}_{\mathbf{V}}\big)_{\#}\pi^\star(\cdot\mid x)$.

**Theorem 3.1′ (Soundness of AAP).** *For a recursive Markovian SCM over a standard-Borel exogenous space, AAP computes exactly the counterfactual of Definition 2.2′ and satisfies (A1)–(A3). If additionally the evidence map $\mathbf{X}^{\mathcal{M}}$ is $C^1$ with $\operatorname{rank}D\mathbf{X}^{\mathcal{M}}=\lvert\mathbf{X}\rvert$ on the level set $E_x=\{\mathbf{u}:\mathbf{X}^{\mathcal{M}}(\mathbf{u})=x\}$, the posterior admits the level-set density*
$$\frac{d\pi^\star}{d\mathcal{H}_{m-\lvert\mathbf{X}\rvert}}\Big|_{E_x}(\mathbf{u}) \;=\; \frac{P_{\mathbf{U}}(\mathbf{u})}{\big|\!\det D\mathbf{X}^{\mathcal{M}}(\mathbf{u})\big|},\qquad \big|\!\det D\mathbf{X}^{\mathcal{M}}\big|:=\sqrt{\det\!\big(D\mathbf{X}\,D\mathbf{X}^{\!\top}\big)}.$$

*Proof.* Existence of the regular conditional $P_{\mathbf{U}}(\cdot\mid\mathbf{X}^{\mathcal{M}}=x)$ holds because $\mathbf{U}$ is standard Borel (not because of Markovianity — v1 misattribution). The level-set density is the **coarea formula**: for measurable $g\ge 0$,
$\int g(\mathbf{u})\big|\!\det D\mathbf{X}\big|d\mathbf{u}=\int\!\!\int_{\{\mathbf{X}=\mathbf{y}\}}g\,d\mathcal{H}\,d\mathbf{y}$; hence $P(\mathbf{U}\in A,\mathbf{X}\in B)=\int_B\int_{\{\mathbf{X}=\mathbf{y}\}\cap A}P_{\mathbf{U}}(\mathbf{u})\big|\!\det D\mathbf{X}\big|^{-1}d\mathcal{H}(\mathbf{u})\,d\mathbf{y}$, which disintegrates the joint exactly as claimed. Steps 2–3 then compute the law of $\mathbf{V}^{\mathcal{M}_a}(\mathbf{U})$, $\mathbf{U}\sim\pi^\star$, which is Definition 2.2′. (A1): on $E_x$ with $a=x_{\mathbf{A}}$, all coordinates reproduce $x$ pathwise (induction in topological order: non-descendants copy; descendants recompute with factual parent values). (A2): joint surgery equals sequential surgery when $\mathbf{B}\notin de(\mathbf{A})$. (A3): by construction of $\mathcal{M}_a$. $\blacksquare$

*Validation:* E1 (analytic law $\mathcal N(3,1)$ reproduced; strong evidence-dependent query exact to machine precision), E2 (AAP = twin-network = factual recursion to $8.9\times10^{-16}$). **Binding:** the E1-style evidence-dependent test (evidence including the outcome, point counterfactual known analytically) SHALL be part of the release suite (§12, V-1).

---

## 4. Problem statement: amortized counterfactual inference

**Definition 4.1′ (CFI problem).** Inputs: a causal graph $G$ (§10.1), a corpus $D_n=\{x^{(i)}\}_{i=1}^n\sim P^{\mathcal{M}}_{\mathbf{X}}$ (phase I), optionally intervention batches $D^{do}=\{x^{(i)},a^{(i)}\}$, $x^{(i)}\sim P^{\mathcal{M}_{a^{(i)}}}$ (phase II), and a declared mechanism class (§5.1′, C2′). The system SHALL output, per query $(x,a)$ with $a$ in the admissible set $\mathcal{A}$, a distribution $\hat P^{cf}_\theta(\cdot\mid x,a)$ over counterfactual outcomes, amortized in $(x,a)$.

**Admissibility.** A solution is a triple $\Theta=(\phi,\psi,\omega)$ of weight vectors and maps
$$q_\phi:\mathcal{X}\to\mathcal{P}(\mathcal{U}),\qquad F_\psi:\mathcal{X}\times\mathcal{U}\times\mathcal{A}\to\mathcal{X},\qquad \pi_\omega:\mathcal{U}\to(0,\infty),$$
assembled as
$$\hat P^{cf}_{\theta}(\cdot\mid x,a)=\big(F_\psi(x,\cdot,a)\big)_{\#}\,q_\phi(\cdot\mid x).\tag{4.1}$$
*Note on the $x$-input of $F_\psi$:* it is legitimate (non-descendants of the intervention copy factual values under world-sharing) and SHALL be implemented as an explicit copy; it is a shortcut-learning hazard and is therefore constrained by INV-1′ (§5.3) and the $\lambda_3$ cycle loss (§6.2).

**Definition 4.2′ (Counterfactual risk).** With $\nu$ the query distribution and $\ell$ a loss on $\mathcal X$ (squared loss default; $\mathcal X$ SHALL be bounded, see H′ below),
$$\mathcal{R}_{cf}(\Theta)=\mathbb{E}_{(x,a)\sim\nu}\,D\!\left(\hat P^{cf}_{\theta}(\cdot\mid x,a),\,P^{cf}(\cdot\mid x,a)\right),\qquad D=\mathcal W_1 \ \text{(default)},$$
equivalently, in loss form with $u$ drawn from the **model posterior** (the distribution that actually drives (4.1)):
$$\mathcal{R}_{cf}(\Theta)=\mathbb{E}_{x,a}\,\mathbb{E}_{u\sim q_\phi(\cdot\mid x)}\big[\ell\big(F_\psi(x,u,a),\,F^\star_a(x,u)\big)\big],$$
where $F^\star_a$ is the true simulator. *(v1 drew $u\sim\pi^\star$, making the risk blind to $\phi$ — audit E3.)*

**Proposition 4.3′ (Bayes-optimal member).** *Sufficient for $\mathcal{R}_{cf}=0$: $q_\phi(\cdot\mid x)=\pi^\star(\cdot\mid x)$ a.e. and $F_\psi(x,u,a)=F^\star_a(x,u)$ a.e. on $\operatorname{supp}\pi^\star$. If $F_\psi(x,\cdot,a)$ is injective (guaranteed by C2′ monotonicity), equality of pushforwards $(F_\psi)_\#q_\phi=P^{cf}$ forces both conditions; absent injectivity, only pushforward-equivalence is necessary.*

*Proof.* Sufficiency is immediate. Necessity: $D$ is a metric on laws; $(F_\psi)_\#q_\phi=(F^\star_a)_\#\pi^\star$ with $F_\psi$ injective implies $q_\phi$ and $\pi^\star$ push forward to equal laws through the same injective map, hence are equal (injective measurable maps separate measures on standard Borel spaces); with $q_\phi=\pi^\star$ the loss form forces $F_\psi=F^\star$ a.e. $\blacksquare$

*Validation:* E3 (both failure modes of the v1 statement demonstrated; the corrected statement has no counterexample in the suite).

---

## 5. Architecture specification (NAAP) — normative

### 5.1′ Components (SHALL)

- **C0 — Causal graph contract.** $G$, a declared DAG over the schema of $\mathcal X$, SHALL be an explicit input (§10.1) or an explicitly learned object with its identification status reported (Thm 7.2′). Every mechanism, invariant, and test below is typed by $G$.
- **C1 — Abduction encoder.** Two modes, selected by observation completeness:
  - **C1a (full observation, $m=d$):** a deterministic inverter $E_\phi:x\mapsto u$ (the exact posterior is a point mass on the level set when $F_\psi$ is invertible — a flow is the wrong target there);
  - **C1b (partial observation):** a conditional invertible flow $q_\phi(\mathbf u\mid x)$ (real-NVP/MAF class), sampling and density evaluation $O(\mathrm{dim})$ per sample.
- **C2′ — Structural simulator, with a declared mechanism class.** For each $v_i$, $f^i_\psi(pa_i,u_i)$ composed per $G$. The deployed class SHALL be one of:

  | Class | Restriction | Counterfactual identification status |
  |---|---|---|
  | `ANM` (default) | $f^i_\psi(pa_i,u_i)=g^i_\psi(pa_i)+u_i$ | point-identified given $G$ (Thm 7.1′) |
  | `TRANSPORT` | $f^i_\psi$ strictly monotone in scalar $u_i$, **orientation independent of $pa_i$** | point-identified given $G$ (Thm 7.1′) |
  | `GENERAL` | none | **E-4: partial identification only** (Thm 7.4′) — serve envelopes |

  In the point-identified regimes the system SHALL use scalar noise per node ($m=d$). **Implementation note (audit lesson):** noise-interface manipulations must be performed in the probability-level domain; interval swaps on the *value* axis are not measure-preserving for non-uniform bases and silently change the law.
- **C3′ — Exogenous prior (gauge).** $\pi_\omega$ SHALL be fixed to $\mathcal N(0,I_d)$ in the point-identified regimes: by Lemma 7.5′ the counterfactual map is invariant to the exogenous base measure, so a learned prior adds parameters without adding expressiveness. Learned $\pi_\omega$ MAY be used in research mode (`GENERAL` class) only.
- **C4 — Aggregation.** Queries return either particle sets $\{F_\psi(x,u^{(k)},a)\}_{k=1}^K$, $u^{(k)}\sim q_\phi(\cdot\mid x)$ ($K\ge 256$ for serving), or closed-form moments when the output head is Gaussian. For **certification** (T-3′) the sample budget is power-mandated (§9.3′).

### 5.2 Interface contracts

| ID | Signature | Precondition | Postcondition |
|---|---|---|---|
| IF-1 | `abduct(x) -> u_samples[K,dim]` | $\lVert x\rVert_\infty\le B_x$ | samples i.i.d. from $q_\phi(\cdot\mid x)$; density evaluable with $\det J>10^{-8}$ |
| IF-2 | `intervene(x,u,a) -> x_cf` | $u\in\operatorname{supp}q_\phi$, $a\in\mathcal A$ | output satisfies (A1)–(A3) up to $\varepsilon_{cons}$ (§9.3′) |
| IF-3 | `counterfactual(x,a) -> dist` | same as IF-2, plus regime flag | $\hat P^{cf}_\theta(\cdot\mid x,a)$ per (4.1), particle covariance PSD, weights sum to 1, **regime field present** |
| IF-4 | `log_prior(u) -> R` | $\lVert u\rVert_\infty\le B_u$ | $\sum_j\log\pi_{\omega_j}(u_j)$, finite |

### 5.3 Architectural invariants (SHALL hold for all inputs; enforced by construction + test T-1′)

- **INV-1′ (Factual consistency — replaces v1 INV-1, which was vacuous under the copy implementation).** With full evidence $x$ and intervention $a=x_{\mathbf A}$ (every intervened variable set to its **factual** value): `counterfactual(x, x_A) = x` pathwise, $\lVert\cdot\rVert_\infty\le\varepsilon_{cons}$. This is A1 extended to whole states and is the binding cycle test of the $(q_\phi,F_\psi)$ pair.
- **INV-2 (Composition).** `intervene(intervene(x,u,a), u', b) = intervene(x,u,(a,b))` for $b$ acting on non-descendants of $a$, error $\le\varepsilon_{comp}$.
- **INV-3 (Cut — regression guard).** After a hard cut on $V_i$: $\mathrm{HSIC}(pa_i,\,V_i^a)\le\varepsilon_{cut}$. *(Trivially true for hard cuts — the intervened node is constant; its value is catching soft/leaky interventions.)*
- **INV-3′ (Cut, exogenous).** The intervened node's output SHALL be independent of the exogenous $u$: $\mathrm{HSIC}(u,\,V_i^a)\le\varepsilon_{cut}$ under varying $a$ — catches $u$-leakage through the decoder path.
- **INV-4 (Positivity).** $\pi_\omega(u)>0$ everywhere (automatic in the $\mathcal N(0,I)$ gauge); $q_\phi(u\mid x)>0$ on $\operatorname{supp}\pi^\star(\cdot\mid x)$.

### 5.4′ Non-degeneracy conditions (SHALL; verified by T-2′)

(i) Each $f^i_\psi$ is $C^1$ with $\partial f^i_\psi/\partial u_i\ge c>0$ **and sign constant across $pa_i$** (the orientation condition that makes Thm 7.1′ applicable; its violation is exactly the E4c witness); (ii) full-support exogenous density (automatic in the fixed gauge); (iii) the evidence map has the coarea rank condition of Thm 3.1′. All are verified at initialization and after each checkpoint.

---

## 6. Training protocol — normative

### 6.1′ Phase I: corpus pretraining

**Full observation + invertible model (the default path).** The model-implied joint has the **exact** change-of-variables likelihood (no ELBO needed):
$$\mathcal{J}_1(\omega,\psi)=-\frac1n\sum_i\Big[\log\pi_\omega\big(u^{(i)}\big)+\log\big|\!\det J_{F_\psi}\big(u^{(i)}\big)\big|\Big],\qquad u^{(i)}=F_\psi^{-1}\big(x^{(i)}\big),$$
with triangular $J_{F_\psi}$ (identity diagonal under `ANM`), so $\log\lvert\det J\rvert$ is $O(d)$. *Audit: E9(i) verifies this equals the analytic Gaussian joint log-density to 0.0.*

**Partial observation or observation noise.** With an explicit noise model $p(x\mid u)$ (non-degenerate), minimize the ELBO with $q_\phi$ as variational posterior:
$$\mathcal{J}^{ELBO}_1=\mathbb{E}_{q_\phi(\mathbf u\mid x)}\big[\log p_{\omega,\psi}(x\mid\mathbf u)\big]-D_{KL}\big(q_\phi(\cdot\mid x)\,\big\|\,\pi_\omega\big).$$
**SHALL NOT** be used with a noiseless deterministic $p(x\mid u)$: the objective is $-\infty$ for every positive-variance $q_\phi$ (audit E9(iii): closed form $-\log(\varepsilon\sqrt{2\pi})-s^2/2\varepsilon^2\to-\infty$).

**Theorem 6.1′ (ELBO identity — unchanged in content, corrected in interpretation).** *$\log p_{\omega,\psi}(x)=\mathcal{J}^{ELBO}_1(x)+D_{KL}\big(q_\phi(\cdot\mid x)\,\big\|\,\pi_\omega(\cdot\mid x)\big)$.* (Audit: verified to $5.9\times10^{-14}$, E9(ii).) *Interpretation (binding):* the gap is the **amortization gap** to the model's own posterior. It is one of the two risk terms of Thm 8.1′; the **adequacy gap** (model ↔ truth) is certified separately by the identification regime (§7) and the holdout tests (T-5, T-7′).

### 6.2′ Phase II: counterfactual fine-tuning

With $\pi_\theta(\mathbf u\mid x)\propto\pi_\omega(\mathbf u)\,p_{\omega,\psi}(x\mid\mathbf u)$ the model-implied posterior (a point mass at $F_\psi^{-1}(x)$ in the invertible regime), minimize
$$\mathcal{J}_2=\mathcal{J}_1+\lambda_1\,\mathrm{MMD}^2_k\!\big(\hat P^{do}_\theta,P^{do}_{D}\big)
+\lambda_2\,\mathbb{E}_x\,\mathcal{W}_1\!\big(q_\phi(\cdot\mid x),\pi_\theta(\cdot\mid x)\big)
+\lambda_3\,\mathbb{E}_{x}\big\lVert F_\psi\big(x,E_\phi(x),x_{\mathbf A}\big)-x\big\rVert_\infty^{2},$$
where the $\lambda_3$ term is the **INV-1′ cycle loss** (v1's identity-intervention regularizer was vacuous under the copy construction). In the invertible regime $\lambda_2$ is computed exactly as $\mathbb{E}_x\lVert E_\phi(x)-F_\psi^{-1}(x)\rVert_1$ — no sampling. Kernel $k$ characteristic (RBF, ≥3 bandwidths). Defaults: $\lambda_1=1.0,\lambda_2=0.5,\lambda_3=10.0$; MMD unbiased; $\mathcal W_1$ for the *training* term at $K=256$ is permitted, certification uses §9.3′ budgets.

**Normative schedule.** Phase I: Adam, lr $3\times10^{-4}$, cosine decay, ≥200k steps or plateau (patience 20k). Phase II: lr $1\times10^{-4}$, $\lambda$'s ramped linearly over the first 10% of fine-tune steps; early stop on validation $\mathcal{J}_2$.

### 6.3′ Phase II existence condition (regime-based)

The E-4 flag is emitted by the **identification regime classifier T-4′**, not by the mere absence of interventional data. With a known graph, a point-identified mechanism class (`ANM`/`TRANSPORT`), and in-support interventions, phase II MAY run with $\lambda_1=0$ and still serve **point** counterfactuals (Thm 7.1′). Partial-identification envelopes are required iff T-4′ reports: graph ambiguity (E-4a), `GENERAL` mechanisms (E-4c), atomic conditionals, or out-of-support interventions (E-4b).

---

## 7. Identifiability theory (rebuilt)

**Setting.** Ground truth $\mathcal M$ is a recursive Markovian SCM over a known candidate graph $G$, each node carrying **one scalar** exogenous parent, each mechanism $v_i=h_i(pa_i,u_i)$ **strictly monotone in $u_i$ with orientation (sign) independent of $pa_i$**, and all conditionals $P(v_i\mid pa_i)$ atomless. `ANM` mechanisms (with positive noise coefficient) are the special case $h_i=g_i(pa_i)+u_i$.

**Lemma 7.5′ (Monotone transport / gauge invariance).** *For scalar noise, the monotone mechanism pushing $P_{U_i}$ to $P(v_i\mid pa_i)$ is the unique monotone transport $h_i(pa,\cdot)=Q_{v_i\mid pa}\circ F_{U_i}$ (increasing) or $Q_{v_i\mid pa}\circ(1-F_{U_i})$ (decreasing). Consequently the pairwise counterfactual map $h_i(pa',\cdot)\circ h_i(pa,\cdot)^{-1}=Q_{v_i\mid pa'}\circ Q_{v_i\mid pa}^{-1}$ is independent of the base measure $P_{U_i}$.* (Audit: E4(a), invariance error 0.0 across a Gaussian↔logistic gauge change.)

**Theorem 7.1′ (Identification under monotone scalar coupling, known graph).** *Under the Setting, for every query with evidence $\mathbf X=x$ and intervention $do(\mathbf A{:=}a)$ such that every conditional $P(v_i\mid pa_i^a)$ evaluated by the recursion below is evaluated at a parent configuration within the support of the factual law (in particular, each intervened value lies in the support of the corresponding factual parent law), the counterfactual $P(\mathbf V_a\mid \mathbf X=x)$ is uniquely determined by the observational law $P_{\mathbf V}$ and $G$. It is computable by the counterfactual recursion $\Phi_a$ acting on the factual vector:*
$$\begin{aligned}
V_i^{a}&=V_i && v_i\notin de(\mathbf A)\ \text{(factual copy)},\\
V_i^{a}&=Q_{v_i\mid pa_i^{a}}\!\big(F_{v_i\mid pa_i}(V_i)\big) && v_i\in de(\mathbf A),\ \text{in topological order},
\end{aligned}$$
*where $pa_i^a$ are the counterfactual parent values (intervened or recursively recomputed) and $pa_i$ the factual ones; and $P(\mathbf V_a\in\cdot\mid \mathbf X=x)=P\big(\Phi_a(\mathbf V)\in\cdot\mid \mathbf X=x\big)$ with the last conditional taken under the observational law.*

*Proof.* By Lemma 7.5′, $h_i(pa,\cdot)=Q_{v_i\mid pa}\circ m_i$ with $m_i\in\{F_{U_i},1-F_{U_i}\}$ **independent of $pa$** (the interface). The factual value satisfies $m_i(u_i)=F_{v_i\mid pa_i}(V_i)$ (both orientations give this identity), so the counterfactual value $h_i(pa_i^{a},u_i)=Q_{v_i\mid pa_i^a}(m_i(u_i))=Q_{v_i\mid pa_i^a}(F_{v_i\mid pa_i}(V_i))$ — an expression purely in conditional CDFs, hence identified and gauge-invariant. Non-descendants copy because their mechanisms and noises are untouched and none of their ancestors changed. Induction over the topological order composes the recursion; conditioning on evidence is a conditional of the identified joint. Every ingredient ($Q_{v_i\mid pa}$, $F_{v_i\mid pa}$, $P(\mathbf V\mid\mathbf X=x)$, $G$) is a function of $P_{\mathbf V}$ and $G$ alone. $\blacksquare$

*Audit:* E2 (recursion ≡ AAP to $8.9\times10^{-16}$ on a nonlinear ANM with partial evidence); E4(a) (gauge invariance); E4(b) (the linear-Gaussian case: exactly one parameter set matches the joint — **contradicting v1's Remark 7.3**, which had declared this regime non-identifiable).

**Corollary 7.1′a (linear-Gaussian rescue).** *With $G$ known, linear-Gaussian SCMs are point-identified from the observational law (the covariance factorization is injective on the recursive parameterization); no E-4 flag is warranted on Gaussianity grounds.* (Audit E4(b).)

**Theorem 7.2′ (Graph identification).** *If $G$ is unknown:* (i) interventional batches identify the edge structure (Markov-equivalent graphs differ in interventional law — audit E4(b): $N(1.6,1)$ vs $N(0,1.64)$); (ii) from observational data alone, $G$ is identified under additive-noise conditions (non-Gaussian noise or nonlinear mechanisms; Peters–Mooij–Janzing–Schölkopf 2014), up to the stated equivalences; (iii) observational data alone with all-linear-Gaussian edges identifies $G$ only up to the Markov equivalence class ⇒ **E-4a** (serve the equivalence-class envelope).

**Lemma 7.3′ (Root constant-shift quotient).** *The root split $v_1=c+u_1$ is identified only up to the additive constant; the shift is counterfactually inert (it cancels in every abduction because $u_1$ enters the rest of the network only through the observed $v_1$).* (Audit E13: max counterfactual difference 0.0. v1's Thm 7.1 base case claimed full identification — false but harmless.)

**Theorem 7.4′ (Identification frontier — the E-4 regimes).** *Point identification fails iff (at least one of):*
1. **Graph ambiguity** — $G$ known only up to Markov equivalence (E-4a);
2. **Parent-dependent noise interface** — mechanisms not covered by Thm 7.1′ (non-monotone, orientation flipping, or multi-dimensional noise per node) (E-4c);
3. **Atomic conditionals** — level-set ties make the quantile interface non-canonical;
4. **Out-of-support interventions** — $a$ outside the factual parent support: the mechanism value $h_i(a,\cdot)$ is an extrapolation, not an identified object (E-4b).

*Witness for regime 2 (machine-checked, E4c):* two SCMs agreeing on the observational law **and on every interventional law**, with counterfactuals differing by $0.749$ across the interface regime boundary. This witness is normative as adversarial test **T-8′**. In all E-4 regimes the system SHALL serve partial-identification envelopes (§11.1), never point answers.

**Corollary 7.2′ (Learned-model guarantee).** *Under Thm 7.1′ conditions, a model class containing the truth (`ANM`/`TRANSPORT`) and phase-I consistency ($\mathcal{J}_1\to$ population optimum) imply $F_\psi$ converges to the true counterfactual operator, hence $\mathcal{R}_{cf}\to0$ jointly with amortization consistency (Thm 8.1′).*

---

## 8. Generalization and stability

**Assumptions for §8 (H′).** (H1′) $\mathcal X\subset[-B,B]^{d_x}$ compact and $\ell$ bounded by $M$, $L_\ell$-Lipschitz in its first argument (squared loss admissible **on the compact domain only** — v1's default conflicted with its own assumptions); (H2′) $u\mapsto F_\psi(x,u,a)$ is $L_F$-Lipschitz, uniformly over $(x,a,\psi)$ in the class; (H3′) $\mathcal U$ has diameter $\Delta$; (H4′) query distribution $\nu$ fixed.

### 8.1 Risk decomposition (corrected)

**Theorem 8.1′ (Two-term decomposition: abduction error + simulator error).** *Let $g_\Theta(x)=\mathcal{W}_1\big(q_\phi(\cdot\mid x),\pi^\star(\cdot\mid x)\big)$ and $h_\Theta(x,a)=\mathbb{E}_{u\sim\pi^\star(\cdot\mid x)}\,\ell\big(F_\psi(x,u,a),F^\star_a(x,u)\big)$. Then*
$$\mathcal{R}_{cf}(\Theta)\;\le\;L_F\,\mathbb{E}_{x}\,g_\Theta(x)\;+\;\mathbb{E}_{(x,a)}\,h_\Theta(x,a).$$

*Proof.* Per query, $\mathcal W_1\big((F_\psi)_\#q_\phi,(F^\star_a)_\#\pi^\star\big)\le\mathcal W_1\big((F_\psi)_\#q_\phi,(F_\psi)_\#\pi^\star\big)+\mathcal W_1\big((F_\psi)_\#\pi^\star,(F^\star_a)_\#\pi^\star\big)$. First term: couple $(u,u')$ optimally for $\mathcal W_1(q_\phi,\pi^\star)$; $\mathbb E\lVert F_\psi(x,u,a)-F_\psi(x,u',a)\rVert\le L_F\mathbb E\lVert u-u'\rVert=L_F\,\mathcal W_1(q_\phi,\pi^\star)$ (h Lipschitz, Jensen). Second term: the identity coupling gives $\le\mathbb E_{u\sim\pi^\star}\ell(F_\psi(x,u,a),F^\star_a(x,u))$ directly. Expectation over $(x,a)\sim\nu$. $\blacksquare$

*The special case $F_\psi=F^\star$ recovers v1's (false as stated) one-term bound; v1's proof silently coupled $u\sim q_\phi$ against a risk that drew $u\sim\pi^\star$.* (Audit: E5 — two-term bound 0.1776 ≥ risk 0.1188; with exact simulator equality is exact: $0.0954=0.0954$; v1 one-term bound violated by 0.023.)

### 8.2 Finite-sample guarantee (corrected)

**Theorem 8.2′.** *With probability at least $1-\delta$ over the corpus, simultaneously for all $\Theta$ in the class:*
$$\mathbb{E}_\nu\,\mathcal{R}_{cf}(\Theta)\;\le\;L_F\Big(\hat{\mathbb{E}}_n\,g_\Theta+2\,\mathfrak{R}_n(\mathcal{G})+\Delta\sqrt{\tfrac{\log(4/\delta)}{2n}}\Big)\;+\;\Big(\hat{\mathbb{E}}_n\,h_\Theta+2\,\mathfrak{R}_n(\mathcal{H})+M\sqrt{\tfrac{\log(4/\delta)}{2n}}\Big),$$
*where $\mathcal{G}=\{g_\Theta\}$, $\mathcal{H}=\{h_\Theta\}$, $\hat{\mathbb E}_n$ is the empirical mean, and $\mathfrak R_n$ the empirical Rademacher complexity.*

*Proof.* (1) $0\le g_\Theta\le\Delta$, $0\le h_\Theta\le M$; swapping one corpus point changes each empirical mean by at most $\Delta/n$ resp. $M/n$, and the same holds for $\sup_\Theta$ of the deviations. (2) McDiarmid at level $\delta/2$ per class: $P\big(\sup_\Theta(\mathbb E-\hat{\mathbb E}_n)g\ge t_g+2\mathfrak{R}_n(\mathcal G)\big)\le\delta/2$ with $t_g=\Delta\sqrt{\log(4/\delta)/2n}$ (symmetrization gives $\mathbb E\sup\le 2\mathfrak R_n$; concentration around it via McDiarmid on the sup-statistic), likewise for $\mathcal H$ with $t_h=M\sqrt{\log(4/\delta)/2n}$. (3) Union bound over the two classes; combine with Thm 8.1′. $\blacksquare$

*The empirical terms $\hat{\mathbb E}_n g_\Theta$ and $\hat{\mathbb E}_n h_\Theta$ are essential: v1's formula omitted them and is deterministically false (audit E6(a): true risk $M/2$ vs bound $0.004M$ at $n=10^6$ with $\mathfrak R_n(\mathcal H)=0$). Also $g_\Theta$ now compares against $\pi^\star$ (truth), not the model posterior — the two gaps are kept separate.* (Audit: E6(b) — the corrected bound's coverage is 1.0000 over 5000 trials at nominal 0.95.)

**Corollary 8.2a (rate).** For classes of VC-subgraph dimension $d_{VC}$ with log-covering growth, $\mathfrak{R}_n=O(\sqrt{d_{VC}/n})$: excess counterfactual risk decays as $O(n^{-1/2})$ with explicit constants $L_F\Delta$ and $M$. *(unchanged from v1 — standard and correct)*

### 8.3 Fine-tuning convergence (unchanged — verified exactly)

**Theorem 8.3 (Convergence of phase II).** *Let $\mathcal{J}_2$ be $L$-smooth and satisfy the Polyak–Łojasiewicz inequality $\lVert\nabla\mathcal{J}_2\rVert^2\ge2\mu(\mathcal{J}_2-\mathcal{J}_2^\star)$ in the fine-tune basin. Gradient descent with step $\eta\le1/L$ achieves*
$$\mathcal{J}_2(\Theta_T)-\mathcal{J}_2^\star\;\le\;(1-\mu\eta)^{T}\,\big(\mathcal{J}_2(\Theta_0)-\mathcal{J}_2^\star\big).$$

*Proof.* (as v1, and it is correct): smoothness gives $\mathcal{J}_2(\Theta_{t+1})\le\mathcal{J}_2(\Theta_t)-\tfrac{\eta}{2}\lVert\nabla\mathcal{J}_2(\Theta_t)\rVert^2$ for $\eta\le1/L$; PL converts the gradient norm into a contraction with factor $1-\mu\eta$; iterate. $\blacksquare$ (Audit E7: envelope violated 0 times; step-size condition load-bearing: $\eta=2.05/L$ diverges; PL is a genuine restriction — a saddle point stalls at $\mathcal J=0.5$ forever.)

*Normative consequence (T-6′):* phase II SHALL declare convergence when the monitored ratio $\big(\mathcal{J}_2(\Theta_t)-\hat{\mathcal{J}}_2^{\star}\big)/\big(\mathcal{J}_2(\Theta_0)-\hat{\mathcal{J}}_2^{\star}\big)$ falls below the $(1-\hat\mu\hat\eta)^T$ envelope, with $(\hat\mu,\hat L)$ from a sliding-window log-linear fit (slope $/2$ for quadratic-like basins — audit E7 recovers $\hat\mu=0.4000$ vs true $0.4$) and $\hat{\mathcal{J}}_2^\star$ a **lower-bound estimator** (running infimum of the monitor extrapolated by the fitted PL slope; duality gap where available). Failure for 3 consecutive windows triggers E-3. *(v1's monitor was unimplementable: $\mathcal J_2^\star$ is unknown in production.)*

### 8.4 (v1 Lemma 8.4 — REMOVED)

The claim $\mathcal W_1\le C_{\Delta,\kappa}\sqrt{\mathrm{MMD}^2}$ with a constant depending only on the domain diameter and $\lvert k\rvert_\infty$ is **false** (audit E8: with $\Delta=4$, $\lvert k\rvert_\infty=1$ fixed, $W_1/\sqrt{\mathrm{MMD}^2}$ reaches 100.02 at bandwidth $\sigma=100$ and diverges as $\sigma\to\infty$). It is replaced by the **measured domination protocol** of §9.3′: wherever a $\mathcal W_1\!\to\!\mathrm{MMD}$ conversion is operationally needed, the constant SHALL be measured on the deployed kernel and domain and reported with its own confidence interval; certification paths use $\mathcal W_1$ directly.

---

## 9. Verification and validation (normative)

### 9.1′ Test suite

| ID | Test | Method | Pass criterion |
|---|---|---|---|
| T-1′ | INV-1′, INV-2, INV-3/3′, INV-4 | property-based, 10k random $(x,a)$ incl. factual-consistent interventions | $\le\varepsilon_{cons},\varepsilon_{comp},\varepsilon_{cut}$; positivity by density floor |
| T-2′ | Non-degeneracy §5.4′ incl. **orientation consistency** | analytic Jacobian + sign of $\partial f/\partial u$ across parent grid, 1k inputs | $\det J>10^{-8}$; $\partial f/\partial u\ge c>0$; sign constant in $pa$ |
| T-3′ | Abduction discrepancy vs analytic posteriors | exact per-coordinate sorted $\mathcal W_1$ (1-D: $O(K\log K)$, zero entropic bias) + bootstrap bias correction; debiased Sinkhorn only for $d_u>1$; $K$ by power formula; report estimator SD and solver residual | $\le\varepsilon_w$ **at 95% power** |
| T-4′ | Identification-regime classifier | (a) $G$ provenance: known / learned-with-status; (b) mechanism class declaration + T-2′ orientation; (c) Markov-equivalence check if $G$ learned; (d) support coverage of queried $a$ | regime field = `POINT` iff 7.1′ conditions hold; else E-4a/b/c flags |
| T-5 | Counterfactual holdout | synthetic SCMs with known ground truth: moment + distributional error of $\hat P^{cf}$, incl. **evidence-dependent** queries (audit E1 lesson) | MMD $\le\varepsilon_{mmd}$; mean abs. error $\le\varepsilon_{mom}$ |
| T-6′ | Rate conformance | sliding-window $(\hat\mu,\hat L,\hat{\mathcal J}^\star)$ fit vs Thm 8.3 envelope | within predicted envelope for 3 windows |
| **T-7′** | **Amortized ↔ analytic agreement** | compute the counterfactual twice: (i) the amortized NAAP path (4.1); (ii) the compiled quantile recursion $\Phi_a$ from the learned conditionals $\{F_{v_i\mid pa_i},Q_{v_i\mid pa_i}\}$ (Thm 7.1′) | $\mathcal W_1\le\varepsilon_{agree}$ on 1k queries per regime |
| **T-8′** | **Identification witness (adversarial)** | re-run the E4c witness construction against the deployed mechanism class; verify the class cannot express parent-dependent interfaces (T-2′) and that the witness pair is correctly separated into different regimes | witness rejected ⇒ class is in the identified regime |

### 9.2′ Validation gate

A build SHALL NOT be promoted unless T-1′–T-5 and T-7′ pass at the §9.3′ thresholds **and** the computed Thm 8.2′ bound (with measured $\mathfrak R_n$ from ≥ 512 Monte Carlo replicates — v1's 64 leaves ~12.5% relative SE on the complexity estimate itself) certifies $\mathcal R_{cf}\le\varepsilon_{risk}$, **and** T-4′ reports the regime for every served query class.

### 9.3′ Default tolerances (power-matched; SHALL be tightened per deployment)

$\varepsilon_{cons}=10^{-3}$, $\varepsilon_{comp}=10^{-3}$, $\varepsilon_{cut}=$ HSIC $10^{-2}$, $\varepsilon_{w}=5\times10^{-2}$, $\varepsilon_{mmd}=5\times10^{-3}$ (unbiased, RBF median heuristic), $\varepsilon_{mom}=10^{-2}$, $\varepsilon_{risk}=0.1$, $\varepsilon_{agree}=2\times10^{-2}$, all at 95% confidence.

**Estimator power mandates (audit E10).** The two-sample empirical $\mathcal W_1$ carries upward bias $\approx+0.04$ and SD $\approx0.036$ at $K=512$ — jointly equal to $\varepsilon_w$ itself; v1's $K=256$ is worse. Therefore: (i) certification SHALL use the exact sorted 1-D $\mathcal W_1$ per coordinate (max over coordinates) with bootstrap bias correction; (ii) the certification budget SHALL satisfy $\text{bias}(K)+1.645\,SD(K)\le\varepsilon_w$ (audit calibration for the null-pass direction: $0.048$ at $K=2048$ — marginal; $0.027$ at $K=8192$ — comfortable, with bias correction); (iii) any entropic solver SHALL report its residual (at $\varepsilon=0.01$, $>1000$ iterations are required — at 200 the estimate is silently halved); (iv) every reported discrepancy SHALL carry its SD.

**Measured domination constants (replaces Lemma 8.4).** Any $\mathcal W_1\!\to\!\mathrm{MMD}$ conversion SHALL cite a constant measured on the deployed kernel and domain, with CI, recorded with the model checkpoint.

---

## 10. Production specification

### 10.1′ Data contract

Phase I input: i.i.d. observational samples, schema $(x\in\mathbb R^{d_x})$; row-level validation: finite, $\lVert x\rVert_\infty\le B_x$, no missingness (or missingness indicators modeled as explicit nodes). **Required metadata:**
- **`graph`**: the DAG $G$ over the schema (edge list), plus provenance: `KNOWN` (expert), `LEARNED` (+ method + equivalence class size), `LEARNED_DO` (+ interventional coverage);
- **`mechanism_class`**: one of `ANM | TRANSPORT | GENERAL` (§5.1′ C2′);
- **`support`**: per-variable empirical support ranges (drives E-4b extrapolation flags);
- **`observation_completeness`**: full / partial / noisy (selects the §6.1′ objective and the C1 mode).
*(v1's schema carried an unused weight field $w$ — removed.)* Phase II input: intervention batches $(x,a,do\text{-}site)$; $a$ SHALL be clipped to $\mathcal A$ and flagged E-4b when outside `support`.

### 10.2′ Serving contract

`counterfactual(x, a)` SHALL return within latency budget $L$: particle set (256 default, extensible to $K\le4096$) plus sufficient statistics (mean, covariance) **plus the regime field** (`POINT` or envelope type). Errors: **E-1** input violation (reject); **E-2** Jacobian degeneracy (reject + T-2′ alert); **E-3** optimization anomaly (fail-closed); **E-4a** graph ambiguity (serve equivalence-class envelope); **E-4b** out-of-support intervention (serve extrapolation envelope with declared assumptions); **E-4c** `GENERAL` mechanism class (serve coupling-ambiguity envelope); **E-5** posterior collapse detected by $\mathcal W_1$ drift monitor (retrain trigger).

### 10.3 Monitoring

Online: abduction discrepancy $\mathcal W_1$ on a scored reference batch (alarm at $2\times$ T-3′ threshold); INV-1′ spot checks (1k queries/hour); T-7′ continuous amortized-vs-analytic agreement; data drift in $P_{\mathbf X}$ (MMD alarm); calibration of interventional marginals. All metrics SHALL be versioned with the model checkpoint.

---

## 11. Sanctioned research directions (non-normative)

1. **Partial identification envelopes (E-4 regimes).** Optimal-transport bounds: the counterfactual law lies in the Fréchet class of couplings of $(P_{\mathbf V}, P_{\mathbf V_a})$ consistent with the ambiguity set (graph equivalence class, interface class, support); output = certified interval. (Fréchet–Hoeffding margins are the 1-D special case.)
2. **Counterfactual data augmentation.** Use $\hat P^{cf}$ as a simulator to generate label-preserving counterfactual corpora; risk controlled by Thm 8.1′ (both terms now certified).
3. **Hybrid symbolic–sub-symbolic.** Compile known mechanisms ($\psi$ frozen) and learn only residual mechanisms; preserves Thm 3.1′ exactly for the compiled part.
4. **Active intervention acquisition.** Choose $a$ to minimize the Thm 8.2′ bound (Bayes-optimal experimental design on $\mathfrak R_n(\mathcal G)$ and $\mathfrak R_n(\mathcal H)$).
5. **Learned exogenous priors** in the `GENERAL` class (gauge theory of §7: when and how the gauge can be fixed from data).

---

## 12. Normative validation suite (binding)

**Every theorem in this specification SHALL have a passing numerical regression experiment before any release.** The following suite is normative; results SHALL be recorded with seeds, sample sizes, estimator SDs, and pass/fail per criterion (reference implementation: `validation/run_experiments.py`, `validation/run_experiments2.py`).

| ID | Validates | Experiment (audit reference) | Pass criterion |
|---|---|---|---|
| V-1 | Thm 3.1′ (AAP soundness), incl. evidence-dependent queries | E1, E2 | analytic moment match within 2 MC-SE; pathwise recursion error $<10^{-12}$; literal-v1-formula divergence ($\mathcal W_1\approx0.53$) **must be reproduced as a negative control** |
| V-2 | Def 4.2′ / Prop 4.3′ / Thm 8.1′ | E3, E5 | v1 failure modes reproduced as negative controls; two-term bound holds on perturbed-model ensembles; equality case exact |
| V-3 | Thm 7.1′, 7.2′, 7.3′, 7.4′, Lemma 7.5′ | E4(a,b,c), E13, E2 | gauge invariance to $10^{-12}$; graph-flip divergence reproduced; witness pair (identical laws, counterfactuals differ) reproduced with $\lvert\Delta\rvert>0.5$; root-shift inertness $=0$ |
| V-4 | Thm 8.2′ | E6, E6b′ | composed two-class coverage $\ge1-\delta$ over ≥5000 trials; v1-formula counterexample reproduced as negative control |
| V-5 | Thm 8.3 | E7 | envelope violation count 0; divergence at $\eta>2/L$; PL-necessity saddle control |
| V-6 | Thm 6.1′, §6.1′ objectives | E9 | ELBO identity to $<10^{-10}$ (log-space quadrature); CoV likelihood ≡ analytic; degeneracy control diverges |
| V-7 | §9.3′ estimator mandates | E10 | certification-power budgets met; solver-residual reporting active |
| V-8 | INV-1′, INV-3/3′ | E11, E12 | INV-1′ detects injected simulator error monotonically; INV-1(v1) vacuity reproduced as negative control; leak detection active |
| V-9 | Appendix B replication | E1 | v1's published numbers reproduced within 2 SE |

---

## References

1. Pearl, J. *Causality*, 2nd ed., Cambridge, 2009 (AAP semantics; axioms A1–A3; twin networks).
2. Peters, J., Mooij, J., Janzing, D., Schölkopf, B. "Causal Discovery with Continuous Additive Noise Models," *JMLR* 15:2009–2053, 2014 (graph identification; Thm 7.2′).
3. Sriperumbudur, B., Gretton, A., Fukumizu, K., Schölkopf, B., Lanckriet, G. "On the empirical estimation of integral probability metrics," *Electronic J. Statistics* 6:1550–1599, 2012 (IPM relations — topological, not the quantitative modulus v1's Lemma 8.4 claimed).
4. Bartlett, P., Mendelson, S. "Rademacher and Gaussian complexities," *JMLR* 3:463–482, 2002.
5. Karimi, H., Nutini, J., Schmidt, M. "Linear convergence of gradient and proximal-gradient methods under the Polyak–Łojasiewicz condition," *ECML-PKDD*, 2016.
6. Khemakhem, I., et al. "Variational autoencoders and nonlinear ICA," *AISTATS*, 2020.
7. Villani, C. *Optimal Transport: Old and New*, Springer, 2009 (monotone transports; §7 machinery).
8. Santambrogio, F. *Optimal Transport for Applied Mathematicians*, Birkhäuser, 2015 (1-D monotone rearrangement, quantile couplings).

---

## Appendix A — v1.0 audit disposition (summary)

| v1 component | Verdict | Disposition in v2.0 |
|---|---|---|
| Def 2.1, A1–A3 | ✅ | kept |
| Def 2.2 formula | ❌ | Def 2.2′ (U-space conditioning) |
| Thm 3.1 statement / proof | ✅ / ⚠️ | kept / coarea-based proof |
| Def 4.2, Prop 4.3 | ❌ / ❌ | Def 4.2′, Prop 4.3′ |
| §5 C1, C2, C3, INV-1, INV-3 | ⚠️/🔴/⚠️/❌/⚠️ | C1a/C1b split, C2′ classes, C3′ gauge, INV-1′, INV-3′ |
| §6 J₁ ELBO, Thm 6.1 | ❌ (ill-posed) / ✅ | dual objective / kept + corrected interpretation |
| §7 Thm 7.1, Cor 7.2, Remark 7.3 | ⚠️ / ⚠️ / ❌ | Thms 7.1′–7.4′, Lemma 7.3′, 7.5′ |
| §8 Thm 8.1, 8.2, Cor 8.2a, Thm 8.3, Lemma 8.4 | ❌ / ❌ / ✅ / ✅ / ❌ | 8.1′, 8.2′, kept, kept + J\* estimator, removed |
| §9 T-1..T-6 | ⚠️ | T-1′..T-8′, power-matched thresholds |
| §10 data contract | 🔴 | 10.1′ (G, class, support, completeness) |
| Appendix A record | ✅ numbers / ❌ coverage | V-1..V-9 suite |

## Appendix B — Numerical validation record (this release, seeds fixed)

Ground truth for V-1 replication: $U_1,U_2\sim\mathcal N(0,1)$ i.i.d., $X:=U_1$, $Y:=2X+U_2$; query $Y_{do(X:=1.5)}$; $n=4\times10^6$. MC mean $3.00058$ (target 3), var $1.00037$ (target 1); evidence-dependent query $(X,Y)=(0.7,2.5)$: point counterfactual $4.100000$ reproduced exactly. Nonlinear partial-evidence suite (E2): AAP = twin-network = quantile recursion ($8.9\times10^{-16}$). Identification suite (E4): gauge invariance $0.0$; linear-Gaussian uniqueness (exactly 1 matching parameter set); witness disagreement $0.749$. Risk suite (E3/E5): v1 violations $0.25$ and $0.023$; corrected two-term bound $0.1776\ge0.1188$, equality case exact. PAC suite (E6): v1 formula violated deterministically ($0.5>0.0041$); corrected coverage $1.0000$ (5000 trials). PL suite (E7): zero envelope violations; recovered $\hat\mu=0.4000$. ELBO suite (E9): identity $5.9\times10^{-14}$; CoV log-likelihood error $0.0$. Estimator suite (E10): bias/SD/power quantified. Invariant suite (E11/E12): INV-1′ sensitivity monotone; INV-1(v1) vacuity confirmed. Full record: `validation/RESULTS.md`.

**Result: every theorem of CFIM-SPEC v2.0 is mechanically validated, including negative controls that reproduce each v1 failure.**

---

*End of CFIM-SPEC v2.0.*
