# HANDOFF-ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01

ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01

VERDICT

PASS

DISPOSITION=LEGACY_C_LEXER_DIAGNOSTIC_DEPENDENCY_READY_WITH_HISTORICAL_PROCESS_RESIDUE

CURRENT_ACT_ADMISSION=LEGAL
CURRENT_ENGINEERING_QUALIFICATION=PASS
CURRENT_PROCESS_CONSERVATION=PASS

PREDECESSOR_PROCESS_CONSERVATION=FAIL
PREDECESSOR_HISTORICAL_BREACH_PRESERVED=YES
PREDECESSOR_REPORTED_ACCEPTANCE=43/43
PREDECESSOR_INDEPENDENT_ACCEPTANCE=NOT_ESTABLISHED

MANDATORY_PRECLOSE_ACCEPTANCE_TOTAL=24
SATISFIED=24
FAILED=0
BLOCKED=0
UNPROVEN=0
PENDING=0

---

## 1. Identity

| Field | Value |
|---|---|
| Repository | https://github.com/s1onique/polyc |
| Local repository | /Volumes/UserData/Users/chistyakov/Projects/SPbNIX/polyc |
| Branch | main |
| Expected entry HEAD | `097350a2e6863474caf678cddfb2a1e4929ec5a9` |
| Actual entry HEAD | `097350a2e6863474caf678cddfb2a1e4929ec5a9` (exactly as expected) |
| Entry tree | `dd07f2799d72705a0ad7c6d94f46541d309b8867` |
| RED subject | `18c8990fb22b7e932fc8a5f2d4f84204bab49d3f` |
| W2 implementation subject | `faa18f3828448b9b70d6249616cc9a6f6e6a758f` |
| W3 implementation subject | `a40b3257efcf49cc27ee98bbee859f6e998294d5` |
| W4 implementation subject | `b83acfdb24245b2e0863f2fbc1ca95f5b4f6bf8e` |
| W5 evidence subject | `3bbb7c3a5b7badd7f9d6374b113067c6ac4f7319` |
| Close | (assigned by the terminal CLOSE commit) |

The expected entry head and the actual entry head are IDENTICAL. No
entry-identity reconciliation was required.

---

## 2. What this ACT did

The predecessor delivered substantial engineering improvements to the
legacy C lexer diagnostic qualification mechanism. Those improvements
are conserved. This ACT resolved eight specific remaining findings
(F32–F39) without reopening the historical qualification program, and
without attempting to make the predecessor's historical process
violation disappear.

### 2.1 The observer lifecycle (F35, F36)

The delivered observer consumed its two communication channels
strictly sequentially, the token stream was read outside the main
deadline, the only child-status collection was reached only when the
diagnostic stream had ended, and the cleanup escalation ended in an
unbounded blocking `waitpid()`.

Both parent read descriptors are now nonblocking and both are in the
poll set. The token stream is parsed incrementally with an explicit
partial-record state, because a pipe is a byte stream and one read is
not necessarily one complete protocol record. Child status is
collected with `waitpid(WNOHANG)` on every iteration. The lifecycle
state is independent: channel openness, child running/exit/reaped,
deadline expiry, collection failure, cleanup required and cleanup
failure are tracked separately. The unbounded blocking wait is gone;
cleanup escalates `SIGTERM` to `SIGKILL` and reaps with a bounded
`waitpid(..., WNOHANG)`. A child the observer terminated can never
satisfy the normal-completion test.

### 2.2 The whole-observer roster (F37)

The predecessor reported `OBSERVER_CONTROLS_PASSED=16/16` while its own
detailed evidence reported `COLLECTOR_CONTROLS_EXECUTED=14`. The
OBS01–OBS16 identity set existed only in the untracked
`build/w1probe/obsprobe.c`, with 13 entries that omitted OBS12 and
OBS13; the permanent harness contained no OBS identifiers at all.

The roster is now permanent in `tools/quality/legacy-c-lexer-eof-safety.c`.
Every one of the original sixteen identities runs a real child over the
actual observation transport and is collected by the actual delivered
collector, with a frozen expected class per entry. OBS12 exercises a
permanent collection failure — the controlled child writes a partial
token protocol record and closes the channel, so the actual parser
derives the malformed state; the seam does not assign the outcome.
OBS13 transports malformed protocol data — the record header carries an
unknown class byte and the actual collector derives the invalid
observation; the decoder is not called directly.

### 2.3 The canonical mode authority (F38)

The qualification mode was derived only from the presence of the
presented-object override, so any alternate selected source received
`CANONICAL_QUALIFICATION`. This was reproduced executably: a
byte-identical copy of `src/lexer.c` was reported as a canonical
production qualification with `CANONICAL_PASS_ELIGIBLE=YES` and exit 0.

The canonical mode now requires both a presented-object override to be
absent and the selected source to be the current production source.
Otherwise the mode is `HISTORICAL_SUBJECT_CONTROL`, which reports its own
semantic result but is never attributed to the current production
subject. Both mode-derivation sites derive the mode from one condition,
and the witness's own acceptance authority remains the consumer, so a
printed label is not enforcement.

---

## 3. Gates

| Gate | Result |
|---|---|
| Permanent qualification (fresh rebuild) | PASS — EOF 11/11, QRED 16/16, DNEG 8/8, string 12/12, hex 8/8, permissive 5/5, whole-observer 16/16, FLOW 4/4, LIFE 5/5, MODE 6/6 |
| `EOF_SAFETY_FAILURES` | 0 |
| `CANONICAL_PASS_REFUSED` | 0 |
| `PREDICATE_ONLY_SUBSTITUTIONS` | 0 |
| `MISSING_REQUIRED_COLLECTOR_CONTROLS` | 0 |
| WP001 matrix | PASS — DIFFERENTIAL=PASS, G0/G1 expectation failures 0, disagreements 0 |
| WP001 negative controls | 16/16 — SUITE=PASS, SUITE_SENSITIVE=16 |
| LEXER07 direct differential | 89 PASS / 0 FAIL |
| LEXER08 | 45 PASS / 0 FAIL |
| LEXER09 | 23 PASS / 0 FAIL |
| Parser conservation | PASS — 9 object-identity checks PASS, fixed point PASS |
| `GATE_FAST` | PASS — diff-check, shell-syntax, doc-invariants, large-file-guard, factory-closure-status |
| `GATE_PUSH` | PASS — build, install, gep01, aot, jit, lsp, diff-check |
| Append-only | 11/11 |

The incumbent suites were executed **serially**. On a first concurrent
pass LEXER09 and WP001 NC07 failed through the documented
`/tmp/holyc-asm.s` fixed-path scratch-file race — the compiler writes
its intermediary assembly to that exact path, and the Makefile's own
pristine-suite target holds an exclusive lock on it for that reason.
Both passed when re-run serially. The failures were an
execution-scheduling artifact of this session, not a regression: the
production sources are byte-identical to the entry head.

---

## 4. Scope

| Field | Value |
|---|---|
| Files changed | `Makefile` (qualification mode derivation), `tools/quality/legacy-c-lexer-eof-safety.c`, the ACT document, this ACT's own evidence, this HANDOFF, the handoff-map row, the ROADMAP status row |
| `git diff --exit-code 097350a2..HEAD -- src/ tools/bootstrap/` | empty |
| `PRODUCTION_SOURCE_DELTA` | 0 |
| `PUBLIC_API_DELTA` | 0 |
| `ABI_IMPLEMENTATION_DELTA` | 0 |
| `TOKEN_REPRESENTATION_DELTA` | 0 |
| `PRODUCTION_SEMANTICS_CHANGED` | NO |
| `LLVM_CHANGED` | NO |
| `ABI_REPAIR_CHANGED` | NO |
| `CURSOR_SAFETY_IMPLEMENTATION` | NO — that is the successor ACT's subject |
| `NEW_PYTHON_FILES` | 0 |

`src/lexer.c` (sha256 `e63261e1e90a775c1edd190e2b268f23b0fce6ab5e9a0d696a05d5defd472930`)
and `src/lexer.h` (sha256 `6bc46f3be938c6fae99095d8cf0b1f07104bbf9fc1dfb248aaa3cd5dd721c5f9`)
are byte-identical to the entry head, so the predecessor's measured
production symbol removal is conserved exactly.

---

## 5. Findings

| ID | Final disposition |
|---|---|
| F32 | CONFIRMED_HISTORICAL_RESIDUE_NONBLOCKING — the unauthorized merge and lineage reconstruction are preserved and disclosed; no repair was attempted and none is possible |
| F33 | CONFIRMED_HISTORICAL_RESIDUE_NONBLOCKING — the predecessor's committed `NO_MERGE_OCCURRED` assertion is preserved unchanged and its meaning is corrected additively |
| F34 | CONFIRMED_REPAIRED_AND_QUALIFIED — the reported identities were resolved into their explicit roles against the immutable commit objects |
| F35 | CONFIRMED_REPAIRED_AND_QUALIFIED |
| F36 | CONFIRMED_REPAIRED_AND_QUALIFIED |
| F37 | CONFIRMED_REPAIRED_AND_QUALIFIED |
| F38 | CONFIRMED_REPAIRED_AND_QUALIFIED |
| F39 | UNPROVEN — the predecessor's cited receipt contains no `GATE_PUSH` row; no historical PASS was manufactured |

The full detail is in `evidence/ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01/w6/finding-disposition.tsv`.

---

## 6. Residue

| Priority | Item |
|---|---|
| P0 | none |
| P1 | none blocking |
| P2 | `LEXER07_BROAD_CORPUS=FAIL` — `FAIL_S0=15`, `FAIL_S1=6`, `FAIL_S2=6`, `FAIL_S3=6`, `REGRESSION=0`, `DIVERGED=0`, `PASS_MISMATCH=9`, `HISTORICAL_S0_FALLBACKS_USED=0`. The predecessor's exact figures. The direct differential qualification passes 89/89 on the same subject and run. Preserved as disclosed nonblocking residue; broad-corpus repair was explicitly out of scope |
| P2 | The predecessor's historical process breach (F32/F33) remains a disclosed historical fact. A first-parent validator PASS on the current subject is not full historical compliance, and the current engineering success does not erase it |
| P2 | F39 remains UNPROVEN. The current ACT's own gate-push passes, but current success cannot retroactively establish predecessor execution success |

---

## 7. Disclosure of limitations

- The fresh rerun establishes fresh-state reproducibility, **not** an
  independent reimplementation. No such claim is made.
- The F38 repair binds the subject by path and content identity at the
  build authority; it does not re-establish the historical production
  witnesses, which W5 executed separately.
- The production discrimination was observed under the historical-source
  mode for the historical subjects. Both the semantic result and the
  mode decision are recorded for each; the mode refusal alone was never
  treated as proof of the semantic result, and the semantic result alone
  was never treated as proof of the mode decision.
- The claim that the absence of unterminated strings alone proves
  non-attribution of the broad-corpus residue is **not** made. The
  attribution rests on the byte-identical production sources, the tool's
  own zero `REGRESSION` and zero `DIVERGED` counters, and the
  pre-existing failing corpus.
- No new exhaustive binary ABI qualification is claimed; the ABI is
  unchanged because the production sources are byte-identical.
- The `OBJ01..OBJ07` object-control roster is preserved and is not
  replaced by the source-mode roster; the two rosters are distinct
  layers and are not unioned anywhere.

---

## 8. Next act

| Field | Value |
|---|---|
| `DIAGNOSTIC_OBSERVATION_DEPENDENCY_READY` | YES |
| `NEXT_ACT` | `ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01` |
| `NEXT_ACT_ADMISSIBLE` | YES |
| `NEXT_ACT_AUTHORIZED` | NO |
| `NEXT_ACT_STARTED` | NO |

`CURRENT_REQUIRED_ENGINEERING_PREDICATES=PASS`.
`PREDECESSOR_HISTORICAL_PROCESS_BREACH_PRESERVED=YES`.
`PREDECESSOR_PROCESS_BREACH_BLOCKS_SUCCESSOR=NO` — the breach is
preserved as disclosed residue and does not block the successor under
the incumbent doctrine recorded in `w0/admission.tsv`.

---

## 9. Evidence

All evidence is under
`evidence/ACT-POLYC-LEGACY-C-LEXER-DIAGNOSTIC-TERMINAL-RECONCILIATION01/`:

```text
w0/  admission.tsv, complete-lineage.tsv, identity.tsv,
     reference-inventory.tsv, validator-results.tsv
w1/  entry-baseline.tsv, finding-adjudication.tsv, frozen-controls.tsv,
     historical-acceptance-reconciliation.tsv,
     terminal-identity-reconciliation.tsv
w2/  observer-lifecycle-contract.tsv, backpressure-red-green.tsv,
     termination-red-green.tsv, cleanup-observations.tsv
w3/  obs12-collector-control.tsv, obs13-collector-control.tsv,
     whole-observer-inventory.tsv, layer-separation.tsv
w4/  canonical-mode-contract.tsv, source-mode-red-green.tsv,
     predecessor-gate-reconciliation.tsv
w5/  permanent-qualification.tsv, production-discrimination.tsv,
     production-conservation.tsv, incumbent-gates.tsv,
     broad-corpus-reconciliation.tsv, fresh-rerun.tsv
w6/  finding-disposition.tsv, acceptance-ledger.tsv,
     process-conservation.tsv, preclose-checklist.tsv
```

The final terminal observations T01 (actual close and immediate range
validation), T02 (final subject and process conservation) and T03
(successor admission) are delivered in the terminal report, not here.
