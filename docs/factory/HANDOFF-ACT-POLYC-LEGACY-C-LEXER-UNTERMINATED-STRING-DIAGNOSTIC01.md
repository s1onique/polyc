# HANDOFF-ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01

ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01

VERDICT

PASS

DISPOSITION=LEGACY_C_LEXER_UNTERMINATED_STRING_DIAGNOSTIC_SOURCE_QUALIFIED

ENGINEERING_QUALIFICATION=PASS
PRODUCTION_STRING_REPAIR=PASS
DIAGNOSTIC_ORACLE_QUALIFICATION=PASS
VALID_STRING_CONSERVATION=PASS
DURABLE_EOF_QUALIFICATION=PASS
PREDECESSOR_PRODUCTION_HALT_REMEDIATED=YES

---

## 1. Identity

| Field | Value |
|---|---|
| Repository | https://github.com/s1onique/polyc |
| Branch | main |
| Entry HEAD | 6f2e5f4c52b4f31a3921cffcd291aeaa55458b58 |
| Entry tree | ce88d1b701a5e450ca3024dc012c634fb99d5ad5 |
| First RED | 607a62f61c3c7a033404e12c239ff1697fa4b183 |
| Qualification implementation subject | fd70c92397197ab146853c767e507ee7dd68e90d |
| Production implementation subject | fc65f599aaf2e94401fdaf86ed499486657fddb3 |
| Evidence subject | fc26ecd0298e72a666666e5abc8480fbfd5ea9df |
| Close | (assigned by the terminal CLOSE commit) |

Production and qualification changes do NOT share one implementation subject:
the qualification change was committed first (`fd70c923`) and the
production change second (`fc65f599`), so the two identities are distinct
and both are reported.

---

## 2. Root cause

The `done:` label of `lexString()` in `src/lexer.c` is reached by BOTH a
successful string termination and by the logical end of the input. The
original code had no way to distinguish them: it fell out of the scan loop
on EOF exactly as it did on a consumed closing delimiter, and emitted a
`TK_STR` token with a clean terminal `rc 0`.

The intended contract was already stated in the production source itself:

```c
done:
    /* XXX: Should raise exception if we run out of tokens as it is
     * an unterminated string. */
```

The repair introduces one local `terminated` flag, set ONLY when the scan
loop exits normally, i.e. when the required closing delimiter was actually
consumed. Every path reaching `done:` through the EOF guard leaves it 0.

The diagnostic reuses the incumbent `lexRaise()` (`__noreturn`,
`src/lexer.c:254`) with the wording `"Unterminated string"`, matching the
convention of the sibling malformed constructs in the same file.

---

## 3. Production delta

| Field | Value |
|---|---|
| PRODUCTION_FILES_CHANGED | `src/lexer.c` (only) |
| PRODUCTION_FUNCTIONS_CHANGED | `lexString()` (only) |
| PUBLIC_API_DELTA | 0 |
| ABI_DELTA | 0 |
| TOKEN_REPRESENTATION_DELTA | 0 |
| LEXNEXTCHAR_EOF_REPAIR_CONSERVED | YES |
| UNRELATED_PRODUCTION_DELTA | 0 |

`src/lexer.h` is byte-identical to the entry subject
(`6bc46f3be938c6fae99095d8cf0b1f07104bbf9fc1dfb248aaa3cd5dd721c5f9`).

The escape arm was also corrected so that an incomplete escape at the
logical end of input and a truncated `\x` escape are diagnosed as an
unterminated string rather than fabricating a character into the buffer.
No supported valid escape semantics changed.

---

## 4. The paired EOF07 production result

Same durable mechanism, same witness implementation, same input bytes,
same route, same expectation, same sanitizer configuration.

| Observation | Entry | Corrected |
|---|---|---|
| Input identity | `"abc` (4 bytes) | `"abc` (4 bytes) |
| Production source identity | `src/lexer.c` sha256 `bbd7eb47...` | `src/lexer.c` sha256 (repaired) |
| Token emission | 1 token, kind 769, length 3, content `abc` | 0 tokens |
| Actual diagnostic | none | `Unterminated string` |
| Actual rejection | no | yes |
| Process outcome | normal exit, rc 0 | normal exit, rc 1, not signalled |
| Sanitizer result | 0 findings | 0 findings |
| Qualification verdict | FAIL (defect reproduced) | PASS |

```
SAME_DURABLE_OBSERVATION_MECHANISM=YES
EOF07_ORIGINAL_RED_REPRODUCED=YES
EOF07_CORRECTED_GREEN=YES
```

A changed source hash alone was not treated as the GREEN.

---

## 5. Qualification result

```
make legacy-c-lexer-eof-qualification
EOF_SAFETY_FAILURES=0
STATUS=PASS

EOF_OBSERVED_CASE_COUNT=11      (the original eleven, unchanged)
EOF_CASE_COUNT_MATCH=YES
EOF_CASE_INVENTORY_RESULT=PASS


---

## 6. Conservation

```
WP001_MATRIX=30/30
WP001_NEGATIVE_CONTROLS=16/16
LEXER07=89/0
LEXER08=45/0
LEXER09=23/0
PARSER_CONSERVATION=PASS   (subordinate probes actually executed)
PARSER_IDENTITY_CONTROLS=4/4
APPEND_ONLY=11/11
GATE_FAST=PASS
GATE_PUSH=PASS
```

The production compiler integration pair was executed with the freshly built
`./hcc`: valid source emits exactly `TK_STR "hello"` and exits 0; malformed
source emits the real `ERROR: Unterminated string`, exits 1 and produces no
output artifact. REPL/LSP end-to-end coverage is NOT claimed.

An earlier gate-push run reported `CHECK=aot STATUS=FAIL`. The identical
command was run against the ENTRY subject in an isolated worktree and
produced the IDENTICAL 67-failure set (the diff of the two failure lists
is EMPTY), proving the failure was pre-existing and caused by a stale
local test prefix, not by this ACT. The clean re-run on the corrected
subject reported `CHECK=aot STATUS=PASS`, `CHECK=lsp STATUS=PASS`,
`VERDICT=PASS`.

---

## 7. HALT remediation

```
PREDECESSOR_ACT=ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02
PREDECESSOR_CLOSE=22e5a885e7a2b1fcfb18d7af86da89335e55debc
PREDECESSOR_HISTORICAL_VERDICT=HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED
PREDECESSOR_HISTORICAL_HALT_PRESERVED=YES
ORIGINAL_BLOCKING_PREDICATE=EOF07_REQUIRED_MALFORMED_INPUT_CONTRACT_VIOLATED
CURRENT_BLOCKING_PREDICATE_STATUS=REMEDIATED
PREDECESSOR_HISTORICAL_METADATA_MUTATED=NO
```

The predecessor's `HALT_CLASS=PRODUCTION` / `BLOCKS_NEXT=YES` metadata, its
CLOSE commit and its HANDOFF are byte-identical and unmutated. The blocking
predicate is discharged by THIS ACT's current executable qualification.

---

## 8. Governance conservation

```
HISTORICAL_EVIDENCE_DELTA=0
HISTORICAL_ORACLE_CONTRACT_DELTA=0
GOVERNANCE_IMPLEMENTATION_DELTA=0
NEW_TRACKED_PYTHON_STATE=0
NEW_PYTHON_EXECUTION_EDGES=0
NEW_PYTHON_INVOCATIONS=0
HISTORY_REWRITE_PERFORMED=NO
NEW_BRANCH_CREATED=NO
PUSH_PERFORMED=NO
MERGE_PERFORMED=NO
CORRECTION03_CREATED=NO
CORRECTION05_CREATED=NO
```

The inherited Python violation count remains 12 (unchanged, pre-existing).

---

## 9. Residue

Preserved and NOT repaired:

```
CORRECTION04_RULE6_RESIDUE
INHERITED_PYTHON_VIOLATIONS
CANONICAL_CALLER_SIGNAL_TERMINATION_RESIDUE
ASSEMBLER_SCRATCH_FILE_ISOLATION_RESIDUE
PARSER_PROVENANCE_FAIL_OPEN_RESIDUE
REMAINING_LEXER_DIRECT_POINTER_READS
INCOMPLETE_HISTORICAL_BOOTSTRAP_PROVENANCE
HISTORICAL_E08_REEXECUTION_LIMITATION
FUNCTION_LOCAL_INSTRUMENTATION_HEURISTIC_LIMITATION
FIXED_QUALIFICATION_COMPILE_DEFINITION_MAINTENANCE_RISK
CLINEMM_RUNTIME_VERIFICATION_LIMITATIONS
```

The pre-existing gate-push `aot` failure under a stale local test prefix is
also recorded as an environment residue, triaged against the entry subject.

---

## 10. Next ACT (recommended, NOT authorized)

```
NEXT_ACT=ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01
NEXT_ACT_AUTHORIZED=NO
```

Prospective scope: the remaining direct cursor reads, the lookahead
boundaries, the block-comment scanner boundaries and the source-frame
cursor invariants.

`DURABLE_EOF_QUALIFICATION_DEPENDENCY_READY=YES`

---

## 11. Evidence

```
evidence/ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01/
  w0/identity-admission.tsv
  w1/string-contract-and-red.tsv
  w2/diagnostic-oracle.tsv
  w3/production-repair.tsv
  w4/production-red-green.tsv
  w4/string-and-eof-observations.tsv
  w4/controls-and-conservation.tsv
  acceptance-ledger.tsv
```

STRING_CASE_COUNT_EXECUTED=12
STRING_CASE_COUNT_PASSED=12
STRING_CASE_IDENTITY_SET_MATCH=YES

EOF_ORACLE_CONTROLS=16  REJECTED=16  RESTORED=16
DIAGNOSTIC_CONTROL_COUNT_PASSED=8
EOF_CONTROL_COUNT_MATCH=YES
EOF_CONTROL_IDENTITY_SET_MATCH=YES
```

Fresh rebuild after `rm -rf build/legacy-c-lexer-eof-qualification` and an
independent rerun both PASS.
