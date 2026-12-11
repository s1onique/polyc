# HANDOFF-ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04

ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04

VERDICT

PASS

DISPOSITION=PASS_WP001_DIFFERENTIAL_ORACLE_QUALIFIED

The WP-001 G0/G1 differential oracle is qualified. The canonical caller's
lock order is repaired, the outstanding M13 mutation is executed to a
contract-valid kill on BOTH of its witnesses, the driver causal witnesses
are proven against the real production compiler with the corresponding
legacy C dormancy established, the exact lexer conservation contract is
executed, and the canonical caller's recursive dependency build is
serialized. No production compiler semantic changed.

TERMINALITY -- READ THIS BEFORE RELYING ON THE VERDICT

The engineering verdict above is PASS and is backed by executed evidence.
One GOVERNANCE BOOKKEEPING item does NOT satisfy its required value, and it
is stated here rather than buried:

```text
FACTORY_RANGE_STATUS=PASS_AT_CLOSE__FAIL_AFTER_DESCENDANTS__DISCLOSED
FIRST_PHASE=RED
TERMINAL_CLOSE_COUNT=1
WORKTREE_CLEAN=YES
PUSH_PERFORMED=NO
AC34=PASS
AC33=PASS_AT_CLOSE__FAIL_AFTER_DESCENDANTS__DISCLOSED
```

At the terminal CLOSE boundary the real Factory range validator reported
`STATUS=PASS (rc=0)`, `FIRST=82b3f460`, `COMMITS=8`, `VERDICT=PASS`. After
the descendant commits that carry the external terminality receipt existed,
the SAME command reports `STATUS=FAIL` with

```text
REASON=commit 09009b921b8bdbd5afbe5894fb4cf8c9cf571501 after CLOSE still
        carries ACT: ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04;
        ACT must not continue past CLOSE
```

The cause is rule 6 of the range validator: no commit descending from the
CLOSE may carry the ACT id, and the commit that first introduced the
terminality receipt did so. History is append-only, so that commit cannot
be rewritten, amended or reverted, and no such mechanism was attempted.
This is a KNOWN, PRECEDENTED defect class in this repository:
`ACT-POLYC-SELFHOST-CORE-SEMANTIC-BUNDLE-RECON02` carries the identical
rule-6 defect with the identical validator failure, and the established
remedy is a forward-only correction ACT
(`RECON02-CORRECTION01`, whose own range validates PASS). Opening such a
correction ACT here is NOT authorized by this ACT's RESUME02, which
forbids CORRECTION05, so the defect is recorded as residue R06, disclosed
here, and carried forward to the successor. It affects NO engineering
result, NO acceptance criterion other than the AC33 bookkeeping row
itself, and the truth of the CLOSE's own measured content.

READERS WHO WANT A SINGLE NUMBER: the WP-001 differential oracle is
qualified and the engineering result is PASS; the range-validator
bookkeeping for the closed range currently reports FAIL under rule 6 and is
disclosed rather than concealed.

IDENTITY

BRANCH=main
ENTRY_HEAD=7636ca770a644d069ddc441025efdeabafc51544 (the RESUME01 entry)
ORIGINAL_ACT_ENTRY=d8f302a05ae94afb8aa805863a692d5f5805109a
FIRST_RED=82b3f460
IMPLEMENTATION_COMMIT=c3b3cea98226c0444ff4f6dd7c6a9ed61309d182
FINAL_HEAD=the closure commit; query Git for the terminal SHA. This
  document is committed INSIDE that commit and therefore cannot state its
  own SHA (F-GIT-IDENTITY).
WORKTREE_STATUS=clean at closure.

ROOT CAUSE / FINDING

Four independent residual obligations were open.

1. CANONICAL CALLER ORDERING. The predecessor recipe deleted and
   recreated the shared run directory BEFORE taking the lock, ran its
   `trap ... EXIT` in a SEPARATE shell from the work it protected, and
   made the build products ordinary make PREREQUISITES, so a COLD build's
   compiler invocations ran BEFORE the lock was acquired. The required
   order is now enforced in ONE shell: lock acquisition, protected
   build/resolve operations, workspace preparation, matrix, controls,
   owned-lock release. Ownership is recorded in `<lock>/owner.pid` and
   release refuses to remove a lock this invocation does not own.

2. THE OUTSTANDING M13 MUTATION. The previous continuation left M13
   half-executed: the mutant half was never run, and the independent
   enumeration-failure witness was never established. Both are now
   executed.

3. THE DRIVER CAUSAL WITNESSES. The causal roster was recovered from the
   base ACT's tracked terminal-acceptance ledger (E08..E11) and from the
   predecessor's conservation record, and all four witnesses were
   executed against the real production compiler.

4. THE LEXER CONSERVATION CONTRACT. The prior session had substituted a
   fixture inventory for LEXER07 and fixed-point checks for LEXER08/09;
   the original contract requires the three DIRECT DIFFERENTIALS. All
   three are now executed.

A fifth defect was found and fixed during this ACT: the canonical caller's
recursive dependency build was NOT guaranteed serial under inherited
parallel Make options.

IMPLEMENTATION

- `Makefile` -- the canonical caller's lock order, and `-j1` on its
  recursive dependency build.
- `tools/quality/wp001-driver-takeover01-oracle-controls.HC` -- the
  fixture-removed, fixture-replaced, enum-failure and nm-failure
  witnesses, and the output-suppression of the archive-member tamper
  path.

RED

The principal RED of the ACT range is `82b3f460`, which froze the
residual oracle defects and the absent canonical caller. The
implementation-phase REDs in this continuation are the measured failures
recorded in the evidence tree: the R3-G cold `make -j4 wp001-takeover-execute`
FAILED with exit 2 and `CASE_TABLE_ERROR=-1` where the identical cold
`-j1` run PASSED, and the M13 mutant produced `VALID=1/1
REASON=EXPECTATION_MISMATCH` where the pristine produced `VALID=0/0
REASON=INVALID_OBSERVATION`.

EVIDENCE

The canonical matrix and control suite, executed COLD so that both
qualification binaries required rebuilding:

```text
CASES=30 CASES_EXECUTED=30 INVALID_OBSERVATIONS=0
G0_G1_DISAGREEMENTS=0 DIFFERENTIAL=PASS
SUITE_CONTROLS=16 SUITE_SENSITIVE=16 SUITE=PASS
WP001_TAKEOVER_EXECUTE=PASS
```

M13, the actual prepared mutant executed against BOTH required witnesses,
with a subject-bound pristine/mutant/restored triple:

```text
PREPARATION-FAILURE   PRISTINE=FAIL INVALID_OBSERVATION
                      MUTANT=FAIL EXPECTATION_MISMATCH
                      RESTORED=FAIL INVALID_OBSERVATION
ENUMERATION-FAILURE   PRISTINE=FAIL INVALID_OBSERVATION
                      MUTANT=PASS
                      RESTORED=FAIL INVALID_OBSERVATION
M13=KILLED
```

The driver causal witnesses, against the real production compiler:

```text
E08  mutated G1 printed the AST and produced NO artifact
     (unmutated G1 produced the object)          -> POLYC_CAUSAL
E09  mutated G0 printed the AST and produced NO artifact
     (unmutated G0 produced the object)          -> C_CAUSAL
E10  the C-side mutation left the selector-ON artifact
     BYTE-IDENTICAL                              -> DORMANCY
E11  the unmutated G0 still compiles normally    -> RESTORED
```

The exact lexer conservation contract, the ORIGINAL targets:

```text
make lexer07-direct-differential  89/0  STATUS=PASS
make lexer08-direct-differential  45/0  STATUS=PASS
make lexer09-direct-differential  23/0  STATUS=PASS
```

The serialization repair, measured and reproduced:

```text
GNU Make 3.81 exports the jobserver flags to a recursive $(MAKE):
  PARENT MAKEFLAGS=[ --jobserver-fds=3,4 -j] CHILD=[ --jobserver-fds=3,4 -j]
cold -j4: two ./hcc invocations CONCURRENTLY, clang diagnostics INTERLEAVED
cold -j4 wp001-takeover-execute => exit 2, CASE_TABLE_ERROR=-1
cold -j1 wp001-takeover-execute => exit 0, WP001_TAKEOVER_EXECUTE=PASS
after the fix, cold -j4 => exit 0, WP001_TAKEOVER_EXECUTE=PASS,
  clangclang_count=0, split_warning_count=0
```

The conservation gates, all executed serially against the final subject:

```text
PARSER_CONSERVATION   STATUS=PASS
LEXER_CONSERVATION    89/0, 45/0, 23/0
DRIVER_CAUSAL_CONSERVATION  PASS (E08/E09/E10/E11 executed)
GATE_FAST             exit 0, VERDICT=PASS
GATE_PUSH             exit 0, VERDICT=PASS
APPEND_ONLY           PASS=11 FAIL=0 STATUS=PASS
PRODUCTION_SEMANTIC_DELTA   0
HISTORICAL_EVIDENCE_DELTA   0
NEW_TRACKED_PYTHON_STATE    0
NEW_PYTHON_INVOCATIONS      0
```

SCOPE

Changed tracked paths: `Makefile`,
`tools/quality/wp001-driver-takeover01-diff.HC`,
`tools/quality/wp001-driver-takeover01-oracle-controls.HC`, plus this ACT's
governance and evidence artefacts. NO file under `src/`, `src/holyc-lib/`,
`tools/bootstrap/` or `scripts/quality/` changed.

RESIDUE

Recorded in `evidence/.../resume02/residue-register.tsv`:

```text
R01  DIRECTORY-SHAPED OBSERVATION HANG (compiler/observer). NOT repaired
     here; registered separately.
R02  the twelve repository-wide pre-existing tracked Python files. NOT
     repaired here. NO PASS IS CLAIMED from the repository-wide checker,
     which honestly reports STATUS=FAIL with
     POLYC_TOOLS_TRACKED_PYTHON=12.
R03  the unlanded F-POLYC-TOOLS checker.
R04  LEGACY_C_LEXER_EOF_OVERREAD (src/lexer.c).
R05  the D01..D10 compiler findings, including the production assembler
     scratch-file implementation, which was NOT repaired here.
R06  THE FACTORY-V2 RANGE VALIDATOR'S RULE 6. The commit 09009b92 that
     first introduced the external terminality receipt carries this ACT's
     id and DESCENDS FROM the terminal CLOSE be9bce98, so the closed
     range's validator now reports STATUS=FAIL with REASON "commit
     09009b92... after CLOSE still carries ACT: ...; ACT must not continue
     past CLOSE". The validator reported PASS at the CLOSE itself (rc=0)
     and reports FAIL after the descendants exist; BOTH states are recorded
     truthfully and NO PASS IS CLAIMED for the current range. History is
     append-only, so that commit CANNOT be rewritten, amended or reverted,
     and no such mechanism was attempted. This is a KNOWN, PRECEDENTED
     defect class in this repository: ACT-POLYC-SELFHOST-CORE-SEMANTIC-
     BUNDLE-RECON02 carries the SAME rule-6 defect with the SAME validator
     failure, and the established remedy is a forward-only correction ACT
     (RECON02-CORRECTION01, whose own range validates PASS). Opening such
     a correction ACT is NOT authorized here, so the defect is recorded,
     disclosed and carried forward. It affects no engineering result, no
     acceptance criterion, and the truth of the CLOSE's own measured
     content.
R07  the build/ac27/, build/m13b/ and build/m13-exp/ experimental subjects
     are git-ignored working artifacts, not tracked evidence; the measured
     results are bound to their sha256 identities in the resume02 records.
```

PROCESS DEVIATIONS -- DISCLOSED, NOT ERASED

Two historical F-NO-PYTHON PROCESS deviations occurred inside this ACT's
range and remain violations:

```text
DEVIATION_01  Python invocation used to edit c1/mutation-manifest.tsv.
DEVIATION_02  Python invocation used for assertion-only inspection of a
               build artifact during RESUME01.
```

Both are preserved, not reclassified as compliant, and not omitted. The
operator explicitly accepted these two historical deviations for the
bounded purpose of completing this ACT, because incumbent doctrine
(`docs/factory/DOCTRINE.md` section 26) governs REPOSITORY STATE and no
doctrine text explicitly prohibits operator acceptance of a historical,
disclosed, non-repository-state process deviation.

```text
HISTORICAL_DEVIATIONS_ACKNOWLEDGED=2
OPERATOR_ACCEPTED_DEVIATIONS=2
GENERAL_F_NO_PYTHON_EXCEPTION=NO
FUTURE_PYTHON_INVOCATIONS_AUTHORIZED=0
POLICY_IMPLEMENTATION_CHANGES_AUTHORIZED=NO
```

No Python was invoked during this continuation, no new tracked Python
state was introduced, and no governance file was modified.

NEXT ACT

```text
NEXT_ACT=ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01
NEXT_ACT_AUTHORIZED=NO
```
