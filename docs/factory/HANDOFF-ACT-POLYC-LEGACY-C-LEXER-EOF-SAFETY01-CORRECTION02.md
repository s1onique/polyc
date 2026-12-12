ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02

VERDICT

HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED

DISPOSITION=LEGACY_C_LEXER_EOF_DURABLE_EXECUTABLE_QUALIFICATION_REPAIRED_WITH_PRODUCTION_DEFECT_PRESERVED

ENGINEERING_QUALIFICATION=HALT
DURABLE_SANITIZER_QUALIFICATION=PASS
EXACT_EOF_ORACLE_QUALIFICATION=PASS
COMPLETE_INVENTORY_QUALIFICATION=PASS

IDENTITY
ENTRY_HEAD=1178b3120bbfe4ddd99bc43d04c6527d1e2577c8
ENTRY_TREE=b2ff72a373471de0a8a0e0d8523dcc9263ec4a13
FIRST_RED=8163079e119b43901fe22dd0d892670b7ed0a263
IMPLEMENTATION_SUBJECT=37e3f9030ba541165827f90cba71691a8ab8047a
EVIDENCE_SUBJECT=6e40f02c4f75929ab6737a4797cfcb7cd21e26d2
WORKTREE_STATUS=CLEAN
REPLACE_REFS=0

FINDING
All eight external findings F07-F14 were independently adjudicated against the
actual repository source or by executed command.  All eight are REPRODUCED.
F07 was reproduced DECISIVELY by executable adverse experiment: the historical
defective lexer (1dc55c3b, src/lexer.c sha256
4e083ce339aa27a11307a3102ce77a7eaca4ea4ada2b197793d9d752f68bd213) was
linked into the predecessor's permanent mechanism and ACCEPTED with
STATUS=PASS, EOF_SAFETY_FAILURES=0, process exit 0 and an empty stderr.  The
same source, compiled with -fsanitize=address,undefined, produced the original
finding: exit 134, AddressSanitizer heap-buffer-overflow, READ of size 1, in
lexNextChar, 0 bytes after the 6-byte region.

RED
Commit 8163079e119b43901fe22dd0d892670b7ed0a263, ACT-Phase RED, classified by
the incumbent parser as MODE=ACT PHASE=RED STATUS=PASS.  It contains only the
W0 and W1 evidence records and no principal correction.

IMPLEMENTATION
Two bounded IMPL commits plus one EVIDENCE commit.

- 30b9f066d309dbbe09173c749b19f0e92e95c8d5 -- the permanent target now
  COMPILES the production translation unit src/lexer.c into a dedicated
  instrumented object build/legacy-c-lexer-eof-qualification/lexer.sanitized.o
  with -fsanitize=address,undefined -fno-omit-frame-pointer
  -fno-sanitize-recover=all, the production C_DEFINES and -Isrc -Isrc/asm.
  The ordinary production lexer object is EXCLUDED from the link inputs by an
  explicit filter-out and the executable defines lexNextChar exactly once.
  Instrumentation is enforced FUNCTION-SCOPELY: 6 AddressSanitizer report
  references and 79 call sites inside the production function lexNextChar,
  against 0 and 2 for the ordinary uninstrumented object.  Sanitizer findings
  fail closed independently of the process exit status.
- 67ec0df983aa7a117548f498f86d34895af4871d -- ONE driver (eofRunCase) and
  ONE acceptance predicate (eofOracleAccepts) for the ordinary roster, EOF07
  and RED01.  Exact token CONTENT and the TK_I64 semantic payload are asserted
  from the production token's own storage.  The post-EOF invocation count is
  INCREMENTED per executed public call.  EOF10 and RED01 reach the production
  API through lexPushString so the DECLARED logical length is carried into
  production.  The diagnostic observation is four-valued.
- 37e3f9030ba541165827f90cba71691a8ab8047a -- the complete case (11) and
  control (16) inventories are frozen independently of the observed list and
  the decision is fail-closed.  A bounded test-only omission seam makes the
  real collector SKIP real public lex() calls, proving the collector and the
  observed count are causally connected.
- 6e40f02c4f75929ab6737a4797cfcb7cd21e26d2 -- the executed push gate result
  recorded in the conservation reconciliation.

GATES
BUILD=make legacy-c-lexer-eof-qualification -- the permanent invocation
TARGETED=10 of 11 required cases PASS; the single FAIL is EOF07 (truthful
  Outcome C, see HALT below).  EOF_ORACLE_CONTROLS=16,
  EOF_ORACLE_CONTROLS_REJECTED=16, EOF_ORACLE_CONTROLS_RESTORED=16,
  EOF_ORACLE_INVALID_OBSERVATIONS=0.  EOF_REQUIRED_CASE_COUNT=11,
  EOF_OBSERVED_CASE_COUNT=11, EOF_CASE_INVENTORY_RESULT=PASS.
  EOF_REQUIRED_CONTROL_COUNT=16, EOF_OBSERVED_CONTROL_COUNT=16,
  EOF_CONTROL_INVENTORY_RESULT=PASS.
  RED01_OMISSION_CONTROL_RESULT=PASS.
UNIT=gate-fast PASS (all checks, factory-closure-status 76/76 pairs OK)
JIT=CHECK=jit STATUS=PASS (within gate-push)
LSP=CHECK=lsp STATUS=PASS (within gate-push)
DIFF_CHECK=CHECK=diff-check STATUS=PASS
APPEND_ONLY=sh scripts/quality/factory-append-only-test.sh PASS=11 FAIL=0
PUSH_GATE=sh scripts/quality/gate-push.sh exit 0, VERDICT=PASS, tip-only
  subject-commit range mode.  The local push gate does not authorize an actual
  push and none was performed.

SCOPE
FILES_CHANGED=tools/quality/legacy-c-lexer-eof-safety.c, Makefile (the EOF
  qualification target and its narrow dependencies), this ACT document, this
  HANDOFF, docs/factory/act-handoff-map.tsv (additive), docs/ROADMAP.md
  (additive), and the correction's own evidence directory.
PRODUCTION_SEMANTICS_CHANGED=NO
  src/lexer.c sha256 bbd7eb471bdb89ca33e678cba4c3100fedcb66766ca9579d62a072c79058801b
  src/lexer.h sha256 6bc46f3be938c6fae99095d8cf0b1f07104bbf9fc1dfb248aaa3cd5dd721c5f9
  git diff over src/ and tools/bootstrap/ from the entry commit is EMPTY.
LLVM_CHANGED=NO
ABI_REPAIR_CHANGED=NO
HISTORICAL_EVIDENCE_DELTA=0
  git diff over evidence/ excluding this correction's own directory is EMPTY.
GOVERNANCE_IMPLEMENTATION_DELTA=0
NEW_TRACKED_PYTHON_STATE=0
NEW_PYTHON_EXECUTION_EDGES=0
HISTORY_REWRITE_PERFORMED=NO
NEW_BRANCH_CREATED=NO
PUSH_PERFORMED=NO
MERGE_PERFORMED=NO

HALT
HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED
HALT_CLASS=PRODUCTION
BLOCKS_NEXT=YES

The required production behaviour is VIOLATED, and this ACT may not repair
production.

The authoritative contract was recovered from the production source itself.
The incumbent lexer scans a string literal through lexString() in src/lexer.c.
That function loops while (ch = lexNextChar(l)) != terminator; lexNextChar()
returns '\0' at the logical end of input, so the loop terminates at EOF and
falls into the `done:` label, which carries the in-source marker "XXX: Should
raise exception if we run out of tokens as it is an unterminated string".
The sibling constructs in the same file DO raise: "Unterminated char const",
"Unterminated #link <...>" and "Unterminated #if".  The string case is the
outlier.

Actual production behaviour, observed through the production public API:
  ACTUAL_TOKEN_EMISSION=STRING_TOKEN_KIND_769_LEN_3
  ACTUAL_TERMINAL_CLASS=TERMINAL_RC_0
  ACTUAL_DIAGNOSTIC_OBSERVED=NO
  ACTUAL_REJECTION_OBSERVED=NO

Therefore:
  EOF07_CONTRACT=VIOLATED
  PRODUCTION_DEFECT_REPRODUCED=YES
  PRODUCTION_REPAIR_AUTHORIZED=NO

The predecessor's synthetic diagnostic (STRING_TOKEN_EMITTED => DIAGNOSTIC_PRESENT
and TERMINAL_RC=0 => MALFORMED_INPUT_REJECTED) was REMOVED.  EOF07 is now
EXPECTED TO FAIL and its witness is preserved.  AC19 is therefore NOT
SATISFIED, and a full EOF qualification PASS is not available.

HALT_CLASS=PRODUCTION with BLOCKS_NEXT=YES is required because the successor
production repair ACT mechanically depends on this verdict.

RESIDUE
- CORRECTION04_RULE6_RESIDUE: preserved and unrepaired; commit
  09009b921b8bdbd5afbe5894fb4cf8c9cf571501 still carries the ACT trailer after
  its CLOSE.  No CORRECTION05 was created.
- INHERITED_PYTHON_VIOLATIONS: 12 tracked Python violations, re-measured and
  unchanged.
- HISTORICAL_E08_REEXECUTION_LIMITATION: the E08 causal experiment is inherited
  as historical evidence and is NOT re-executed by this ACT.
- COMPLETE_HISTORICAL_BOOTSTRAP_PROVENANCE: not established; the predecessor
  reused generated PolyC subject objects, as disclosed.
- CLINEMM_RUNTIME_VERIFICATION_UNAVAILABILITY: no runtime verification receipt
  was available to this ACT; every executable predicate above is bound to a
  directly executed, inspectable observation instead.
- REMAINING_LEXER_DIRECT_POINTER_READS, PARSER_PROVENANCE_FAIL_OPEN_RESIDUE,
  CANONICAL_CALLER_SIGNAL_TERMINATION_RESIDUE and
  ASSEMBLER_SCRATCH_FILE_ISOLATION_RESIDUE are preserved untouched and are not
  blockers for this bounded qualification repair.

NEXT_ACT
ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01 -- the smallest
production repair for the unterminated-string diagnostic contract that this
qualification exposed.  It is RECOMMENDED, not AUTHORIZED; this ACT does not
commission a successor.

DURABLE_EOF_QUALIFICATION_DEPENDENCY_READY=YES_FOR_REPAIRED_PRODUCTION_SEMANTICS.
The permanent invocation is now source-bound, instrumented, discriminating and
fail-closed on incomplete observation, and it correctly rejects the historical
defective lexer through the same mechanism.  It is suitable as an incumbent
dependency for further lexer engineering, subject to the EOF07 production
defect being repaired by a production ACT.
