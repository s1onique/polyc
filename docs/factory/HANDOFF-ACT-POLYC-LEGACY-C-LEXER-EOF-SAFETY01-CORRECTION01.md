# HANDOFF-ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01

ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01

VERDICT

PASS

DISPOSITION=LEGACY_C_LEXER_EOF_QUALIFICATION_CORRECTED

The legacy C lexer EOF repair is preserved byte-identical and is now
qualified by executable evidence rather than by assertion. The six
external-review findings were adjudicated independently; the qualification
harness is durable, the EOF oracle is exact and sensitive, the canonical
producer identity is truthful, the driver causality is behaviorally
discriminating, and both the entry and corrected baselines are source-bound.

ENGINEERING_QUALIFICATION=PASS
EOF_ORACLE_QUALIFICATION=PASS
DRIVER_CAUSAL_QUALIFICATION=PASS
SOURCE_BOUND_CONSERVATION=PASS

TERMINALITY -- READ THIS BEFORE RELYING ON THE VERDICT

```text
FIRST_PHASE=RED
TERMINAL_CLOSE_COUNT=1
WORKTREE_CLEAN=YES
PUSH_PERFORMED=NO
HISTORY_REWRITE_PERFORMED=NO
NEW_BRANCH_CREATED=NO
MERGE_PERFORMED=NO
CORRECTION05_CREATED=NO
```

The post-CLOSE Factory range validation, the external terminality
receipt and the final revalidation are established in the terminal
response and in the legal external receipt commit. They are NOT claimed
here, because a prospective commit SHA is not an observed Git identity.

PREDECESSOR ADMISSION

```text
PREDECESSOR_ENGINEERING_VERDICT=PASS
PREDECESSOR_FACTORY_RANGE_STATUS=PASS
PREDECESSOR_CLOSE=31c325c36c1eac9ff89771ecdfab7f97bd9c052d
PREDECESSOR_EXTERNAL_RECEIPT=ee7211cda5d3becf50b474c972788e2f16799e47
PREDECESSOR_RECEIPT_ACT_LIKE_TRAILERS=0
PREDECESSOR_HISTORY_MUTATED=NO
SUCCESSOR_ADMISSION=LEGAL
SUCCESSOR_ADMISSION_AUTHORITY=docs/factory/DOCTRINE.md section 25
                              (F-MECHANICAL-BLOCKING); no B1-B5 predicate
                              is established
```

OLDER PREDECESSOR RESIDUE (PRESERVED, NOT REPAIRED)

```text
OLDER_PREDECESSOR_ACT=ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04
OLDER_PREDECESSOR_RANGE_STATUS=FAIL
OLDER_PREDECESSOR_FAILURE_RULE=6
OLDER_PREDECESSOR_RULE6_OFFENDING_COMMIT=09009b921b8bdbd5afbe5894fb4cf8c9cf571501
R06_PRESERVED=YES
CORRECTION05_AUTHORIZED=NO
```

EXTERNAL REVIEW RECONCILIATION

| Finding | Reproduction result | Correction result | Residue |
|---|---|---|---|
| F01 Repeated EOF | REPRODUCED | The harness now performs at least two explicit public `lex()` invocations after the first terminal EOF return, on the same lexer instance, for the empty, single-character, multi-token and RED01 inputs. Repeated EOF is not inferred from a loop termination condition. | None |
| F02 Producer identity | CONFIRMED_STRUCTURALLY | The canonical caller was executed. Both canonical producer positions resolve to the SAME executable and the SAME effective route; the isolated OFF/ON causal producers are two distinct binaries in a separate namespace. `CANONICAL_DISTINCT_IMPLEMENTATION_QUALIFICATION=NOT_ESTABLISHED_BY_THIS_EXPERIMENT`. | The historical 51/51 claim did not rest on two implementations; the conflation was an accounting-namespace defect, corrected additively. |
| F03 E09/E10 causality | REPRODUCED | A genuine matched experiment was executed with one common predicate: OFF pristine produces the artifact, OFF mutated prints the AST and produces no artifact, ON pristine produces the artifact, ON mutated produces the identical artifact. The historical E10 dormancy was a BUILD ARTIFACT. | None |
| F04 RED01 durability | REPRODUCED | RED01 now exists in tracked material with an explicit boundary contract (6 bytes, logical length 6, extent 6, no sentinel) through the production `lexPushString` route, rebuildable via `make legacy-c-lexer-eof-qualification`. | `ORIGINAL_WITNESS_BYTE_IDENTITY=UNAVAILABLE`; the reconstructed witness is not described as byte-identical to the original. |
| F05 Exact behavioral predicates | REPRODUCED | Permissive count intervals were replaced by exact token count, kind sequence, length sequence, terminal class, cursor, line and column assertions. QRED01..QRED08 each reject their adverse observation and restore acceptance. | None |
| F06 Source-bound baseline | REPRODUCED | The entry compiler was independently reconstructed from the exact entry commit `1dc55c3b` and reproduces the historical baseline artifact. The stale root `./hcc` was not reused. | The twelve PolyC subject objects were reused rather than regenerated from the entry bootstrap chain; this is disclosed and cannot account for the observed difference. |


EOF BEHAVIORAL RESULTS

```text
EOF01_EOF08=PASS (exact token count, kind sequence, length sequence,
                 terminal class, cursor, line and column asserted)
EOF09=PASS (at least two explicit public post-EOF invocations per scenario)
EOF10=PASS (INDEPENDENTLY_ESTABLISHED_INCUMBENT_BEHAVIOR; the embedded NUL
            is the EOF sentinel, so this is NOT a defect)
RED01=PASS (exit 0 on the repaired subject, zero sanitizer findings)

QRED_NEGATIVE_CONTROLS_TOTAL=8
QRED_NEGATIVE_CONTROLS_REJECTED=8
QRED_NEGATIVE_CONTROLS_RESTORED=8
INVALID_OBSERVATIONS=0
```

DURABLE WITNESS

```text
ORIGINAL_WITNESS_SOURCE_RECOVERED=NO
ORIGINAL_WITNESS_BYTE_IDENTITY=UNAVAILABLE

DURABLE_WITNESS_SOURCE=tools/quality/legacy-c-lexer-eof-safety.c
DURABLE_WITNESS_COMMAND=make legacy-c-lexer-eof-qualification

DEFECTIVE_SOURCE_SUBJECT=1dc55c3b44257792038edc50927c7d25068bb0b0
DEFECTIVE_SUBJECT_RESULT=exit 134, ASAN heap-buffer-overflow in lexNextChar
                          (the original EOF boundary failure OBSERVED)

REPAIRED_SOURCE_SUBJECT=9d651fd39b8d05e8477a00147800087bdc88d98e
REPAIRED_SUBJECT_RESULT=exit 0, identical token sequence, no finding

INDEPENDENT_RECONSTRUCTION=PASS (second isolated build from tracked inputs)
SANITIZER_INSTRUMENTATION=ASAN and UBSAN on the real production lexer
SANITIZER_DIAGNOSTIC_HANDLING=FAIL_CLOSED
```

PRODUCER IDENTITY

```text
CANONICAL_MATRIX_SAME_BINARY=YES
CANONICAL_MATRIX_SAME_EFFECTIVE_ROUTE=YES
CANONICAL_EXPECTATION_QUALIFICATION=PASS
DISTINCT_IMPLEMENTATION_QUALIFICATION=NOT_ESTABLISHED_BY_THIS_EXPERIMENT
LEGACY_LEXER_ROUTE_IDENTITY=ESTABLISHED
```

The canonical matrix producers resolve to the same executable and the same
effective route. The isolated causal producers are separate identities with
measured selector states OFF and ON. A causal-experiment digest is never
reused as a canonical matrix identity.

MATCHED CAUSAL RESULTS

```text
ORIGINAL_E09_MUTATION_SENSITIVITY=PASS
REPLACEMENT_CAUSAL_MUTATION_USED=NO
REPLACEMENT_WITNESS_ID=NOT_APPLICABLE
OFF_MUTATION_DISCRIMINATES=YES
ON_MUTATION_DORMANCY=YES (same mutation, same input, same predicate)
E08=QUALIFIED
E11_RESTORATION=VERIFIED
```
PRODUCTION AND GOVERNANCE CONSERVATION

```text
PRODUCTION_FILES_CHANGED=0
PRODUCTION_SEMANTIC_DELTA=0
ORIGINAL_EOF_REPAIR_PRESERVED=YES
PUBLIC_API_DELTA=0
ABI_DELTA=0
SELECTOR_DELTA=0

HISTORICAL_EVIDENCE_DELTA=0
FROZEN_ORACLE_CONTRACT_DELTA=0
GOVERNANCE_IMPLEMENTATION_DELTA=0

NEW_TRACKED_PYTHON_STATE=0
NEW_PYTHON_EXECUTION_EDGES=0
NEW_PYTHON_INVOCATIONS=0
REPOSITORY_WIDE_NO_PYTHON_STATUS=FAIL (the twelve inherited tracked Python
  files; identical to the entry baseline. This ACT does NOT claim the
  repository-wide checker now passes.)
```

Limitation: complete host-level process-execution auditing is unavailable
on this host. The Python statements rest on the command transcript, the
repository-wide checker and diff-based measurement, and are reported as
such rather than as a syscall-level audit.

```text
HISTORY_REWRITE_PERFORMED=NO
NEW_BRANCH_CREATED=NO
PUSH_PERFORMED=NO
MERGE_PERFORMED=NO
```

HISTORICAL ACCEPTANCE CORRECTION

```text
HISTORICAL_51_OF_51_CLAIM_DISPOSITION=PARTIALLY_SUPPORTED
CURRENT_AFFECTED_CONDITIONS_QUALIFIED=AC07, AC08, AC09, AC11, AC16, AC22,
  AC24, AC35, AC40, AC46, AC47, AC48, AC49, AC50, AC51
HISTORICAL_EVIDENCE_MUTATED=NO
HISTORICAL_VERDICT_SUPERSESSION=NOT_APPLICABLE
```

The historical roster did pass and the historical conservation RESULTS are
confirmed. But the specific properties the historical ledger claimed were
not actually ASSERTED (AC24), the RED01 witness was not tracked (AC16,
AC22), the entry baseline was not source-bound (AC07, AC11), the E10
dormancy was a build artifact rather than a behavioural exclusion (AC35),
and the producer-identity namespace was conflated (AC08, AC09). The
incumbent doctrine provides no forward-only supersession mechanism for a
historical qualification claim, so the historical claim stands as a
historical record and this ACT publishes an ADDITIVE reconciliation record
instead. This ACT does NOT claim that the original 51/51 result was
independently established at its original CLOSE.

ACCEPTANCE

The 48 mandatory acceptance conditions are reconciled in the terminal
response and recorded one row per condition in
`evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01/w6/acceptance-ledger.tsv`.
AC01..AC43 were satisfied before CLOSE; AC44..AC48 are terminal and are
established by the post-CLOSE validation, the external terminality receipt
and the final revalidation.

EVIDENCE

```text
evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01/w0..w6
```

RESIDUE AND SUCCESSOR RECOMMENDATION

```text
FINDING=remaining legacy C lexer direct pointer reads, lookahead and
        file-stack cursor invariants
PRIORITY=P1
MECHANICAL_BLOCKING_PREDICATE=NONE -- this residue does not block the
        bounded EOF qualification, which is complete
AFFECTED_DEPENDENCY=the legacy C lexer cursor and lookahead paths
PROPOSED_SCOPE=ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01
```

Other preserved residue: the inherited twelve tracked Python files; the
older CORRECTION04 rule-6 failure at
`09009b921b8bdbd5afbe5894fb4cf8c9cf571501`; the parser provenance
script's recorded RC=127 anomaly, whose enclosing PASS was re-verified by
inspecting the subordinate observations; and the disclosed limitation that
the twelve PolyC subject objects were reused rather than regenerated from
the entry tree's own bootstrap chain.

NEXT ACT

```text
NEXT_ACT=ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01 (RECOMMENDED, NOT AUTHORIZED)
NEXT_ACT_AUTHORIZED=NO
```

No successor ACT is self-authorized here. The registered findings above
remain candidates for separately authorized engineering ACTs.


CONSERVATION

```text
ENTRY_COMPILER_PROVENANCE=source-bound from 1dc55c3b, executable
  696fa3fca905df0a6e4a56b888c24d16f6c1a28475c8025946772c2cb68dd6ec
CORRECTED_COMPILER_PROVENANCE=source-bound from the correction subject,
  executable 1e8c05ed265af3daa176315b20a76625afa9fad9cf27e236d7ab18bf0a3728d3

WP001_MATRIX=30/30
WP001_CONTROLS=16/16
LEXER07=89/89
LEXER08=45/45
LEXER09=23/23
PARSER_CONSERVATION=PASS
PARSER_IDENTITY_CONTROLS=4/4
PARSER_SUBPROBE_VALIDITY=VALID
GATE_FAST=PASS
GATE_PUSH=PASS (local only; no push was performed)
APPEND_ONLY=11/11
```
