# REPORT — C1 Symbolizer & Codebook

**Component:** C1 — SYM · **Agent PR:** [#1](https://github.com/Nexuss-Onyx/CFIM/pull/1) · **Date:** 2026-12-17
**Status:** `CONFORMANT`

## Gate table

| Gate | Threshold | Measured | Verdict |
|---|---|---|---|
| G-C1-1 | ≥1 MiB held out, zero mismatches | 1,059,428 held-out bytes; 2,449,720 training bytes; 0 mismatches | PASS |
| G-C1-2 | Identical merge sequences | 7,936 identical merges; FNV-1a `8b7bc49280b12af1` | PASS |
| G-C1-3 | 100% on the synthetic lattice | 27,864/27,864; lower-ID tie confirmed; mean init norm 1.0000000000000004 | PASS |
| G-C1-4 | N ≤ J + 2 SD(N), ≥10,000 trials | 32,768 antithetic pairs per token, plus 32,768 mixture draws; strict Jensen for both tokens, SD(N)=0 | PASS |
| G-C1-5 | Artifact emitted, sums match | 727,617 tokens, 3,509,148 weighted bytes, 11.675398027668896 bits/token | PASS |

## Evidence

Built with Debian GCC 12.2.0, using the command in `cfim-l/sym/BUILD.md`.

```text
$ cfim-l/sym/sym_gates
G-C1-1 train_bytes=2449720 held_bytes=1059428 train_docs=6 held_docs=2 vocab=8192 mismatches=0 [PASS]
G-C1-2 merges=7936 identical=true probes=true fnv1a64=8b7bc49280b12af1 [PASS]
G-C1-3 correct=27864/27864 tie_lower=true init_repeat=true mean_row_norm=1.0000000000000004 seed=0xC103 [PASS]
G-C1-4  token=0 N=-0.69314718055994529 J=-0.54930614433405489 SD(N)=0 cube_mass=0.25 decode_frequency=0.24542236328125 gap=-0.00457763671875 SD(gap)=0.0023920798269366971 token=1 N=-1.791759469228055 J=-1.6479184330021646 SD(N)=0 cube_mass=0.75 decode_frequency=0.75457763671875 gap=0.00457763671875 SD(gap)=0.0023920798269366971 trials_per_token=32768 decode_trials=32768 seed=0xC104 [PASS]
G-C1-5 corpus_bytes=3509148 weighted_bytes=3509148 tokens=727617 frequency_sum=727617 bits/token=11.675398027668896 artifact=cfim-l/sym/corpus_stats.tsv [PASS]
$ echo $?
0
$ cfim-l/sym/sym_gates --corrupt-merge
G-C1-1 train_bytes=2449720 held_bytes=1059428 train_docs=6 held_docs=2 vocab=8192 mismatches=2 [FAIL]
$ echo $?
1
```

Additional negative controls in a temporary source copy: retrain to one fewer
merge, perturb lattice corners outside the cube, inject +1 into the measured
NLL before the Jensen comparison, and increment a serialized frequency before
read-back. Run each affected gate independently:

```text
G-C1-2 merges=7936 identical=false probes=true fnv1a64=8b7bc49280b12af1 [FAIL]
sabotage_G-C1-2=1
G-C1-3 correct=27720/27864 tie_lower=true init_repeat=true mean_row_norm=1.0000000000000004 seed=0xC103 [FAIL]
sabotage_G-C1-3=1
G-C1-4  token=0 N=-0.69314718055994529 J=-0.54930614433405489 SD(N)=0 cube_mass=0.25 decode_frequency=0.24542236328125 gap=-0.00457763671875 SD(gap)=0.0023920798269366971 token=1 N=-1.791759469228055 J=-1.6479184330021646 SD(N)=0 cube_mass=0.75 decode_frequency=0.75457763671875 gap=0.00457763671875 SD(gap)=0.0023920798269366971 trials_per_token=32768 decode_trials=32768 seed=0xC104 [FAIL]
sabotage_G-C1-4=1
G-C1-5 corpus_bytes=3509148 weighted_bytes=0 tokens=727617 frequency_sum=0 bits/token=11.675398027668896 artifact=cfim-l/sym/corpus_stats.tsv [FAIL]
sabotage_G-C1-5=1
```

## Determinism

Both clean suite invocations exited 0. `cmp` found both stdout captures and
both TSV digest files identical. SHA-256:

d113b41be02df71246f4deef2426948455f4921332b817c7d94486cf420f0ef2  /tmp/c1-a
db5ff659aaf3895ae489bd0a299afb70500a7672985bb13779b3167e84a1f799  cfim-l/sym/corpus_stats.tsv

## Self-audit

- [x] Full suite exited 0; verbatim stdout above.
- [x] First decoder merge corrupted: two held-out documents mismatched, exit 1.
- [x] `git diff --exit-code HEAD -- cfim-cpp/` was empty and exited 0.
- [x] Include audit: standard library, local `sym.h`, and frozen `cfim/rng.h` only.
- [x] Two complete suite runs produced identical stdout and TSV.

## Deviations from the specification

None. See `cfim-l/sym/BUILD.md` for the exact lattice boundary and the distinction
between the toy's unbiased estimate and a general negative-log plug-in estimate.

## Sign-off

Agent: Arena.ai · All gates green: yes
