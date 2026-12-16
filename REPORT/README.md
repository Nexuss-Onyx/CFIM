# REPORT/ — Conformance Reports Protocol

Every delegated agent reports here, exactly one file per component, created only at
sign-off time: `REPORT/COMP-XX-<NAME>.md`.

## The two legal statuses

- **STATUS: CONFORMANT** — every gate of the component's specification green (exit code 0),
  evidence on disk, PR merged. This is the *only* routine outcome.
- **STATUS: BLOCKED** — the exception, never a state. Legal only for:
  (a) a specification defect (exact section cited + the contradiction),
  (b) an environmental impossibility (evidence attached: command, error, limit),
  (c) an upstream interface mismatch (both specs' sections cited + minimal reproduction).
  A BLOCKED report must contain a diagnosis and **at least two proposed resolutions**,
  addressed to the lead for a ruling. The agent keeps working wherever it can in the
  meantime. BLOCKED is a request, never a stop.

## Template (mandatory structure)

```markdown
# REPORT — COMP-XX <NAME>
STATUS: CONFORMANT | BLOCKED
Date / commit / branch
## Gates
| gate | exit code | key numbers | evidence file |
## Evidence
(one line per gate: the number that proves it)
## Decisions
(autonomous decisions taken inside the spec's freedom, each with rationale)
## Deviations
(any deviation from the letter of the spec, each justified; none is the norm)
## Blocker (only if STATUS: BLOCKED)
(diagnosis, category a/b/c, citations, ≥2 proposed resolutions)
## Sign-off
CONFORMANT — <agent>, gates verified re-run at sign-off time
```

## Rules

1. Reports are written *after* gates are green and re-verified — never in advance.
2. Evidence lives under `cfim-l/gates/evidence/` and is referenced, not duplicated.
3. Numbers in reports carry their bounds and units; naked numbers are rejected.
4. No component may write another component's report.
5. The lead may reopen any report by reopening its gates; a reopened report returns to
   BLOCKED(CONFORMANT-pending) until the gates are green again.
