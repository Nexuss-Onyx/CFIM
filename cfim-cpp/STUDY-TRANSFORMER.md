# STUDY: The Transformer Architecture — principle distilled for a rival design

Purpose of this document: understand what the transformer's core principle *is*, what it buys,
what it structurally cannot do, and extract the requirement list any rival core principle must
meet. Study, not imitation.

## 1. What problem is the transformer solving?

Model P(next token | all previous tokens) over arbitrarily long symbolic sequences, with:
- **no fixed connectivity** (the wiring must be chosen by the data, per input);
- **parallel training** (all positions supervised in one pass);
- **a mechanism simple enough to survive a billion parameters**.

## 2. The core principle (with the plumbing removed)

> **Attention = content-addressed soft routing.**
> Query q_t ("what am I looking for") · Key k_i ("what I contain") → weight w_ti ∝ exp(q·k/√d);
> output = Σ_i w_ti · v_i ("what I give"). The *data* chooses its own graph per sentence,
> differentiably.

The famous components are secondary: multi-head = several routing maps in parallel; FFN =
per-position computation after routing; residual stream = a shared bus; layer norm = stabilizer;
causal mask = train-all-positions-at-once trick; softmax head = the output distribution.

**Why the principle wins (the four properties that matter):**

| # | Property | Why language needs it |
|---|---|---|
| P1 | Dynamic binding | pronoun/attribute resolution needs content lookup, not adjacency |
| P2 | Any-to-any reach | position 4 can use position 4,000; path length O(1) |
| P3 | Parallel training | one pass supervises every position |
| P4 | Scale-simplicity | a dot product survives a billion parameters; loss follows power laws |

## 3. Structural gaps (what the principle can never do, at any scale)

| # | Gap | Consequence |
|---|---|---|
| G1 | No generative direction: attention summarizes, it does not generate from noise | **no abduction** — cannot recover "what drove this word" |
| G2 | Pure correlational conditioning; no mechanism, no do() | **no counterfactuals** — cannot answer "what would the reply have been if…" |
| G3 | Softmax always normalizes | **no support notion** — bluffing outside experience is structural (hallucination) |
| G4 | Additive convex mixing, non-invertible, no factored likelihood per answer | **no per-answer certificates**, weak auditability |
| G5 | O(N²) routing cost | quadratic memory/compute in context length |

G1–G4 are exactly the four problems CFIM's architecture already solves (mechanisms + noise,
interventions, support validation, certificates). A rival that keeps P1–P4 while killing G1–G5
is not a variant of the transformer — it is a different species with the same reach.

## 4. Requirement list for the CFIM-L core principle

- **R1** content-dependent dynamic routing (else: fixed window = pre-attention wiring, fails binding)
- **R2** generative, factored mechanisms with an exogenous noise variable (causality, abduction)
- **R3** exact per-token inversion (recover u from the observed token)
- **R4** exact likelihood training (closed-form NLL, no surrogate, no sampling during training)
- **R5** sub-quadratic in sequence length
- **R6** support/honesty layer structurally present at serve time
- **R7** interventional semantics on every node — content nodes *and* routing nodes
- **R8** clean scale path (layers × width) to 135M+ parameters

## 5. Lineage note (what exists outside the transformer, so we don't reinvent it)

Content-addressable soft routing predates transformers (Hopfield memory, Memory Networks,
Neural Turing Machines, 2014–15): addressing a memory by content is a *general* principle of
which attention is one stack. Mixture Density Networks (Bishop, 1994) give exact closed-form
conditional densities as *mixtures of mechanisms* — a pre-transformer, non-attention tool.
CFIM-L assembles: MDN-style exact mixtures + memory compression + CFIM transport mechanisms +
Pearl semantics. Nothing in the assembly is a transformer component.
