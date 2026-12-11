# HANDOFF-ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01

ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01

VERDICT

PASS

DISPOSITION=LEGACY_C_LEXER_EOF_SAFETY_SOURCE_QUALIFIED

The legacy C lexer's EOF boundary defect is repaired and independently
qualified. The correction is bounded to `src/lexer.c`. The qualified
WP-001 compiler routes are conserved.

ENGINEERING_QUALIFICATION=PASS
MEMORY_SAFETY_QUALIFICATION=PASS
BEHAVIORAL_CONSERVATION=PASS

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
PREDECESSOR_REPORTED_RANGE_STATUS_AT_CLOSE=PASS
PREDECESSOR_CURRENT_RANGE_STATUS=FAIL
PREDECESSOR_FACTORY_FAILURE_RULE=6
PREDECESSOR_RULE6_OFFENDING_COMMIT=09009b921b8bdbd5afbe5894fb4cf8c9cf571501
PREDECESSOR_R06_PRESERVED=YES
PREDECESSOR_HISTORY_MUTATED=NO
SUCCESSOR_ADMISSION=LEGAL
SUCCESSOR_ADMISSION_AUTHORITY=docs/factory/DOCTRINE.md section 25
                              (F-MECHANICAL-BLOCKING), condition A
                              DIRECT_SUCCESSOR_ADMISSION_ALLOWED
CORRECTION05_CREATED=NO
```

The predecessor's rule-6 residue is NOT laundered into this ACT's PASS.
The predecessor's engineering qualification is accepted; its governance
failure is preserved, disclosed and still visible in the actual validator
output today.

ROOT CAUSE

`lexNextChar` decided "is this EOF?" by reading ONE byte at the cursor and
asking whether that byte was NUL. It had no access to the logical input
length: neither `Lexer` nor `LexFile` carried an extent the cursor was
compared against. EOF detection therefore rested on an incidental
property of the input -- that a NUL byte happened to sit at the logical
end.

`lexReadfile` allocates `len+1` and writes `buf[len] = '\0'`, so the file
route happens to satisfy that property. `lexPushString` takes a caller
buffer and a length VERBATIM and promises no sentinel, and the REPL and the
LSP both use that route. On such an input the read is one byte past the
valid input-storage extent, and the cursor was then advanced past the
logical end as well, so the overread repeats and is not bounded by the
input.

THE CORRECTION

A directly necessary helper, `lexAtInputEnd`, reports whether the cursor
has reached the logical end of the CURRENT input, using the length the
caller ALREADY supplies: `LexFile->src->len`. Both reads in `lexNextChar`
are guarded by it, and the file-pop branch no longer advances the cursor
past the end of a popped file that is already at its logical end.

The sentinel contract is preserved exactly: a NUL byte inside the input is
still logical EOF and `lexNextChar` still returns `'\0'`, which `lexCore`
maps to "end of input". The only new case is an input that ends WITHOUT a
sentinel, which previously read out of bounds. No new caller obligation is
created.

This is a bounded finding about the legacy C lexer's EOF boundary. It is
NOT a claim about the memory safety of the whole compiler.

RED/GREEN WITNESS ACCOUNTING

| Witness | Entry     | Corrected | Independent rerun | Verdict            |
| ------- | --------- | --------- | ----------------- | ------------------ |
| RED01   | FAIL (ASAN heap-buffer-overflow, exit 134) | PASS (exit 0, no diagnostic) | PASS | DISCRIMINATING -- this is the actual RED |
| EOF01   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF02   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF03   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF04   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF05   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF06   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF07   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF08   | PASS      | PASS      | PASS              | CONSERVATION       |
| EOF09   | PASS      | PASS      | PASS              | CONSERVATION (repeated EOF observation) |

The eight roster cases EOF01..EOF08 use sentinel-terminated buffers, so
they pass on BOTH subjects; they are conservation witnesses. RED01 alone
discriminates the entry defect from the corrected behavior.

PRODUCTION DELTA

```text
PRODUCTION_FILES_CHANGED=1  (src/lexer.c)
PRODUCTION_FUNCTIONS_CHANGED=1  (lexNextChar plus the directly
                                 necessary static helper lexAtInputEnd)
PUBLIC_API_DELTA=0
ABI_DELTA=0
TOKEN_REPRESENTATION_DELTA=0
DRIVER_SELECTOR_DELTA=0
INPUT_OWNERSHIP_DELTA=0
UNRELATED_PRODUCTION_DELTA=0
```

`src/lexer.h` is byte-identical.

PRODUCER IDENTITY

| Property     | G0                                        | G1                                        |
| ------------ | ----------------------------------------- | ----------------------------------------- |
| Executable   | build/driver-wp001-correction03/off/hcc    | build/driver-wp001-correction03/on/hcc     |
| SHA-256      | a74a8c54590fe9aeb3830064e83203ea979ba6d55804b13c04444d9e72360bba | 44e8d0d5b37da647b929b3e6b114aad7dac86f7bd529e43390bc5ca30280d1dc |
| Selector     | OFF (the C oracle chain)                  | ON (the PolyC driver chain)               |
| Driver route | the legacy C route chain                  | the PolyC driver subject                  |
| Lexer route  | the legacy C lexer, independently established as active | the legacy C lexer, independently established as active |

G0 and G1 are DISTINCT binaries with distinct selector states. The
legacy C lexer route identity was established INDEPENDENTLY of driver
ownership: a PolyC-owned driver does not by itself prove that all
downstream lexer operations are PolyC-owned, and different selector states
do not establish that the legacy lexer is dormant on every selector-ON
route.

CONSERVATION -- all newly executed against the corrected subject

```text
WP001_PRODUCTION_MATRIX=30/30 (INVALID_OBSERVATIONS=0, 0 disagreements)
WP001_NEGATIVE_CONTROLS=16/16
CANONICAL_COLD_BUILD=PASS (make -j4, both binaries rebuilt, lock first)
LEXER07_DIRECT_DIFFERENTIAL=89/0
LEXER08_DIRECT_DIFFERENTIAL=45/0
LEXER09_DIRECT_DIFFERENTIAL=23/0
PARSER_CONSERVATION=PASS (incl. 4/4 identity mutation controls)
E08=POLYC_CAUSAL
E09=C_CAUSAL
E10=DORMANCY
E11=RESTORED
HISTORICAL_ORACLE_CONTRACT_DELTA=0
CURRENT_FULL_MUTATION_REEXECUTION=NOT_REQUIRED
CURRENT_NEGATIVE_CONTROL_QUALIFICATION=EXECUTED_PASS
HISTORICAL_MUTATION_QUALIFICATION=PRESERVED (inherited, not re-executed)
GATE_FAST=PASS
GATE_PUSH=PASS (lsp 43/43)
APPEND_ONLY=11/11
```

RESIDUE

```text
R01_LEGACY_DIRECTORY_SHAPED_OBSERVATION_HANG=PRESERVED; OUTSIDE SCOPE
R02_EXISTING_PYTHON_FILES_AND_EXECUTION_EDGES=PRESERVED; EXISTING VIOLATION
R03_UNLANDED_F_POLYC_TOOLS_CHECKER=PRESERVED; OUTSIDE SCOPE
R04_LEGACY_C_LEXER_EOF_OVERREAD=REPAIRED AND INDEPENDENTLY QUALIFIED
R05_REMAINING_D01_D10_FINDINGS=PRESERVED, EXCEPT THE SPECIFICALLY REPAIRED R04
R06_PREDECESSOR_FACTORY_RULE6_VIOLATION=PRESERVED
R07_IGNORED_EXPERIMENTAL_ARTIFACTS=PRESERVED; NO UNRELATED CLEANUP
CANONICAL_CALLER_SIGNAL_TERMINATION_UNQUALIFIED=REGISTERED; UNQUALIFIED;
  AUTHORIZED_REPAIR=NO; STATUS=SOURCE_REVIEW_FINDING_NOT_EXECUTABLY_REPRODUCED
NEW_LEXER_BLOCK_COMMENT_SCANNER_READ=REGISTERED; UNQUALIFIED; OUT OF SCOPE
NEW_LEXER_OTHER_DIRECT_PTR_READS=REGISTERED; UNQUALIFIED; OUT OF SCOPE
```

R05 is NOT wholly repaired: only the R04 defect within the broader
compiler finding register was addressed.

GOVERNANCE CONSERVATION

```text
HISTORICAL_EVIDENCE_DELTA=0
UNAUTHORIZED_SCOPE_DELTA=0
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

ACCEPTANCE

The 51 mandatory acceptance conditions are reconciled in the terminal
response. AC01..AC46 were satisfied before CLOSE; AC47..AC51 are terminal
and are established by the post-CLOSE validation, the external terminality
receipt and the final revalidation.

EVIDENCE

```text
evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01/w0..w6
```

NEXT ACT

```text
NEXT_ACT=none
NEXT_ACT_AUTHORIZED=NO
```

No successor ACT is self-authorized here. The registered findings above
remain candidates for separately authorized engineering ACTs.
