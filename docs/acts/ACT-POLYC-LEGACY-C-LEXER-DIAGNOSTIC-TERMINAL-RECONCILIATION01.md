# ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01

**Reconcile terminal authority, complete the bounded diagnostic observer, and admit cursor-safety engineering**

| Field | Value |
|---|---|
| ACT | `ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01` |
| Repository | https://github.com/s1onique/polyc |
| Branch | `main` |
| Factory version | 2 |
| Class | `BOUNDED_TERMINAL_RECONCILIATION_AND_QUALIFICATION_REPAIR` |
| Priority | P0 |
| Execution mode | `READ_ONLY_ADMISSION_THEN_BOUNDED_IMPLEMENTATION` |
| Expected entry HEAD | `097350a2e6863474caf678cddfb2a1e4929ec5a9` |
| Expected entry tree | `dd07f2799d72705a0ad7c6d94f46541d309b8867` |
| Predecessor | `ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01` |
| Successor (not started) | `ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01` |

## 0. Mission

The predecessor delivered substantial improvements to the legacy C lexer
diagnostic qualification mechanism.  Those improvements are conserved.

Independent review identified eight remaining findings (F32..F39).  This
ACT resolves those specific issues.  It does not reopen the entire
historical lexer qualification program, does not attempt to make the
predecessor's historical process violation disappear, and does not repair
the historical Git graph.

The preferred outcome is:

```text
VERDICT=PASS

DISPOSITION=
LEGACY_C_LEXER_DIAGNOSTIC_DEPENDENCY_READY_WITH_HISTORICAL_PROCESS_RESIDUE
```

This disposition does **not** retroactively qualify the predecessor's
process conservation.  It establishes whether the current production and
qualification dependency is sufficient for the next compiler engineering
ACT.

## 0.1 Execution directive

W0 is strictly read-only with respect to repository source, tracked files,
Git objects and Git references.  Only after legal admission is
mechanically established may implementation begin.

If W0 determines that the predecessor's governance breach mechanically
blocks this ACT, terminate without repository mutation.  Do not attempt to
repair admission by manipulating Git topology.  Do not request routine
approval between admitted work packages.  Do not automatically commence
the successor ACT.

## 1. Governing constraints

### 1.1 Incumbent authority

The current authoritative versions of `AGENTS.md`,
`docs/factory/DOCTRINE.md`, `docs/factory/GIT-METADATA.md`, the
predecessor ACT and HANDOFF, the predecessor acceptance ledger, the
predecessor post-CLOSE reconciliation evidence, the actual Factory-v2
range validator, the actual commit-message validator, the actual HALT
classification authority, the actual closure-status authority, the
incumbent append-only requirements and the incumbent Python prohibition
are binding.

Where doctrine and a requested operation conflict, repository state is
preserved and the blocker is reported.

### 1.2 Absolute Git prohibitions

```text
HISTORY_REWRITE=FORBIDDEN
AMEND=FORBIDDEN
REBASE=FORBIDDEN
RESET=FORBIDDEN

NEW_BRANCH=FORBIDDEN
BRANCH_SWITCH=FORBIDDEN
MERGE=FORBIDDEN
CHERRY_PICK=FORBIDDEN

PUSH=FORBIDDEN
FORCE_PUSH=FORBIDDEN

ARCHIVE_REF_CREATION=FORBIDDEN
ARCHIVE_REF_MUTATION=FORBIDDEN
REPLACE_REF_CREATION=FORBIDDEN
REPLACE_REF_MUTATION=FORBIDDEN

LINEAGE_RECONSTRUCTION=FORBIDDEN
ALTERNATIVE_COMMIT_TOPOLOGY_EXPERIMENTATION=FORBIDDEN

MANUAL_COMMIT_GRAPH_CONSTRUCTION=FORBIDDEN
```

Every new commit has exactly one parent, equal to the immediately
preceding authorized HEAD.  Existing historical merges and archive
references are preserved unchanged.

### 1.3 Historical evidence conservation

The predecessor's ACT document, HANDOFF, acceptance ledger, finding
disposition, post-CLOSE reconciliation evidence and every earlier ACT
evidence directory are NOT modified.  The predecessor's inaccurate or
contradictory assertions remain historical evidence; their interpretation
is corrected additively here.

### 1.4 Production conservation

```text
PRODUCTION_SEMANTIC_CHANGES=FORBIDDEN
SRC_LEXER_C_CHANGES=FORBIDDEN
SRC_LEXER_H_CHANGES=FORBIDDEN

PUBLIC_API_CHANGES=FORBIDDEN
ABI_CHANGES=FORBIDDEN
TOKEN_REPRESENTATION_CHANGES=FORBIDDEN

PARSER_CHANGES=FORBIDDEN
ASSEMBLER_CHANGES=FORBIDDEN
JIT_CHANGES=FORBIDDEN
BOOTSTRAP_IMPLEMENTATION_CHANGES=FORBIDDEN

CURSOR_SAFETY_IMPLEMENTATION=FORBIDDEN
```

An actual production defect discovered under this ACT is recorded, not
repaired.

### 1.5 Other prohibitions

```text
GOVERNANCE_IMPLEMENTATION_CHANGES=FORBIDDEN
FACTORY_VALIDATOR_CHANGES=FORBIDDEN
CLINEMM_CHANGES=FORBIDDEN

NEW_PYTHON_FILES=FORBIDDEN
NEW_PYTHON_INVOCATIONS=FORBIDDEN
NEW_PYTHON_EXECUTION_EDGES=FORBIDDEN

GENERAL_PROCESS_SUPERVISION_FRAMEWORK=FORBIDDEN
NEW_PROVENANCE_FRAMEWORK=FORBIDDEN
GENERAL_QUALIFICATION_REFACTORING=FORBIDDEN
```

## 2. Frozen findings

| ID | Priority | Finding |
|---|---|---|
| F32 | P0 | Unauthorized Factory lineage reconstruction and merge |
| F33 | P0 | AC40 process-conservation assertion contradicted by actual merge operations |
| F34 | P1 | Multiple closure and final-subject identities remain unreconciled |
| F35 | P0 | Sequential pipe consumption can create observer-induced backpressure; token collection lies outside the main deadline |
| F36 | P1 | Stream EOF, normal child termination and cleanup are insufficiently distinguished; blocking cleanup wait remains |
| F37 | P0 | OBS12 and OBS13 are not established as whole-observer executions |
| F38 | P1 | Historical source selection can receive canonical qualification mode |
| F39 | P1 | Current predecessor push-gate PASS is not substantiated |

These are frozen review findings, not predetermined implementation
conclusions.  Each is independently adjudicated.  Permitted dispositions:
`CONFIRMED_REPAIRED_AND_QUALIFIED`, `CONFIRMED_HISTORICAL_RESIDUE_NONBLOCKING`,
`DISPROVEN_BY_EVIDENCE`, `BLOCKING_UNRESOLVED`, `UNPROVEN`.

F32 and F33 concern historical process facts and cannot be repaired
retroactively by source changes, documentation changes, or a new passing
validator invocation.

## 3. Work packages

| Package | Objective |
|---|---|
| W0 | Read-only admission and complete lineage reconciliation.  Establish the actual identity, reconstruct the complete predecessor graph from immutable commit objects, adjudicate F32, run the incumbent validators read-only, and decide admission mechanically. |
| W1 | Reconcile historical accounting (F33) and terminal identities (F34); capture the unchanged engineering baseline; freeze the observer, transport-failure and source-mode contracts; create the legal RED. |
| W2 | Complete the actual observer lifecycle: bounded concurrent collection of both channels (F35) and independent termination/cleanup state (F36).  Freeze and pass FLOW01..FLOW04 and LIFE01..LIFE05. |
| W3 | Complete OBS12 and OBS13 at the collector boundary (F37); run the exact original whole-observer roster 16/16 with zero predicate-only substitutions. |
| W4 | Establish canonical source-mode authority (F38) and adjudicate the predecessor's push-gate evidence (F39).  Freeze and pass MODE01..MODE06. |
| W5 | Bounded final qualification and conservation: the complete permanent qualification, a fresh rerun, production discrimination for EOF07 and RED01, production conservation, and the incumbent suites and gates. |
| W6 | Truthful terminal accounting and legal closure: the 24-condition acceptance ledger, the pre-CLOSE checklist, exactly one terminal CLOSE, and the successor admission. |

## 4. Authorized changeset

Only the following tracked surfaces may change:

```text
tools/quality/legacy-c-lexer-eof-safety.c

Makefile
  Existing legacy C lexer EOF qualification target
  Narrowly required control integration only

EOF-specific qualification fixtures
  Only where required for frozen controls

docs/acts/
  This ACT document only

docs/factory/
  This ACT's HANDOFF
  Additive handoff-map registration

docs/ROADMAP.md
  Additive status and successor record

evidence/
  This ACT's evidence directory only
```

## 5. Mandatory acceptance inventory

The acceptance contract contains exactly 24 pre-CLOSE engineering and
admission conditions (AC01..AC24), enumerated in
`evidence/ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01/w6/acceptance-ledger.tsv`.
Valid states: `SATISFIED`, `FAILED`, `BLOCKED`, `UNPROVEN`, `PENDING`, with
`24=SATISFIED+FAILED+BLOCKED+UNPROVEN+PENDING`.

Three terminal observations (T01=ACTUAL_CLOSE_AND_IMMEDIATE_RANGE_VALIDATION,
T02=FINAL_SUBJECT_AND_PROCESS_CONSERVATION, T03=SUCCESSOR_ADMISSION) are
deliberately outside the pre-CLOSE count.  Their actual results are
delivered in the terminal report; no additional same-ACT commit is created
to record them.

## 6. Terminal dispositions

Outcome A is the preferred one:

```text
VERDICT=PASS

DISPOSITION=
LEGACY_C_LEXER_DIAGNOSTIC_DEPENDENCY_READY_WITH_HISTORICAL_PROCESS_RESIDUE
```

The other defined outcomes are `HALT_FACTORY_SUCCESSOR_ADMISSION_UNPROVEN`,
`HALT_DIAGNOSTIC_OBSERVER_EXECUTION_CONTRACT_UNPROVEN`,
`HALT_CANONICAL_QUALIFICATION_MODE_AUTHORITY_UNPROVEN`,
`HALT_REQUIRED_QUALIFICATION_UNAVAILABLE` and
`HALT_POST_CLOSE_VALIDATION_FAILED`.

## 7. Evidence layout

```text
evidence/ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01/
  w0/  identity.tsv complete-lineage.tsv validator-results.tsv
       reference-inventory.tsv admission.tsv
  w1/  historical-acceptance-reconciliation.tsv
       terminal-identity-reconciliation.tsv entry-baseline.tsv
       frozen-controls.tsv finding-adjudication.tsv
  w2/  observer-lifecycle-contract.tsv backpressure-red-green.tsv
       termination-red-green.tsv cleanup-observations.tsv
  w3/  obs12-collector-control.tsv obs13-collector-control.tsv
       whole-observer-inventory.tsv layer-separation.tsv
  w4/  canonical-mode-contract.tsv source-mode-red-green.tsv
       predecessor-gate-reconciliation.tsv
  w5/  permanent-qualification.tsv production-discrimination.tsv
       production-conservation.tsv incumbent-gates.tsv
       broad-corpus-reconciliation.tsv fresh-rerun.tsv
  w6/  finding-disposition.tsv acceptance-ledger.tsv
       process-conservation.tsv preclose-checklist.tsv
```

## 8. Final execution principles

```text
DO_NOT_REPAIR_HISTORY
DO_NOT_REINTERPRET_PROHIBITIONS_AFTER_VIOLATING_THEM

FIRST_PARENT_PASS_IS_NOT_FULL_PROCESS_CONSERVATION

CURRENT_ENGINEERING_SUCCESS_DOES_NOT_ERASE_HISTORICAL_FAILURE

ACTUAL_COLLECTOR_EXECUTION_OVER_PREDICATE_SUBSTITUTION

COMPLETE_BOUNDED_OBSERVATION_OVER_OPTIMISTIC_CLASSIFICATION

CANONICAL_CURRENT_SUBJECT_AUTHORITY_OVER_DEFAULT_MODE_LABELS

ONE_CLOSE
ZERO_POST_CLOSE_COMMITS
ZERO_AUTONOMOUS_GOVERNANCE_RECOVERY_OPERATIONS

RETURN_TO_COMPILER_ENGINEERING
```
