# ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01

**Title:** Repair legacy C lexer unterminated-string rejection, qualify actual production diagnostics, and discharge the EOF07 production HALT.

**Repository:** https://github.com/s1onique/polyc

**Branch:** main

**Factory-Version:** 2

**Class:** BOUNDED PRODUCTION DEFECT REPAIR / HALT REMEDIATION

**Priority:** P1 — mechanically blocking predecessor

**Predecessor:** ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02

**Principal production file:** `src/lexer.c`

**Principal production function:** `lexString()`

**Public API changes:** FORBIDDEN.

**ABI changes:** FORBIDDEN.

**Token representation changes:** FORBIDDEN.

**General lexer refactoring:** FORBIDDEN.

**Historical evidence mutation:** FORBIDDEN.

**Governance implementation changes:** FORBIDDEN.

**Python:** FORBIDDEN.

**New branch / push / merge / history rewrite:** FORBIDDEN.

---

## 0. Mission

The predecessor `ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02` closed
with a PRODUCTION-class HALT:

```
HALT_CLASS=PRODUCTION
BLOCKS_NEXT=YES
VERDICT=HALT_PRODUCTION_EOF07_UNTERMINATED_STRING_CONTRACT_VIOLATED
```

The blocking predicate was a reproducible defect in the production subject:
the legacy C lexer silently ACCEPTED an unterminated string literal. It
emitted a `TK_STR` token and returned a clean terminal `rc 0` with no
diagnostic and no rejection.

This ACT resolves that production defect. It does not merely qualify it.

The principal deliverable is a repaired production lexer that diagnoses or
rejects an unterminated string literal through the incumbent diagnostic
authority.

The secondary deliverable is a durable executable qualification mechanism
that recognizes that production behaviour without confusing it with
crashes, sanitizer findings or arbitrary process termination.

---

## 1. The production defect and its authoritative contract

The intended contract is stated in the production source itself, at the
`done:` label of `lexString()` in `src/lexer.c`:

```c
done:
    /* XXX: Should raise exception if we run out of tokens as it is
     * an unterminated string. */
```

The sibling malformed constructs in the same file already raise:
`"Unterminated char const"`, `"Unterminated #link <...>"` and
`"Unterminated #if"`.

The actual control flow was recovered by inspection, not by assumption:

* `lexString()` is at `src/lexer.c:1066` and has exactly ONE production call

---

## 2. The qualification dependency

The predecessor's harness observed a diagnostic only by the ABSENCE of
return. A correct production repair calling `lexRaise()` would have
terminated the witness process before the case observation existed.

This ACT introduces an ISOLATED DIAGNOSTIC EXECUTION BOUNDARY: a forked
child that runs the REAL production lexer through the REAL public API and
the REAL production diagnostic authority. The parent observes the
termination class and captures the child's diagnostic. A generic nonzero
exit, a signal and a sanitizer finding are each NOT a diagnostic.

The findings F15-F19 were independently adjudicated:

| ID | Finding | Classification | Disposition |
|---|---|---|---|
| F15 | EOF07 cannot recognize a successful production rejection | CONFIRMED_REPRODUCED | REPAIRED by the isolated execution boundary |
| F16 | EOF07 prints unconditional historical failure statements | CONFIRMED | REPAIRED: every reported value is now derived |
| F17 | Final control inventory checks cardinality, not identity | CONFIRMED_STRUCTURALLY | REPAIRED: the exact identity-set predicate is now applied |
| F18 | Inventory pristine/restoration results are assigned, not evaluated | CONFIRMED_STRUCTURALLY | REPAIRED: counters derive from actual predicate results |
| F19 | The lexer-object override seam can present an unrelated object | CONFIRMED_STRUCTURALLY | REPAIRED by a source-binding provenance marker |

F20 (the function-local call-count instrumentation heuristic) and F21 (the
fixed qualification compile definitions) remain registered as disclosed
limitations; they do not block this ACT's qualification.

---

## 3. Authorized scope

| Surface | Authorization |
|---|---|
| `src/lexer.c` | Minimal production correction of `lexString()` termination and diagnostic behaviour |
| `tools/quality/legacy-c-lexer-eof-safety.c` | Outcome-aware diagnostic observation and the F15-F18 corrections |
| `Makefile` | The existing EOF qualification target, including the bounded F19 correction |
| EOF-specific fixtures and expectation files | Required valid/malformed string witnesses |
| New ACT document, HANDOFF, evidence directory | Required |
| `docs/factory/act-handoff-map.tsv` | Additive registration only |
| `docs/ROADMAP.md` | Additive entry |

Everything else is forbidden, including `src/lexer.h`, the production token
representation, the public compiler interfaces, the parser, the assembler,
the JIT, `tools/bootstrap/**`, the frozen historical fixtures, the
governance validators, the historical ACT documents and evidence, and the
ClineMM implementation.

---

## 4. Result

The production defect is repaired and qualified through the permanent
invocation:

```sh
make legacy-c-lexer-eof-qualification
```

The complete string roster `STR01`-`STR12` passes (6 valid, 6 malformed),
the original eleven-case EOF inventory passes unchanged, the sixteen
incumbent QRED controls and the eight new diagnostic controls all pass,
the exact case and control identity sets match, and there are zero
sanitizer findings.

The predecessor's blocking predicate
`EOF07_REQUIRED_MALFORMED_INPUT_CONTRACT_VIOLATED` is discharged by this
ACT's CURRENT executable qualification. The predecessor's historical HALT
verdict and its `HALT_CLASS=PRODUCTION` / `BLOCKS_NEXT=YES` metadata remain
byte-identical and unmutated.

---

## 5. Evidence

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

Handoff:
`docs/factory/HANDOFF-ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01.md`.

---

## 6. Next ACT (recommended, not authorized)

`ACT-POLYC-LEGACY-C-LEXER-CURSOR-SAFETY01`, whose prospective scope remains
the remaining direct cursor reads, the lookahead boundaries, the
block-comment scanner boundaries and the source-frame cursor invariants.

  site (`lexCore`'s `'"'` case at `src/lexer.c:1735`). The only terminator
  actually dispatched in production is `'"'`.
* The loop `while ((ch = lexNextChar(l)) != terminator)` ends either by
  CONSUMING the terminator (the valid path) or because `lexNextChar`
  returned `'\0'` at the production logical end of input, which reaches the
  `done:` label through the `if (!ch || ch == terminator) goto done;` guard
  WITHOUT consuming a terminator.
* `done:` is therefore reached by BOTH a successful termination and by EOF.
  Reaching `done:` is not evidence of either.

The correction introduces one local flag, `terminated`, set ONLY on the
normal loop exit. The diagnostic is raised exactly when the logical end of
the input arrived before the required closing delimiter.

The incumbent diagnostic authority `lexRaise()` (`__noreturn`,
`src/lexer.c:254`) is reused unchanged. No new exception hierarchy, no new
global callback, no new diagnostic transport, no new error-code subsystem
and no test-only production switch were introduced.
