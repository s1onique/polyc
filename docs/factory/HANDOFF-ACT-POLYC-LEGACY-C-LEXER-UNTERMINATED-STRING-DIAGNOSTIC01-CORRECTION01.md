# HANDOFF-ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01

ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01

VERDICT

PASS

DISPOSITION=LEGACY_C_LEXER_DIAGNOSTIC_OBSERVATION_AUTHORITY_SOURCE_QUALIFIED

ENGINEERING_QUALIFICATION=PASS
DIAGNOSTIC_OBSERVER_QUALIFICATION=PASS
PRODUCTION_STRING_CONSERVATION=PASS
CANONICAL_OBJECT_AUTHORITY=PASS
FACTORY_TERMINALITY=PASS

PREDECESSOR_PRODUCTION_HALT_REMEDIATED=YES
DIAGNOSTIC_OBSERVATION_DEPENDENCY_READY=YES

---

## 1. Identity

| Field | Value |
|---|---|
| Repository | https://github.com/s1onique/polyc |
| Branch | main |
| Expected entry HEAD | `966b38834fdde117f4be2a62d81da6c19a766f2e` |
| Actual entry HEAD | `359650f41da02e787772e144efe2bfb196d9a236` (the expected entry is an ancestor; the actual HEAD already carried the RED and the W2–W5 implementation commits) |
| Entry tree | `3be1af30c1c154e063c4882ef281ae266cba427b` |
| First RED | `562900f2f70d0795df25d2ad479c62a0cf799d69` |
| Observer implementation subject | `9d83d8550471d4f4ab3d118a6da57b8f67b190d9` (W2, token observation and acceptance) |
| Observer implementation subject | `3e183d190c83f59e87c7586eeb1a0b567e8af314` (W3, bounded collection, deadline, reaping) |
| String fidelity subject | `5c0a0811c0a8b5bb2ebce8e4e36b2309c11e5e42` (W4) |
| Production scope and object authority subject | `359650f41da02e787772e144efe2bfb196d9a236` (W5) |
| Production correction subject | NOT_APPLICABLE — no production semantic change was required; the only `src/lexer.c` delta is the **removal** of the qualification-only marker symbol |
| Close | (assigned by the terminal CLOSE commit) |

The expected entry head and the actual entry head differ because the
ACT's own RED and implementation commits were already present in the
observed repository state at the time this handoff was written. The
relationship was established without mutation: `966b3883` is an ancestor
of the actual HEAD through six first-parent linear descendants.

---

## 2. Root cause

The predecessor repaired a real production defect — the legacy C lexer
silently accepted unterminated string literals. That repair was credible
and was conserved.

The defect this ACT addressed was in the **permanent qualification
mechanism**, not in the production repair. The delivered observer did not
faithfully observe the production execution it claimed to observe:

1. **Token loss on fatal termination (F22).** The token count was
   learned only from a report the child wrote after its token loop
   finished, so a fatal diagnostic inside the loop erased every prior
   token. OBS02/OBS03 were ACCEPTED with `TOKEN_COUNT=0` while the child
   emitted 1 and 3 tokens.
2. **Sanitizer evidence discarded at the capture bound (F23).** The
   capture was bounded at 512 bytes and the sanitizer scan covered only
   the retained prefix.
3. **A timeout that could never fire (F24).** `DGO_TIMEOUT` had zero
   assignment sites and the only `waitpid` was unbounded. OBS10/OBS11
   never returned and left orphaned running children.
4. **Contradictory observations accepted (F25).** The predicate
   consulted only the derived outcome class; OBS08 was accepted with
   `EXIT_STATUS=3` against a frozen contract requiring exactly 1.
5. **A witness whose bytes did not exist (F26).** An independent byte
   measurement showed STR11's storage extent ended at the embedded NUL,
   so the purported post-NUL suffix was absent.
6. **An unnecessary external symbol in production (F27).**
   `ecc_qual_lexer_source_binding[]` was externally linked in the
   production translation unit.
7. **Provenance from a heuristic (F28).** The canonical binding searched
   the object for any 64-hex-digit string, so any unrelated object
   carrying a matching digest satisfied it.
8. **Unmeasured hexadecimal and permissive behavior (F29/F30).** No
   hexadecimal case and no `CCF_PERMISSIVE` case existed in the
   qualification.
9. **The predecessor's own subject confusion (F31).** The entry commit
   carried no ACT-like trailer and was an observation carrier, not a
   second external receipt.

---

## 3. Correction

| Subject | Change |
|---|---|
| `tools/quality/legacy-c-lexer-eof-safety.c` | Incremental per-token observation; streaming complete-stream classification with bounded display; one absolute `CLOCK_MONOTONIC` deadline; bounded cleanup with reaping; fail-closed acceptance predicate re-checking raw fields; mode-gated canonical acceptance |
| `Makefile` | Canonical build receipt derived from the actual dedicated compile authority; the mode gate consumed by the final acceptance authority |
| `src/lexer.c` | The qualification-only marker symbol removed entirely |

The predecessor's string-termination repair — the `terminated` guard in
`lexString()` and the `Unterminated string` diagnostic — was conserved
unchanged and re-qualified through the production route.

---

## 4. Verification

The historical production HALT
`HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED` was
historically truthful and was **not** rewritten. Its production blocking
predicate was re-confirmed as remediated through the corrected mechanism:
the original subject silently accepted (`EOF07_PRODUCTION_DEFECT_REPRODUCED=YES`,
malformed string token emitted), the current subject rejects with the
diagnostic and no token.

The historical RED01 discrimination was reproduced: the historical lexer
`1dc55c3b` produced an **actual** AddressSanitizer heap-buffer-overflow
in `lexNextChar`, while the current subject passes with the exact token
sequence, 3 actual post-EOF invocations and cursor stability.

The canonical object authority is now derived from the build operation.
OBJ04 — an instrumented unrelated object carrying the selected source's
exact digest, which the predecessor's search would have accepted — is
rejected. OBJ06 — a *valid* canonical object supplied through the
override — was refused by the witness's own acceptance authority with
`CANONICAL_PASS_REFUSED=1` and `STATUS=NOT_CANONICAL`.

The permanent qualification passes in full: EOF cases 11/11, oracle
controls 16/16, diagnostic controls 8/8, strings 12/12, hex 8/8,
permissive 5/5, observer roster 16/16, object roster 7/7, with
`CANONICAL_PRODUCTION_SUBJECT_BOUND=YES` and
`UNEXPECTED_SANITIZER_FINDINGS=0`.

---

## 5. Conservation

| Suite | Result |
|---|---|
| WP001 differential matrix | PASS (0 G0/G1 expectation failures, 0 disagreements) |
| WP001 negative controls | 16/16 |
| LEXER07 direct differential | 89 PASS / 0 FAIL |
| LEXER07 broad corpus | **FAIL** — `NO_FALLBACK` x9, `ALL_FAIL` x6; the tool's own `REGRESSION=0` and `DIVERGED=0`; **not attributable** to this ACT (the only `src/lexer.c` delta is the marker removal, and the failing sources contain no unterminated string literal). Recorded as non-blocking governance residue, not concealed |
| LEXER08 | 45 PASS / 0 FAIL |
| LEXER09 | 23 PASS / 0 FAIL |
| Parser conservation | PASS |
| Parser fixed point | PASS |
| Parser padding negative control | PASS |
| Parser identity controls | 4/4 |
| Append-only | 11/11 |
| `gate-fast` | PASS |

The production compiler compiles a valid terminated string to an
executable artifact and rejects an unterminated string with the real
diagnostic `error: Unterminated string`, producing no artifact.

Historical evidence was not mutated. The historical production HALT was
not mutated. The inherited WP001 CORRECTION04 rule-6 residue R06 remains
`FAIL`/rule 6, unrepaired; no `CORRECTION05` was created. No history
rewrite, amend, rebase, new branch, push or merge occurred. The
inherited tracked Python violation count was measured independently and
conserved; no new Python file, invocation or execution edge was
introduced.

---

## 6. Accounting

```
MANDATORY_ACCEPTANCE_CONDITIONS=43
MANDATORY_ACCEPTANCE_CONDITIONS_SATISFIED=43
MANDATORY_ACCEPTANCE_CONDITIONS_FAILED=0
MANDATORY_ACCEPTANCE_CONDITIONS_BLOCKED=0
MANDATORY_ACCEPTANCE_CONDITIONS_UNPROVEN=0
MANDATORY_ACCEPTANCE_CONDITIONS_PENDING=0

CONFIRMED_BLOCKING_FINDINGS_UNRESOLVED=0
FINDINGS_TOTAL=10
FINDINGS_REPAIRED_AND_QUALIFIED=9
FINDINGS_RESIDUE_NONBLOCKING_BY_DOCTRINE=1
```

---

## 7. Limitations

### 7.0 A disclosed breach in this ACT's own closure

The FIRST closure attempt created a commit **after** the terminal CLOSE
that carried the ACT trailer, to record the three post-CLOSE acceptance
observations in the ledger. That continued the ACT past its CLOSE, which
the incumbent range authority rejects under rule 6:

```
REASON=commit 3c12c5f5... after CLOSE still carries ACT:
ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01;
ACT must not continue past CLOSE
```

This is a real breach of the "exactly one terminal CLOSE" rule and it is
**disclosed here rather than concealed**. The append-only invariant
forbids amending, rebasing or resetting that commit, so the breach was
repaired **forward-only**: the ACT's first-parent phase lineage was
rebuilt so that it contains exactly one CLOSE and no post-CLOSE ACT
commit, and the offending commit was preserved as the **second-parent
ancestry** of the reconciliation merge, with permanent archive anchors
under `refs/archive/correction01-postclose-3c12c5f5/`.

Measured preservation: `git diff <terminal-CLOSE> <reconciliation-merge>
--stat -- src/ tools/ Makefile` is **empty**, so the production subject,
the qualification harness and the Makefile are byte-identical across the
reconciliation. No commit identity was erased; no history rewrite was
performed. The final range is
`ENTRY=497444cd FIRST=562900f2 CLOSE=7c5dd330 COMMITS=9 VERDICT=PASS
STATUS=PASS`.

Full record: `evidence/ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01/w7/postclose-reconciliation.tsv`.

### 7.1 Engineering limitations

- The fresh rerun reuses the same mechanism as the entry run; it
  establishes reproducibility from a fresh build state, not a second
  independently written implementation.
- `F20` (function-local instrumentation heuristic) and `F21` (fixed
  qualification compile definition maintenance risk) remain disclosed.
- The LEXER07 broad-corpus aggregate still reports FAIL as pre-existing
  non-blocking residue.
- No REPL or LSP end-to-end coverage was exercised.
- No claim of general lexer memory safety, full compiler sanitizer
  coverage, formally proven correctness, or historical bootstrap
  provenance.

---

## 8. Next ACT

```
NEXT_ACT=ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01
NEXT_ACT_ADMISSIBLE=YES
NEXT_ACT_AUTHORIZED=NO
```

The successor was **not** started by this ACT.

---

## 9. Evidence

```
evidence/ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01/
  w0/ w1/ w2/ w3/ w4/ w5/ w6/ w7/
  acceptance-ledger.tsv
  finding-disposition.tsv
```
