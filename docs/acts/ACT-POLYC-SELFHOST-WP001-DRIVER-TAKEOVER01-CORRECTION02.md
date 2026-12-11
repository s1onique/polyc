# `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02`

**Title:** Repair the WP-001 differential oracle's false positives and
establish complete artifact observation.

**Repository:** `https://github.com/s1onique/polyc`

**Branch:** `main`

**Class:** IMPLEMENTATION / TEST-ORACLE CORRECTION

**Predecessor:** `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION01`
**Predecessor outcome:** `PASS_WITH_RESIDUE`, closed at `b04994d8`.

**Factory-Version:** 2

**Production semantic changes:** **FORBIDDEN**. The PolyC driver and the C
compiler host are not subjects of this correction. The measured
production delta of this ACT is **zero**.

**Re-mutation of the predecessor's evidence directories:** **FORBIDDEN**
(F14). This ACT's evidence lives only in
`evidence/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02/**`.

**Re-mutation of the predecessor's HANDOFF:** **FORBIDDEN** (F14).

---

## 0. Mission

The WP-001 differential runner reported

```text
CASES=30
DISAGREE=0
DIFFERENTIAL=PASS
```

and that result was reproducible but insufficient: the runner could
return PASS when BOTH compiler generations produced output that
violated the case's declared contract. This ACT repairs the oracle, not
the compiler.

Six defects were frozen as binding implementation requirements:

| ID | Defect |
|---|---|
| W1 | the expected class was checked only when it was nonzero, so a case expecting NONE accepted any artifact |
| W2 | Mach-O filetype 8 (MH_BUNDLE) was accepted as MH_DYLIB (6) |
| W3 | "artifact count" was 0 or 1, so a route writing three files was observed through one of them |
| W4 | ARTIFACT_ARCHITECTURE, REQUIRED_SYMBOLS and EXECUTION_RESULT were advertised and never checked |
| W5 | the ELF branch read `e_type` past a truncated file's logical length and ignored its `path` parameter |
| W6 | a file literally named `-` was never observed, so the case reported NONE |

## 1. Authorization

Authorized modifications:

```text
tools/quality/wp001-driver-takeover01-diff.HC
tools/quality/wp001-driver-takeover01-oracle-controls.HC   (new)
tests/driver-wp001/takeover/**                             (table + fixtures)
docs/acts/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.md
docs/factory/HANDOFF-ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.md
docs/factory/act-handoff-map.tsv
docs/ROADMAP.md
evidence/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02/**
```

Forbidden: `src/**`, `tools/bootstrap/**`, `src/holyc-lib/**`, closed ACT
evidence, closed HANDOFF contents, canonical gate implementations,
Factory governance implementation, unrelated compiler tests. No new
Python, no new dependency, no new ABI version. `Makefile` was not needed
and was not modified.

## 2. The corrected observation model

One invocation is observed as a COMPLETE BOUNDED OBSERVATION: exit
status, stdout digest and kind, stderr digest, the FULL filesystem
artifact roster (relative path, class, architecture, content digest,
required-symbol status, semantic validation status, archive members and
member payload digest), and the measured runtime result of any produced
executable.

Every case must satisfy THREE INDEPENDENT predicates:

```text
CASE_PASS =
    G0_VALID AND G1_VALID
    AND G0_MATCHES_EXPECTATION AND G1_MATCHES_EXPECTATION
    AND G0_G1_EQUIVALENT
```

so that two invalid or two unexpected outputs can no longer pass. The
three verdicts are printed per case, with a single reason token on
failure (`INVALID_OBSERVATION`, `EXPECTATION_MISMATCH`,
`PRODUCERS_DISAGREE`).

Classification is byte-derived and DISJOINT: `MH_OBJECT 1`,
`MH_EXECUTE 2`, `MH_DYLIB 6`, `MH_BUNDLE 8`, static archives by
`!<arch>\n`, text proven by assembling it. ELF validates the identity
bytes, `EI_CLASS`, `EI_DATA`, the 18 bytes needed for `e_type` and the
full 52/64-byte header before interpreting any field, through the
`path` parameter. Mach-O validates the header length, the command-table
length and the CPU type before believing the filetype. Archives are
read with the standard `ar` layout, including BSD `#1/<n>` extended
names, and the `__.SYMDEF` index is excluded from the member roster;
archive timestamps stay out of equivalence.

The case table is ONE keyed table (`case_id` is the join key), eight
TSV fields per row, consumed exactly once; a duplicate id, an unknown
class, a short row or a bad field FAILS CLOSED with exit 2 before any
case runs.

## 3. Measured expectations

Every expectation was measured from the genuine selector-OFF compiler
and frozen with the measurement recorded in
`evidence/.../c0/measured-contracts.tsv`. Three discrepancies with the
predecessor table are reported rather than absorbed:

* **D13** — the predecessor expected NONE while `-o -` writes a
  **283-byte assembly file literally named `-`**; the row now declares
  `-:ASM` with a filesystem count of 1.
* **D14** — the predecessor observed one of the **three** files the
  route writes; the row now declares
  `libcase.out.dylib:DYLIB`, `libcase.out.a:ARCHIVE`, `input.o:OBJECT`.
* **D29/D30** — the predecessor expected NONE while the compiler really
  produces `case.out.o`; both rows now declare `case.out.o:OBJECT`.

D12 (`-o-`) remains DISTINCT: filesystem count 0, stdout kind ASM,
stdout non-empty. D22 records `a.out:EXEC` with runtime 7; D26 records
`input.dot:TEXT`; D02 records runtime 7.

The required symbol is the MEASURED `_main`; the multi-input route's is
the measured `_Other`. Neither was inferred from a naming convention.

## 4. Witnesses

RED (entry implementation): the six controlled witnesses and the four
genuine production witnesses were reproduced, and every controlled case
returned AGREE/PASS while contradicting its contract —
`evidence/.../c0/entry-and-red.tsv`.

GREEN (corrected implementation): the same controlled witnesses now
fail for their exact reasons, the one row whose artifact satisfies its
contract passes, and the real 30-case matrix reports
`CASES=30 CASES_EXECUTED=30 INVALID_OBSERVATIONS=0
G0_EXPECTATION_FAILURES=0 G1_EXPECTATION_FAILURES=0
G0_G1_DISAGREEMENTS=0 DIFFERENTIAL=PASS` —
`evidence/.../c1/implementation-witnesses.tsv`,
`evidence/.../c2/production-differential.tsv`.

Negative controls NC01..NC16 each run a PRISTINE / ADVERSE / RESTORED
triple through the corrected runner; 16/16 are sensitive —
`evidence/.../c2/oracle-negative-controls.tsv`.

## 5. Conservation

Production delta zero; parser suite PASS (4-generation fixed point,
negative control, mutation load-bearing); lexer07 89, lexer08 45,
lexer09 23; `gate-fast` PASS; `gate-push` PASS; the compiled
conflict-predicate RED remains NOT_FIRED —
`evidence/.../c2/conservation.tsv`.

## 6. Lifecycle

Factory-v2, phases `C0 RED`, `C1 IMPL`, `C2 EVIDENCE`, `C3 CLOSE`.
Every ACT commit carries `ACT:` and `ACT-Phase:` trailers; only the
terminal CLOSE carries `ACT-Verdict:`. First-parent append-only ancestry
is preserved; the predecessor is not rewritten. No push.

Terminal verdict: `PASS`,
`DISPOSITION=PASS_WP001_DIFFERENTIAL_ORACLE_CORRECTED`.
