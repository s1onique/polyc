# `ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01`

**Title:** Restore executable EOF qualification, regression-witness durability,
canonical producer identity, matched driver causality and source-bound
conservation after the legacy C lexer EOF repair.

**Repository:** `https://github.com/s1onique/polyc`

**Branch:** `main`

**Class:** BOUNDED QUALIFICATION CORRECTION

**Priority:** P1

**Factory-Version:** 2

**Predecessor:** `ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01` (`PASS` engineering
verdict; Factory range `PASS` at its CLOSE). The predecessor's production
repair is accepted as the incumbent implementation. Its qualification
evidence is NOT accepted as complete. The predecessor's history is
PRESERVED and NOT mutated by this ACT.

**Production semantic changes:** **FORBIDDEN**.
**Historical evidence mutation:** **FORBIDDEN** (F14).
**Governance implementation changes:** **FORBIDDEN**.
**Python:** **FORBIDDEN**.
**New branch / push / merge / history rewrite:** **FORBIDDEN**.

**Entry head:** `ee7211cda5d3becf50b474c972788e2f16799e47`
**Entry tree:** `1b038b91df7849565eee19a8f3c4432713be2b9c`

---

## 0. Mission

The predecessor repaired a genuine production defect in `src/lexer.c`
specifically the length-unaware EOF reads performed by `lexNextChar`. The
production repair is accepted. The external review identified deficiencies
in the *qualification evidence* surrounding that repair.

This ACT adjudicates each external finding independently and truthfully.
The objective is truthful qualification of the existing repair, not
validation of the external reviewer, and not production repair by
implication.

### 0.1 Required terminal outcome

```text
VERDICT=PASS
DISPOSITION=LEGACY_C_LEXER_EOF_QUALIFICATION_CORRECTED
```

### 0.2 Non-substitution principles

```text
LEDGER_VERIFIED                != REQUIRED_PREDICATE_OBSERVED
OBSERVATION_PRINTED            != OBSERVATION_ASSERTED
ONE_EOF_OBSERVATION            != REPEATED_EOF_QUALIFICATION
SANITIZER_CLEAN                != EXACT_BEHAVIOR_CORRECT
EXECUTABLE_SHA256_KNOWN        != SOURCE_PROVENANCE_ESTABLISHED
SAME_BINARY_RUN_TWICE          != DISTINCT_IMPLEMENTATIONS_COMPARED
MUTATED_BINARY_DIFFERS         != REQUIRED_BEHAVIOR_CAUSALLY_CHANGED
MUTATION_NONDISCRIMINATING_UNDER_OFF != MUTATION_DORMANT_UNDER_ON
HISTORICAL_ACCEPTANCE_DEFICIENCY != CURRENT_PRODUCTION_DEFECT
SUCCESSOR_QUALIFICATION_PASS   != HISTORICAL_RANGE_FAILURE_ERASED
```

---

## 1. External findings adjudicated

| Finding | Deficiency | Adjudication |
|---|---|---|
| F01 | EOF09 claims repeated EOF without invoking the lexer again after terminal EOF. | **REPRODUCED** |
| F02 | Canonical producer identity is conflated with isolated selector-OFF/ON experimental identity. | **CONFIRMED_STRUCTURALLY** |
| F03 | E09/E10 lack a common behaviorally discriminating observation. | **REPRODUCED** |
| F04 | The discriminating RED01 witness is not reproducibly preserved in the inspected tracked harness. | **REPRODUCED** |
| F05 | The EOF roster asserts fewer behavioral properties than the acceptance ledger claims. | **REPRODUCED** |
| F06 | The entry conservation baseline used a stale root compiler whose exact source provenance was not established. | **REPRODUCED** |

Each finding carries exactly one of `REPRODUCED`,
`REFUTED_WITH_EXECUTABLE_EVIDENCE`, `CONFIRMED_STRUCTURALLY` or
`BLOCKED_WITH_MECHANICAL_REASON`. No finding was accepted on the strength
## 2. Authorized scope

Allowed tracked changes: the EOF verification harness
`tools/quality/legacy-c-lexer-eof-safety.c` (bounded correction of the
*existing* harness, not a new general-purpose runner); EOF-specific
fixtures and expectations; the `Makefile` EOF qualification target; the new
ACT document, HANDOFF document, evidence directory, and the additive
`docs/factory/act-handoff-map.tsv` and `docs/ROADMAP.md` entries.

Forbidden tracked changes: `src/**`, `tools/bootstrap/**`, existing
production driver selectors, the existing parser and lexer implementations,
the existing token representation, existing public compiler interfaces, the
existing WP001 oracle and negative-control implementations, the frozen
WP001 case and control contracts, the historical mutation manifests,
`AGENTS.md`, `docs/factory/DOCTRINE.md`, the Factory validator and
commit-message checker implementations, and all historical ACT documents,
HANDOFF documents and evidence directories.

Isolated disposable experimental source copies under `/tmp` are permitted
solely for historical reconstruction and the authorized causal witnesses.
Such copies never become tracked production changes.

---

## 3. Explicit non-goals

This ACT does NOT repair the remaining lexer lookahead and direct-pointer-read
findings, general cursor provenance or pointer ownership, compiler-wide
sanitizer configuration, the parser provenance script fail-open behaviour,
canonical caller signal termination, assembler scratch-file collisions, the
historical Python violations, F-POLYC-TOOLS enforcement, self-hosting
component ownership, or older Factory rule-6 violations.

---

## 4. Work packages

| Package | Objective |
|---|---|
| W0 | Entry reconciliation, predecessor terminality, successor admission, scope and process baseline, terminality protocol. |
| W1 | Reproduce the qualification deficiencies (principal RED) and freeze the false-green witnesses. |
| W2 | Durable reconstruction of RED01 from tracked material against both source-bound subjects, with effective sanitizer instrumentation. |
| W3 | Exact EOF contract and sensitive oracle, with explicit repeated EOF and negative controls. |
| W4 | Canonical producer identity reconciliation against the isolated OFF/ON experimental identity. |
| W5 | Matched driver causal qualification for E08, E09, E10 and E11. |
| W6 | Source-bound conservation and historical acceptance reconciliation. |
| W7 | Terminal disposition and legal closure. |

---

## 5. Mandatory acceptance conditions

Forty-eight conditions (AC01..AC48) are mandatory, recorded one row per
condition in `evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01/w6/acceptance-ledger.tsv`.

```text
MANDATORY_ACCEPTANCE_CONDITIONS=48
```

AC44..AC48 involve terminal operations and are established by the post-CLOSE
validation, the external terminality receipt and the final revalidation.

---

## 6. Conservation invariant

At final closure:

```text
TRACKED_PRODUCTION_FILES_CHANGED=0
PRODUCTION_SEMANTIC_DELTA=0
PUBLIC_API_DELTA=0
ABI_DELTA=0
DRIVER_SELECTOR_DELTA=0
LEXER_SELECTOR_DELTA=0
INPUT_OWNERSHIP_DELTA=0
```

The original lexer repair remains byte-identical to entry.

---

## 7. Evidence

```text
evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01/w0..w6
```

---

## 8. Next ACT

```text
NEXT_ACT=ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01 (RECOMMENDED, NOT AUTHORIZED)
NEXT_ACT_AUTHORIZED=NO
```

of the reviewer's prose alone.

---
