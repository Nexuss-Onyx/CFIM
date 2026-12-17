# SWARMS.md — parallel delegation plan

Regrouping of `Design.md` §4's wave order into **parallel swarms** for courier convenience:
post one batch of HARNESS prompts at a time instead of twelve sequential delegations. The
dependency DAG is unchanged — the swarm barriers are where dependencies cross.

## Protocol

1. Post every HARNESS prompt of the swarm at once (identical copy; agents work concurrently).
2. Each agent iterates until its gates are green, then writes `REPORT/C#-*.md` (`CONFORMANT`
   or `BLOCKED`) and merges its PR.
3. **Barrier:** relay all of the swarm's REPORTs to the Architect. The Architect verifies each
   against its SPECS (numbers, sabotage tests, determinism) and clears the next swarm — or
   handles BLOCKED reports (amend the SPECS in writing / reject the blocker and re-task).
4. Do not start a later swarm before its barrier clears: later swarms compile against earlier
   components' landed interfaces.

## Swarm order

| Swarm | Prompts to post (copy HARNESS/ file verbatim) | Builds | Why parallel-safe |
|---|---|---|---|
| **1 — Foundation** | `C0-CCC.md`, `C10-GATES.md` (pass 1), `C1-SYM.md` | freeze custodianship, the runner skeleton, symbolizer/codebook | disjoint trees (`cfim-cpp` verify-only, `cfim-l/gates`, `cfim-l/sym`); coordination artifacts pre-landed (registry.txt, frozen.txt, gauss.h) |
| **2 — Organs** | `C2-MEM.md`, `C3-MECH.md` | memory substrate, transport mechanisms | disjoint dirs; C3 consumes only the slot-state *contract* (`double[d]` + type tag), not C2's code; shared `gauss.h` already defined by the Architect |
| **3 — Core principle** | `C4-ROUTE.md` | the evidence router (the attention-replacer) | critical path; solo by design — everything downstream compiles against it |
| **4 — Reading** | `C5-ABD.md` | abduction, latent trace, `ModelStack` | composes C1–C4; owns the composition header others consume |
| **5 — The three minds** | `C6-CF.md`, `C7-HON.md`, `C8-TRAIN.md` | counterfactual replay, honesty layer, trainer + smoke run | all depend only on C1–C5 (landed); disjoint dirs (`cfiml/cf`, `cfiml/hon`, `cfiml/train`) |
| **6 — The face** | `C9-SERVE.md` | conversational runtime + iron-rule bridge | bridges C0 and C1–C7; solo (single integration surface) |
| **7 — The verdict** | `C10-GATES.md` (pass 2 — final) | full-repo certification | runs everything; `cfiml_gates` exit 0 = **CONFORMANT** |

12 delegations, 7 posts. After Swarm 7: Phase V (training campaign) and Phase X (135M) are
separately authorized rounds.

## Swarm-internal rules (binding)

- Merge order within a swarm is free (disjoint trees).
- `cfim-l/gates/registry.txt` is **append-only**; merge conflicts on it are resolved by union
  (keep all lines). Its format is fixed: `C#|GATE-ID|binary|args`.
- `cfim-l/include/cfiml/gauss.h` is Architect-defined; C3/C4 conform (no component may fork it).
- `cfim-l/gates/frozen.txt` pins the C0 freeze; only the Architect may move the pin, in writing,
  with new gates passing first.
- An agent that finds another swarm-mate's landed interface unusable reports BLOCKED citing the
  clause — it does **not** edit the mate's code (cross-component edits are forbidden; the
  component owner or the Architect resolves).
