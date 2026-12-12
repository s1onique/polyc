# ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01

**Title:** Repair and qualify the diagnostic observation authority, conserve production semantics, and restore legal successor admission.

**Repository:** https://github.com/s1onique/polyc

**Branch:** main

**Factory-Version:** 2

**Class:** BOUNDED QUALIFICATION CORRECTION

**Priority:** P0

**Predecessor:** ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01

**Principal qualification file:** `tools/quality/legacy-c-lexer-eof-safety.c`

**Principal production file:** `src/lexer.c`

**Public API changes:** FORBIDDEN.

**ABI changes:** FORBIDDEN.

**Token representation changes:** FORBIDDEN.

**General lexer refactoring:** FORBIDDEN.

**General process supervision framework:** FORBIDDEN.

**Cursor safety ACT implementation:** FORBIDDEN.

**Historical evidence mutation:** FORBIDDEN.

**Governance implementation changes:** FORBIDDEN.

**Python:** FORBIDDEN.

**New branch / push / merge / history rewrite:** FORBIDDEN.

---

## 0. Mission

The predecessor repaired a real production defect: the legacy C lexer
silently accepted unterminated string literals and emitted successful
string tokens without diagnostics. That production repair is credible and
was conserved by this ACT.

Independent review then identified defects in the *permanent qualification
mechanism* itself, discrepancies in the witness contracts, and incomplete
conservation and terminality evidence. The predecessor's reported 32/32
acceptance result was not sufficient to discharge those findings.

This ACT made the permanent diagnostic observer trustworthy enough to
support subsequent compiler engineering. It did not enlarge the
qualification framework; it corrected the observer.

### 0.1 Frozen independent-review findings

| ID | Priority | Finding | Disposition |
|---|---|---|---|
| F22 | P0 | Fatal termination can erase prior token-emission observations | REPAIRED_AND_QUALIFIED |
| F23 | P0 | Bounded diagnostic capture can discard sanitizer evidence | REPAIRED_AND_QUALIFIED |
| F24 | P0 | Timeout classification exists without enforced timeout | REPAIRED_AND_QUALIFIED |
| F25 | P1 | Internally contradictory diagnostic observations can be accepted | REPAIRED_AND_QUALIFIED |
| F26 | P0 | STR11 excludes its purported post-NUL suffix | REPAIRED_AND_QUALIFIED |
| F27 | P0 | Production scope and ABI conservation claims omit a new external data symbol | REPAIRED_AND_QUALIFIED |
| F28 | P1 | Source-object provenance can depend on an insufficient digest-marker heuristic | REPAIRED_AND_QUALIFIED |
| F29 | P1 | Modified hexadecimal escape behavior is not adequately qualified | REPAIRED_AND_QUALIFIED |
| F30 | P1 | Permissive-mode conservation is not established | REPAIRED_AND_QUALIFIED |
| F31 | P1 | Final-subject identity and post-CLOSE authority are unresolved | RESIDUE_NONBLOCKING_BY_DOCTRINE |

Each finding received one evidence-supported adjudication and one
authoritative disposition. None disappeared from the inventory. None was
closed by changing documentation. No implementation was performed to
satisfy a hypothesis that independent execution disproved — and in fact
none was disproven, so all nine confirmed findings were repaired and
qualified.

### 0.2 Execution directive

An operator-authorized execution ACT: proceed autonomously through
reconciliation, reproduction, correction, verification, evidence
production and legal terminal closure. A runtime completion attestation,
artifact-existence receipt, successful build, or passing predicate-level
test is NOT a substitute for the required engineering observations.

---

## 1. What was actually wrong

Five of the findings were defects in the *observer*; the delivered
qualification harness was not faithfully observing the production
execution it claimed to observe.

**F22 — token loss on fatal termination.** The collector learned the
token count only from a report the child wrote *after* its token loop
finished. Any fatal diagnostic inside the loop destroyed every prior
token observation. The controlled reproductions OBS02 and OBS03 were
**ACCEPTED** with `TOKEN_COUNT=0` while the controlled child had emitted
1 and 3 tokens respectively. "No token" was indistinguishable from "a
token was emitted, then the child died".

**F23 — sanitizer evidence discarded at the capture bound.** The
diagnostic capture was bounded at `DIAG_MAX_CAPTURE=512`, and the
sanitizer scan ran only over the retained prefix. Evidence beyond the
bound was silently discarded. The bound, not the scanner, was the defect.

**F24 — a timeout that could never fire.** `DGO_TIMEOUT` was declared
with **zero assignment sites** (`grep -c 'DGO_TIMEOUT *='` returned 0 at
the entry subject), and the only `waitpid` was the unbounded blocking
`waitpid(pid, &status, 0)`. OBS10 and OBS11 never returned from the
delivered collector at all; they hit an external 15-second guard and
left **orphaned running children** (observed pids 52479 and 52513).

**F25 — contradictory observations accepted.** The acceptance predicate
consulted only the *derived* outcome class and never re-checked the raw
exit status, so OBS08 was accepted with `EXIT_STATUS=3` against a
frozen contract requiring exactly 1. OBS15 was accepted on the strength
of a discriminator appearing in unrelated prose.

**F26 — STR11's post-NUL suffix did not exist.** An independent byte
measurement (not derived from the harness's declared constant) showed
`STORAGE_EXTENT_STRLEN=2 DECLARED=3 BYTES=22 61`, i.e. the fixture
literal's storage ended at the embedded NUL and the purported `'b'` suffix
was absent. The witness could never deliver its intended bytes.

**F27 — an unnecessary external symbol in production.**
`ecc_qual_lexer_source_binding[]` was an externally linked data symbol in
the production translation unit, existing only to feed the qualification's
digest marker. It appeared in the ordinary production lexer object's
symbol table.

**F28 — provenance from a heuristic rather than authority.** The canonical
source-object binding was established by searching the object for *any*
64-hex-digit string and comparing it to the source digest. Any unrelated
object carrying a matching digest would satisfy it.

**F29/F30 — unmeasured hexadecimal and permissive behavior.** The
predecessor's production change affected string escape handling, and the
qualification covered no hexadecimal case and no `CCF_PERMISSIVE` case, so
neither path had any observed contract.

**F31 — the predecessor's own subject confusion.** The entry commit
`966b3883` carries no ACT-like trailer, modifies only the predecessor
acceptance ledger, and is not a second external receipt. The predecessor
ledger's `FINAL_HEAD=e0ffb591` therefore predates its own container.

---

## 2. What was corrected

| Subject | Change |
|---|---|
| `tools/quality/legacy-c-lexer-eof-safety.c` | Incremental per-token observation; streaming complete-stream diagnostic classification with bounded display; one absolute `CLOCK_MONOTONIC` deadline covering child execution, token collection, diagnostic collection and child termination; bounded child cleanup with reaping; fail-closed acceptance predicate that re-checks raw fields and requires a production-diagnostic context for the discriminator; mode-gated canonical acceptance |
| `Makefile` | The qualification target's canonical build receipt now derives source→object binding from the actual dedicated compile authority instead of a digest-string search; the mode gate is consumed by the final acceptance authority |
| `src/lexer.c` | The qualification-only marker symbol was **removed entirely**. No lexer state, token, diagnostic or control flow depended on it. The predecessor's string-termination repair was conserved unchanged. |

The production delta is therefore a *removal*, not a semantic change. The
predecessor's string repair — the `terminated` guard in `lexString()` and
the `Unterminated string` diagnostic — is intact and was re-qualified
through the production route.

---

## 3. How the corrections were qualified

### 3.1 The observer roster

The frozen `OBS01..OBS16` roster is executed against the **delivered**
observer, never a separately reimplemented one. At entry, OBS01, OBS07,
OBS09 and OBS14 were already correct; OBS02, OBS03, OBS04, OBS06, OBS08
and OBS15 were defects; OBS10 and OBS11 never returned; OBS12 and OBS13
were not yet executable. After the correction all sixteen execute and
pass with their expected classifications.

The roster is not a source of false confidence: the historical RED01
discrimination (§3.4) demonstrates the same mechanism producing a FAIL
for a genuinely defective subject.

### 3.2 Layer separation

`L1 = ACCEPTANCE_PREDICATE_CONTROLS`, `L2 = ACTUAL_COLLECTOR_EXECUTION_CONTROLS`,
`L3 = ACTUAL_PRODUCTION_WITNESSES`. Passing L1 cannot satisfy L2 or L3;
passing L2 cannot satisfy L3. The canonical binding is established at L3
only.

### 3.3 The production pair

The original defective production subject and the current production
subject were executed through the **same** mechanism, differing only in
the selected subject (`EOF_QUAL_LEXER_SRC`). Same input bytes, same route,
same expectation, same observer, same sanitizer configuration.

- Original `6f2e5f4c`: `EOF07_ACTUAL_DIAGNOSTIC_OBSERVED=NO`,
  `EOF07_ACTUAL_REJECTION_OBSERVED=NO`,
  `EOF07_ACTUAL_TOKEN_EMISSION=MALFORMED_STRING_TOKEN_EMITTED`,
  `EOF07_PRODUCTION_DEFECT_REPRODUCED=YES`, 23 failures, exit 2.
- Current: diagnostic observed, rejection observed, no token emission,
  `EOF07_CONTRACT=SATISFIED`, 0 failures, exit 0.

The historical production HALT `HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED`
was historically truthful. It was **not** rewritten. Its production
blocking predicate was re-confirmed as remediated through the corrected
mechanism.

### 3.4 Historical RED01 discrimination

The historical defective lexer `1dc55c3b` was reexecuted through the same
durable route and produced an **actual** AddressSanitizer heap-buffer-overflow
in `lexNextChar`:

```
==40294==ERROR: AddressSanitizer: heap-buffer-overflow ...
SUMMARY: AddressSanitizer: heap-buffer-overflow (...) in lexNextChar+0x3c0
==40294==ABORTING
```

The current subject passes RED01 with the exact token sequence, 3 actual
post-EOF invocations and cursor stability. The omission control is
conserved: the historical subject failed the *whole* contract, so the
RED01 discrimination is specific and not an artifact of a blanket
historical failure.

### 3.5 Canonical object authority

The qualification-only marker was removed, so it is absent (0
occurrences) from the ordinary production lexer object, the final `hcc`,
the dedicated qualification object and the qualified binary. The canonical
binding is now derived from authority over the build operation:

```
SELECTED_SOURCE -> ACTUAL_DEDICATED_COMPILE_COMMAND -> FRESH_DEDICATED_OBJECT
                -> ACTUAL_QUALIFICATION_LINK -> ACTUAL_EXECUTABLE -> ACTUAL_WITNESS_EXECUTION
```

OBJ04 is the decisive control: an instrumented unrelated object carrying
the selected source's **exact** digest — which the predecessor's
digest-marker search would have reported as ESTABLISHED — is **rejected**.
OBJ06 is the decisive mode control: a *valid* canonical object supplied
through the override ran the complete roster and was then refused by the
witness's own acceptance authority (`CANONICAL_PASS_REFUSED=1`,
`STATUS=NOT_CANONICAL`). The refusal came from the mode, not from an
incidental instrumentation failure.

---

## 4. Conservation

The incumbent suites were executed, not summarized:

- WP001 differential matrix PASS with 16/16 negative controls.
- LEXER08 45/0, LEXER09 23/0, LEXER07 direct differential 89/0.
- Parser conservation PASS, parser fixed point PASS, padding negative
  control PASS, parser identity controls 4/4.
- Append-only 11/11, `gate-fast` PASS.
- The production compiler compiles a valid terminated string to an
  executable artifact and rejects an unterminated string with the real
  diagnostic `error: Unterminated string`, producing no artifact.

### 4.1 A failure that is reported rather than concealed

`LEXER07`'s broad-corpus phase reports **FAIL** (`NO_FALLBACK` x9,
`ALL_FAIL` x6). It is recorded honestly and adjudicated:

- the tool's own semantic gates report `REGRESSION=0` and `DIVERGED=0`;
- this ACT's only `src/lexer.c` delta is the removal of the qualification
  marker, and no lexer state, token, diagnostic or control flow depended
  on it;
- the failing sources contain no unterminated string literal
  (`bitvec.HC` has zero such matches yet is `ALL_FAIL`).

It is therefore **not attributable** to this ACT and is recorded as
non-blocking governance residue under `docs/factory/DOCTRINE.md` §25. It
was not silently fixed, and it was not used to excuse a required gate.

### 4.2 Preserved residue

The inherited `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04`
rule-6 residue R06 (`09009b921b8bdbd5afbe5894fb4cf8c9cf571501`) remains
`FAIL`/rule 6, unrepaired. No `CORRECTION05` was created. No historical
PASS was manufactured.

---

## 5. Terminal disposition

```
VERDICT=PASS
DISPOSITION=LEGACY_C_LEXER_DIAGNOSTIC_OBSERVATION_AUTHORITY_SOURCE_QUALIFIED
```

The successor `ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01` is **admissible**
but **not authorized**, and was not started.

---

## 6. Evidence

```
evidence/ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01/
  w0/ w1/ w2/ w3/ w4/ w5/ w6/ w7/
  acceptance-ledger.tsv
  finding-disposition.tsv
```

The acceptance ledger carries all 43 mandatory conditions with the actual
observation that discharged each one. The finding disposition carries all
ten findings with root cause, correction subject, adverse control and
restored positive control.

## 7. Limitations

- The fresh rerun reuses the same mechanism as the entry run; it
  establishes reproducibility from a fresh build state, not a second
  independently written implementation.
- `F20` (function-local instrumentation heuristic) and `F21` (fixed
  qualification compile definition maintenance risk) remain disclosed
  limitations.
- No REPL or LSP end-to-end coverage was exercised.
- No claim is made of general lexer memory safety, full compiler
  sanitizer coverage, formally proven correctness, or historical
  bootstrap provenance.
