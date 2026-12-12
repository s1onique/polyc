# ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02

**Title:** Make the durable legacy C lexer EOF qualification executable, discriminating, source-bound and fail-closed.

**Repository:** https://github.com/s1onique/polyc

**Branch:** main

**Factory-Version:** 2

**Class:** BOUNDED EXECUTABLE QUALIFICATION REPAIR

**Priority:** P1

**Predecessor:** ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01

**Production semantic changes:** FORBIDDEN.

**Historical evidence mutation:** FORBIDDEN.

**Governance implementation changes:** FORBIDDEN.

**Python:** FORBIDDEN.

**New branch / push / merge / history rewrite:** FORBIDDEN.

---

## 0. Mission

Make the permanent EOF qualification invocation

```sh
make legacy-c-lexer-eof-qualification
```

an independently discriminating, source-bound, fail-closed mechanism.

The principal deliverable is executable discrimination, not narrative assurance
that discrimination exists.

## 1. Why

ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01 repaired a genuine production EOF
boundary defect in `src/lexer.c`.  ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01
improved that qualification, but external review established eight further
qualification deficiencies (F07-F14) and five evidence-accounting limitations
(RQ01-RQ05).

All eight deficiencies were independently adjudicated in this ACT and all eight
were REPRODUCED.  F07 was reproduced decisively by executable adverse
experiment: the historical defective lexer was ACCEPTED by the predecessor's
permanent mechanism with `STATUS=PASS` and exit 0, while the same source
produced the original AddressSanitizer heap-buffer-overflow in `lexNextChar`
once instrumented.

## 2. Scope

### allowed

- `tools/quality/legacy-c-lexer-eof-safety.c`
- `Makefile` (the EOF qualification target and its narrowly required dependencies)
- EOF-specific fixture or expectation files
- EOF-specific PolyC verification code
- EOF-specific bootstrap glue
- this ACT document, its HANDOFF, and its evidence directory
- `docs/factory/act-handoff-map.tsv` (additive registration)
- `docs/ROADMAP.md` (additive entry)

### forbidden

- `src/**`, `tools/bootstrap/**`
- the production lexer, driver and parser implementations
- public compiler interfaces, token representation, production selectors
- the existing WP001 oracle and negative-control implementations
- frozen historical fixtures and mutation manifests
- `AGENTS.md`, `docs/factory/DOCTRINE.md`, Factory validators
- ClineMM implementation or configuration
- historical ACT documents, HANDOFF documents and evidence directories

## 3. Binding identities

```text
ENTRY_HEAD=1178b3120bbfe4ddd99bc43d04c6527d1e2577c8
ENTRY_TREE=b2ff72a373471de0a8a0e0d8523dcc9263ec4a13

PREDECESSOR_CORRECTION01_CLOSE=8de1f66c16105671deffc15725f953f4159e5544
PREDECESSOR_CORRECTION01_EVIDENCE=223b4804862e1b2c9d9b360229f5e76e038286a9
ORIGINAL_EOF_ACT_CLOSE=31c325c36c1eac9ff89771ecdfab7f97bd9c052d
CORRECTION04_CLOSE=be9bce98db7bafb794b6074ead1f34bc73aa44c2
CORRECTION04_RULE6_OFFENDING_COMMIT=09009b921b8bdbd5afbe5894fb4cf8c9cf571501

HISTORICAL_DEFECTIVE_LEXER=1dc55c3b44257792038edc50927c7d25068bb0b0
HISTORICAL_DEFECTIVE_SRC_LEXER_C_SHA256=4e083ce339aa27a11307a3102ce77a7eaca4ea4ada2b197793d9d752f68bd213
ACCEPTED_REPAIRED_LEXER=9d651fd39b8d05e8477a00147800087bdc88d98e
REPAIRED_SRC_LEXER_C_SHA256=bbd7eb471bdb89ca33e678cba4c3100fedcb66766ca9579d62a072c79058801b
PRESERVED_SRC_LEXER_H_SHA256=6bc46f3be938c6fae99095d8cf0b1f07104bbf9fc1dfb248aaa3cd5dd721c5f9
```

## 4. Work packages

- **W0** Reconcile entry, admission and scope.
- **W1** Establish the executable qualification RED for F07-F14.
- **W2** Correct the permanent sanitizer build path (dedicated instrumented
  lexer object, fail-closed instrumentation validation, source selection for the
  historical RED subject).
- **W3** Unify and strengthen the executable EOF observations (common
  observation and acceptance path, exact token content, measured repeated EOF,
  embedded-NUL length, EOF07 adjudication).
- **W4** Complete inventory validation, adverse controls and bounded
  conservation.
- **W5** Truthful terminality and completion.

## 5. Mandatory acceptance conditions

Thirty mandatory acceptance conditions (AC01-AC30) are recorded in
`evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02/acceptance-ledger.tsv`.

AC19 (the EOF07 diagnostic/rejection contract) is **NOT SATISFIED**: the
authoritative production contract requires a diagnostic or rejection for an
unterminated string literal and the production lexer silently accepts it.
The witness is preserved and the production repair is out of this ACT's scope.

## 6. Terminal disposition

The terminal disposition is a production-class HALT, not a PASS.  The
qualification infrastructure itself is repaired and discriminating; the
residual is a genuine production defect that this ACT may not repair.

The recommended successor is the smallest production repair ACT for the
unterminated-string diagnostic, not another qualification-only correction.

## 7. Evidence contract

```text
evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION02/
  w0/identity-admission-scope.tsv
  w1/qualification-red.tsv
  w2/sanitizer-qualification.tsv
  w3/eof-observations.tsv
  w4/negative-controls.tsv
  w4/conservation-and-reconciliation.tsv
  acceptance-ledger.tsv
```
