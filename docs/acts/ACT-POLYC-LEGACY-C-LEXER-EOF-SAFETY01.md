# `ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01`

**Title:** Repair the legacy C lexer's EOF boundary safety defect, establish
executable memory-safety witnesses, and conserve the qualified PolyC
self-hosting compiler routes.

**Repository:** `https://github.com/s1onique/polyc`

**Branch:** `main`

**Class:** BOUNDED PRODUCTION CORRECTNESS REPAIR

**Priority:** P0

**Factory-Version:** 2

**Predecessor:** `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04`
(`PASS` engineering verdict; its Factory range currently reports
`FAIL` under rule 6, residue `R06`, at commit
`09009b921b8bdbd5afbe5894fb4cf8c9cf571501`). The predecessor's history is
PRESERVED and NOT mutated by this ACT.

**Production semantic changes:** **BOUNDED AUTHORIZATION**. The measured
production delta of this ACT is confined to `src/lexer.c`.

**Driver ownership change:** **FORBIDDEN**.
**Selector default change:** **FORBIDDEN**.
**Governance implementation change:** **FORBIDDEN**.
**Historical evidence mutation:** **FORBIDDEN** (F14).
**CORRECTION05:** **FORBIDDEN**.
**Python:** **FORBIDDEN**.
**New branch / history rewrite / push / merge:** **FORBIDDEN**.

**Entry head:** `1dc55c3b44257792038edc50927c7d25068bb0b0`

---

## 0. Mission

Repair the independently registered `LEGACY_C_LEXER_EOF_OVERREAD` defect in
the legacy C compiler's `lexNextChar` implementation, establish executable
memory-safety witnesses against the actual production lexer, and conserve
the qualified WP-001 compiler routes.

The objective is not to silence a sanitizer diagnostic. It is to establish
that the legacy C lexer respects its input-storage boundary, implements a
defined EOF transition, and preserves the existing compiler's valid-input
semantics.

### 0.1 Required terminal outcome

```text
DISPOSITION=LEGACY_C_LEXER_EOF_SAFETY_SOURCE_QUALIFIED
```

### 0.2 Non-substitution principle

```text
SANITIZER_CLEAN            != BEHAVIORALLY_CORRECT
G0_G1_AGREEMENT            != INDEPENDENT_EXPECTATIONS_SATISFIED
BUILD_SUCCESS              != MEMORY_SAFETY_QUALIFIED
SYMBOL_PRESENT             != IMPLEMENTATION_CAUSALLY_ACTIVE
LEDGER_ATTESTED            != ACCEPTANCE_CONDITION_SATISFIED
ENGINEERING_PASS           != FACTORY_RANGE_PASS
PREDECESSOR_RESIDUE_DISCLOSED != PREDECESSOR_RESIDUE_REPAIRED
```

---

## 1. Root cause

`lexNextChar` obtained every input byte from a single place and decided
"is this EOF?" by asking whether that one byte was NUL. It had NO access
to the logical input length: neither `Lexer` nor `LexFile` carried an
extent the cursor was compared against. EOF detection therefore rested on
an INCIDENTAL property of the input -- that a NUL byte happened to sit at
the logical end.

`lexReadfile` (`src/lexer.c:673`) allocates `len+1` and writes
`buf[len] = '\0'`, so the file route happens to satisfy that property.
`lexPushString` (`src/lexer.c:737`) takes a caller buffer and a length
VERBATIM and promises no sentinel, and the REPL (`src/repl.c:1331`) and the
LSP (`src/lsp.c:254`) both use that route. On such an input the read is
one byte past the valid input-storage extent, and the cursor was then
advanced past the logical end as well, so the overread repeats and is not
bounded by the input.

### 1.1 The correction

A directly necessary helper, `lexAtInputEnd`, reports whether the cursor
has reached the logical end of the CURRENT input, using the length the
caller ALREADY supplies: `LexFile->src->len`, maintained by
`lexPushFile` (line 707) and `lexPushString` (line 741). Both reads in
`lexNextChar` are guarded by it, and the file-pop branch no longer advances
the cursor past the end of a popped file that is already at its logical
end.

The sentinel contract is preserved exactly: a NUL byte inside the input is
still logical EOF and `lexNextChar` still returns `'\0'`, which `lexCore`
maps to "end of input". The only new case is an input that ends WITHOUT a
sentinel, which previously read out of bounds. For every input whose
length the lexer already knew, the guard is false at every byte the
incumbent read, so the token stream is byte-for-byte the incumbent's.

No new caller obligation is created: the bound used is the length callers
already pass.

### 1.2 Production delta

```text
PRODUCTION_FILES_CHANGED=1  (src/lexer.c)
PRODUCTION_FUNCTIONS_CHANGED=1  (lexNextChar, plus the directly
                                 necessary static helper lexAtInputEnd)
PUBLIC_API_DELTA=0
ABI_DELTA=0
TOKEN_REPRESENTATION_DELTA=0
DRIVER_SELECTOR_DELTA=0
INPUT_OWNERSHIP_DELTA=0
UNAUTHORIZED_UNRELATED_CHANGE=0
```

`src/lexer.h` is byte-identical.

---

## 2. The RED

A 6-byte input pushed through the production `lexPushString` route with a
tight `malloc(6)` produces, under AddressSanitizer:

```text
ERROR: AddressSanitizer: heap-buffer-overflow
READ of size 1 at 0x000107b00716
    #0 lexNextChar+0x188
    #1 lexCore+0x1b8
    #2 lex+0x2c
0x000107b00716 is located 0 bytes after 6-byte region
```

The faulting frame is the production function itself and the faulting
address is exactly one byte past the logical end of the input. The witness
drives the REAL production public entry point `lex()`; it does NOT copy,
shadow or re-implement `lexNextChar`.

The eight-case EOF roster on sentinel-terminated buffers passes 8/8 with
no ASAN finding, so the roster is a CONSERVATION witness and RED01 is the
RED.

Ten properties (S01..S10) were frozen in
`evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01/w2/eof-safety-contract.tsv`
before any correction.

---

## 3. Authorization and limits

The authorized production path is `src/lexer.c`, limited to `lexNextChar`
and the smallest directly necessary supporting logic. A directly related
helper in the same file may be modified if its causal necessity is
established.

Authorized verification scope: focused lexer regression fixtures, a
bounded native C memory-safety harness
(`tools/quality/legacy-c-lexer-eof-safety.c`), existing PolyC
quality-test infrastructure, a Makefile target for reproducible EOF
qualification, ACT-specific shell orchestration where permitted, and a
sanitizer-enabled local build configuration that does not change
production defaults.

NOT authorized: existing compiler oracle assertions, existing frozen WP-001
case contracts, any other ACT's evidence, governance implementation.

### 3.1 Non-goals

| Finding or subsystem                             | Disposition                                                |
| ------------------------------------------------ | ---------------------------------------------------------- |
| R01 directory-shaped `FileRead` observation hang | Preserve; separate ACT                                     |
| R02 existing Python files and execution edges    | Preserve; separate ACT                                     |
| R03 unlanded F-POLYC-TOOLS checker               | Preserve; separate ACT                                     |
| R04 legacy C lexer EOF overread                  | **Repair in this ACT**                                     |
| R05 remaining D01-D10 compiler findings          | Preserve, except the specifically authorized R04 defect     |
| R06 predecessor Factory rule-6 violation         | Preserve and verify admission consequences                 |
| R07 ignored experimental artifacts               | Do not perform unrelated cleanup                           |
| Assembler scratch-file collision                 | Out of scope                                               |
| Canonical caller signal-handling concern         | Register as unqualified finding only                       |
| Lexer ownership migration                        | Out of scope                                               |
| Additional self-hosting takeover                 | Out of scope                                               |
| Factory governance redesign / oracle redesign   | Out of scope                                               |
| General lexer refactoring                        | Out of scope                                               |

---

## 4. Lifecycle

```text
ENTRY  1dc55c3b44257792038edc50927c7d25068bb0b0
  |
  +-- RED       f14a4d7243b68064c62ef8046142898d41b86787
  +-- IMPL      9d651fd39b8d05e8477a00147800087bdc88d98e
  +-- EVIDENCE
  +-- CLOSE
  +-- LEGAL EXTERNAL RECEIPT (no ACT: trailer)
```

The external terminality receipt is an ordinary descendant commit that
carries NO `ACT:` trailer at all, following the established precedent of
commit `03c39dc2`. A receipt-of-receipt chain is forbidden.

---

## 5. Acceptance

51 mandatory acceptance conditions: AC01..AC46 are pre-CLOSE, AC47..AC51
are terminal. The full ledger with per-row evidence references is at
`evidence/ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01/w6/acceptance-ledger.tsv`.
