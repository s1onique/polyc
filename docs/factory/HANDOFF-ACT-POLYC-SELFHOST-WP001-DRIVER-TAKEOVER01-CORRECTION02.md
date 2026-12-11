# HANDOFF-ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02

ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02

VERDICT

PASS

DISPOSITION=PASS_WP001_DIFFERENTIAL_ORACLE_CORRECTED

The WP-001 G0/G1 differential oracle is corrected. The six frozen defects
W1..W6 are repaired, each was reproduced as a FALSE GREEN on the entry
implementation, and each is now rejected by the corrected implementation.
Correct behaviour is still accepted: the real 30-case matrix passes for
the right reasons, with the three acceptance predicates reported
separately for every case. No production compiler semantic changed.

IDENTITY
ENTRY_HEAD=b04994d8e32410033aeacc2ffc683a1aaf5161ba
ENTRY_TREE=96f7c762e9a2bbfbf7667016eb50723635ebe303
FINAL_HEAD=the closure commit; query Git for the terminal SHA. This
  document is committed INSIDE that commit and therefore cannot state its
  own SHA (F-GIT-IDENTITY).
BRANCH=main
WORKTREE_STATUS=clean at closure except for the authorized ACT, HANDOFF,
  map, ROADMAP and evidence artefacts this ACT carries.

ROOT CAUSE / FINDING

The predecessor oracle reduced one invocation to ONE selected file and
applied the expected class only when that class was nonzero. Six
independently reproduced defects followed:

  W1  an artifact produced for a case expecting NONE was accepted
  W2  MH_BUNDLE (8) was accepted as MH_DYLIB (6)
  W3  "artifact count" was 0 or 1, so a three-file route was observed
      through one of its files
  W4  ARCHITECTURE, REQUIRED_SYMBOLS and EXECUTION_RESULT were advertised
      and never checked
  W5  the ELF branch read `e_type` past a truncated file's logical length
      and ignored its own `path` parameter
  W6  the file literally named `-` was never observed

RED

Controlled witnesses, entry implementation (evidence/.../c0/entry-and-red.tsv):
all eight rows returned AGREE with DIFFERENTIAL=PASS and exit 0 although
every artifact contradicted its case's real contract:
W1 unexpected object for NONE, W2 bundle under a dylib name, W3 a
companion object differing by one byte while the observed dylib was
identical, W4A x86_64 object on an arm64 target, W4B object lacking
`_main`, W4C executable returning 3 instead of 7, W5 the 17-byte
ELF-magic file, W6 the real assembly file named `-` reported as NONE.

Genuine production witnesses with the real selector-OFF compiler: D13
exit 0 with a 283-byte file named `-` present while the runner reported
NONE; D14 exit 0 producing libcase.out.dylib + libcase.out.a + input.o
(`file -b` confirms Mach-O dylib arm64 / current ar archive / Mach-O
object arm64) while the runner counted 1; D29 and D30 each produced
case.out.o while the table expected NONE.

IMPLEMENTATION

tools/quality/wp001-driver-takeover01-diff.HC was rewritten around a
complete bounded observation: exit, stdout digest and kind, stderr
digest, the full filesystem roster with byte-derived class, architecture,
content digest, required-symbol status, semantic validation status,
archive members and member payload digest, and the measured runtime
result. CASE_PASS requires observation validity AND expected behaviour
AND differential equivalence, each printed separately.

tests/driver-wp001/takeover/cases.tsv is now ONE keyed eight-field table
consumed exactly once, with every expectation MEASURED from the genuine
compiler. tools/quality/wp001-driver-takeover01-oracle-controls.HC was
added as the deterministic compiler stand-in and the negative-control
suite; tests/driver-wp001/takeover/fixtures/ holds the bounded input
fixtures.

GATES

  ORACLE MATRIX (corrected)   CASES=30 CASES_EXECUTED=30
                              INVALID_OBSERVATIONS=0
                              G0_EXPECTATION_FAILURES=0
                              G1_EXPECTATION_FAILURES=0
                              G0_G1_DISAGREEMENTS=0 DIFFERENTIAL=PASS
  NEGATIVE CONTROLS           SUITE_CONTROLS=16 SUITE_SENSITIVE=16
                              SUITE=PASS
  PARSER                      parser-padding-test PASS (4-generation
                              fixed point, negative control, mutation
                              load-bearing)
  LEXER07 / 08 / 09           89 / 45 / 23 pass, 0 fail
  CONFLICT RED                WP001_EMIT_LLVM_CONFLICT_RED=NOT_FIRED
  GATE_FAST                   VERDICT=PASS
  GATE_PUSH                   VERDICT=PASS

SCOPE

Changed: the differential runner, the case table, the new control tool,
the new fixtures, this ACT, this HANDOFF, the ACT/HANDOFF map, the
ROADMAP and the evidence directory. Not changed: src/**, tools/bootstrap/**,
src/holyc-lib/**, canonical gates, Factory governance, and any closed
ACT evidence. Measured production delta: zero.

RESIDUE

P2  The predecessor's parser baseline numbers (376/376 assertions, MD5
    b6f117eb1386ca80f81bc06226e2a741) are not re-printed by the current
    parser-padding target; the fresh conservation evidence is the passing
    suite. No command in this tree reproduces the historical count.
P1  DEFECT=LEGACY_C_LEXER_EOF_OVERREAD, SOURCE=src/lexer.c,
    FUNCTION=lexNextChar, ASAN=heap-buffer-overflow, READ_SIZE=1,
    REPRODUCED_AT_ENTRY=YES, CURRENT_RELEASE_IMPACT=NOT_ESTABLISHED,
    DISPOSITION=SEPARATE_COMPILER_FIX. Not repaired here (out of scope).
P2  The environment that runs these gates needs TMPDIR pointing at a
    writable directory; the default temp directory is not writable in
    this sandbox and the compiler's assembler step fails with
    "unable to make temporary file" until TMPDIR=/tmp is exported.

NEXT ACT

NEXT_ACT_CLASS=SELFHOST_COMPILER_SUBSYSTEM_MIGRATION
NEXT_TARGET=NONE
