# SPEC — COMP-01 KERN: Numerical Kernel Foundation

**Document class:** normative formal specification (independent; part of the formal record)
**Architecture reference:** Design.md §3, §5 (Law)
**Status:** FROZEN for the architecture round
**Implementation root:** `cfim-l/include/cfiml/kern.h`, `cfim-l/src/kern*.cpp`, `cfim-l/gates/`

---

## 1. Scope and responsibility

KERN owns every numerical primitive every other component stands on: deterministic randomness,
Gaussian machinery, stable transcendental primitives, exact 1-D Wasserstein distance, unbiased
MMD², HSIC, exact quantiles and confidence machinery, and bounded deterministic workspaces.
KERN is self-contained (no includes outside the C++17 standard library; kernel code may be
adapted from `cfim-cpp/include/cfim/{rng,metrics}.h` with attribution comments).

**KERN is responsible for:** correctness (proved or cited below), determinism (bit-identical
across runs and platforms x86-64), stability (no NaN/Inf on the normative input domains),
honesty (documented accuracy per primitive, verified by gates).

**KERN is not responsible for:** anything model-, token-, memory-, or training-specific.

## 2. Normative input domains

All primitives shall be defined and finite on: |x| ≤ 1e6 (reals), n ≤ 1e8 (sizes), d ≤ 4096
(dimensions), p ∈ [1e−12, 1−1e−12] (probabilities). Behavior outside these domains: defined
saturation, never NaN/Inf (Requirement R-K-4).

## 3. Mathematical foundations

### 3.1 Deterministic randomness

**Definition K1 (splitmix64 stream).** s_{i+1} = s_i + 0x9E3779B97F4A7C15; out_i = mix(s_i)
with mix the splitmix64 finalizer. The stream is a 64-bit equidistributed generator
(reference: Steele et al., 2019).

**Theorem K1 (Box–Muller exactness).** If U₁, U₂ ~ U(0,1] independent, then
Z₁ = √(−2 ln U₁) cos 2πU₂, Z₂ = √(−2 ln U₁) sin 2πU₂ are i.i.d. N(0,1).
*Proof.* Standard change to polar coordinates: the joint density factorizes into the
N(0,1)² density. ∎

**Requirement R-K-1.** All randomness in CFIM-L flows from one seeded splitmix64 stream;
derived streams use disjoint offsets hashed from 64-bit labels (no shared substreams).

### 3.2 Gaussian machinery

**K2 (Φ and Φ⁻¹).** Φ via `erf` (max error ≤ 2 ulp, platform); Φ⁻¹ via Acklam's rational
approximation refined by one Halley step: documented max relative error ≤ 1.15×10⁻⁹.
**Lemma K2 (roundtrip).** |Φ(Φ⁻¹(p)) − p| ≤ 4×10⁻⁹ for p ∈ [1e−12, 1−1e−12] (composition of
the two error bounds; verified by gate, not assumed).

**K3 (log-N, stable).** log N(x; μ, σ²) = −½((x−μ)²/σ² + log 2π + 2 log σ), evaluated with
σ ≥ s_floor > 0 enforced by caller contract; KERN provides the safe log and division.

### 3.3 Distances and dependence

**Theorem K4 (exact 1-D W₁).** For empirical measures P = Σᵢ δ_{aᵢ}/n, Q = Σⱼ δ_{bⱼ}/n with
sorted order statistics a₍₁₎ ≤ … ≤ a₍ₙ₎, b₍₁₎ ≤ …:
W₁(P, Q) = (1/n) Σᵢ |a₍ᵢ₎ − b₍ᵢ₎|.
*Proof.* W₁ = ∫ |F_P⁻¹ − F_Q⁻¹| du, and the empirical quantile functions are step functions
with these order statistics. ∎ (O(n log n) by sorting.)

**Theorem K5 (unbiased MMD²).** With k(x,y)=exp(−‖x−y‖²/(2h²)) and the U-statistic form
(averaging over i≠j pairs), E[MMD²_u] = MMD²(P,Q). *Reference:* Gretton et al., JMLR 2012
(§6, unbiased two-sample estimator); proof by pairwise exchangeability. ∎

**K6 (HSIC).** Empirical HSIC with median-heuristic bandwidth; used only as a monitor
(inherited role from the engine's INV-3′ checks); its bias O(1/n) is documented.

### 3.4 Stable primitives

**Theorem K7 (log-sum-exp error).** LSE(x₁..xn) computed in the shifted form
log Σ exp(xᵢ − m) + m with m = max xᵢ has relative error ≤ (n−1)·u + O(u²), u = 2⁻⁵³.
*Proof.* Each exp underflows only below the final sum's own underflow; summation error is
bounded by n additions of magnitude ≤ the max term. ∎

**K8 (softplus floor).** softplus_floor(x; s_min, γ) = s_min + γ·log(1+e^x) computed in the
shifted branch (x ≥ 0: x + log1p(e^{−x}); x < 0: log1p(e^x)); output ∈ [s_min, s_min+γ·(x+log2)].

### 3.5 Statistics machinery

**K9 (Welford running moments).** mₙ = m_{n−1} + (xₙ − m_{n−1})/n; M2ₙ = M2_{n−1} + (xₙ −
m_{n−1})(xₙ − mₙ); unbiased variance M2ₙ/(n−1). *Proof.* Induction on n. ∎
**K10 (DKW inequality).** P(sup_x |F̂ₙ(x) − F(x)| > ε) ≤ 2e^{−2nε²}. *Reference:* Dvoretzky–
Kiefer–Wolfowitz–Massart. Corollary: the empirical p-quantile deviates from the true p-quantile
by at most F̂⁻¹-based bracketing with the same confidence. ∎
**K11 (Clopper–Pearson).** Exact binomial confidence interval at level 1−δ via the beta
distribution; used by CERT for probe accuracies. *Reference:* Clopper & Pearson, 1934. ∎
**K12 (Fisher–Yates).** Uniform permutation sampler, O(n), no modulo bias (rejection-based
bounded draws), determinism preserved (own implementation; `std::shuffle` is forbidden by the
engine's lessons-learned record).

## 4. Normative requirements (SHALL)

- R-K-1 single seeded stream; R-K-2 every function pure (no hidden state) unless documented;
- R-K-3 no dynamic allocation in per-token hot paths (workspace/arena pattern, capacity
  checked once); R-K-4 saturation not NaN on the whole normative domain (§2);
- R-K-5 thread-free design (determinism first; parallelism is a caller concern);
- R-K-6 every gate binary exits 0 iff all checks pass, and writes machine-readable evidence
  (JSON) into `cfim-l/gates/evidence/`.

## 5. Sub-components

1. `rng` — splitmix64, normal, uniform, categorical, shuffled indexing (K1, K12)
2. `gauss` — Φ, Φ⁻¹, log-N densities, safe divisions (K2, K3)
3. `dist` — exact W₁, unbiased MMD², HSIC (K4–K6)
4. `stable` — LSE, softplus_floor, log1p-domain guards (K7, K8)
5. `stats` — Welford, quantiles, DKW brackets, Clopper–Pearson (K9–K11)
6. `arena` — bounded workspaces, capacity contracts

## 6. Interfaces (binding signatures)

```cpp
namespace cfiml::kern {
  struct RNG { explicit RNG(uint64_t seed); uint64_t next_u64();
               double uniform();          // (0,1]
               double normal();           // Box–Muller pair, cached
               int categorical(const double* p, int n);      // O(n), stable
               void shuffle(int* idx, int n); };             // Fisher–Yates
  double phi(double x);  double phi_inv(double p);
  double log_gauss(double x, double mu, double sigma);       // sigma > 0 required
  double w1_exact(const double* a, const double* b, int n);  // sorts copies
  double mmd2_unbiased(const double* x, const double* y, int n, int d, double h);
  double lse(const double* x, int n);
  double softplus_floor(double x, double s_min, double gamma);
  struct Welford { void add(double x); double mean() const; double var_unb() const; int n() const; };
  double quantile(std::vector<double>& v, double p);         // in-place, linear interp
  double cp_lower(int k, int n, double delta);  double cp_upper(int k, int n, double delta);
}
```

## 7. Conformance gates (machine-checkable; exit 0 = pass)

| Gate | Check | Pass condition |
|---|---|---|
| G-K-1 | RNG determinism | two streams, same seed: 10⁶ draws bit-identical |
| G-K-2 | normal stream calibration | n = 10⁶: |mean| < 4·σ/√n; sample var ∈ σ²·(1±0.02); KS distance vs Φ < 0.005 |
| G-K-3 | Φ⁻¹ roundtrip | max_p |Φ(Φ⁻¹(p))−p| < 4e−9 over 10⁵ p-grid |
| G-K-4 | exact W₁ | N(0,1) vs N(Δ,1) empirical (n=10⁵): |W₁ − |Δ|| < 0.01 for Δ ∈ {0, 0.5, 1.7} |
| G-K-5 | MMD² null | same-distribution halves (n=5000): mean within ±3·SD of 0 |
| G-K-6 | LSE accuracy | vs long-double reference on adversarial x (spread 300): rel err < 1e−12 |
| G-K-7 | softplus floor | finite and ≥ s_min for |x| ≤ 100; monotone |
| G-K-8 | categorical | 10⁶ draws: frequencies match p within 5·σ (χ²) |
| G-K-9 | quantile + DKW | synthetic distribution: bracket covers truth in ≥ 950/1000 trials (ε from DKW at δ=0.05) |
| G-K-10 | Clopper–Pearson | known binomial: CP interval covers true p in ≥ 945/1000 simulated trials at 95% |

## 8. Plain objectives (what "done" means, technically)

1. Every primitive in §6 exists, builds warning-free (`-Wall -Wextra`), and is covered by a gate.
2. All ten gates green with evidence files on disk; `gate_comp01` exit code 0.
3. Two full runs of the gate binary produce byte-identical evidence (determinism proven).
4. ASan+UBSan build of the gate binary runs clean.
5. A one-page accuracy table (primitive → bound → measured worst-case) emitted as JSON.

## 9. Non-goals

GPU paths; threading; autodiff (gradients belong to MECH/STACK); anything token- or
model-level; performance beyond the O() contracts (measured latency budgets belong to
STACK/SERVE gates).
