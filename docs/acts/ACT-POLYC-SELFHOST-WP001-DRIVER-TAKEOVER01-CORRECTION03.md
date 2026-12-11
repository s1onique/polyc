# ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03

## Residual differential-oracle contract correction and canonical invocation qualification

| Field | Value |
|---|---|
| Repository | `https://github.com/s1onique/polyc` |
| Branch | `main` |
| Factory-Version | 2 |
| ACT class | IMPLEMENTATION / VERIFICATION INFRASTRUCTURE CORRECTION |
| Predecessor | ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02 |
| Predecessor verdict | PASS |
| Expected entry HEAD | `2fed7b016a44920a2d109cfc2a6241b13cbd0454` |
| Expected entry tree | `4a32f7254997548036d963e9cb30cfb7467752d3` |
| Production compiler semantic changes | FORBIDDEN |
| Predecessor mutation | FORBIDDEN |
| Push authorization | NOT GRANTED |

This document is the in-repository authorization record. The binding
technical contract (the W0–W8 findings, RED witnesses, acceptance
criteria AC01–AC35, evidence layout, lifecycle and terminal
dispositions) is the enumerated CORRECTION03 contract under which this
ACT was opened. This file records the ACT identity, its authorized
scope, and the actual execution state; it does not re-derive the
contract.

---

## 1. Objective

Complete the bounded qualification of the WP-001 compiler-driver
differential oracle by addressing the residual contract findings from
the independent review of CORRECTION02, using executable evidence over
`tools/quality/wp001-driver-takeover01-diff.HC` and its negative-control
harness. Preserve the three-predicate decomposition

```text
CASE_PASS = G0_VALID AND G1_VALID
            AND G0_MATCHES AND G1_MATCHES AND EQUIVALENT
```

The objective is sufficiently trustworthy, bounded verification
infrastructure for later self-hosting migrations. It is not a universal
compiler-verification framework.

---

## 2. Authorized scope

Implementation paths:

```text
tools/quality/wp001-driver-takeover01-diff.HC
tools/quality/wp001-driver-takeover01-oracle-controls.HC
tests/driver-wp001/takeover/**
```

Governance / evidence paths:

```text
docs/acts/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03.md
docs/factory/HANDOFF-ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03.md
docs/factory/act-handoff-map.tsv
docs/ROADMAP.md
evidence/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03/**
```

Conditional integration path (`Makefile`) only after W8 establishes a
real integration defect.

FORBIDDEN: `src/**`, `src/holyc-lib/**`, `tools/bootstrap/**`; any
production compiler behaviour change; driver ownership / selector
default changes; new ABI; new dependencies; maintained Python; generic
Factory-governance changes; mutation of closed ACT evidence; weakening
or deleting witnesses; silent changes to the 30 frozen production-case
contracts; new branches; push / merge / history rewrite.

---

## 3. Findings under qualification

```text
W1  runtime expectation parsing accepts malformed input
W2  mandatory observation presence / capacity conservation
W3  bounded filesystem observation integrity
W4  archive equivalence vs declared timestamp policy
W5  required symbol DEFINITION vs mere occurrence
W6  strict eight-field case-table grammar
W7  oracle assertion load-bearing (mutation) qualification
W8  canonical caller / gate integration
```

## 4. Findings registered separately (NOT repaired here)

```text
D01  LEGACY_C_LEXER_EOF_OVERREAD (src/lexer.c) -> successor ACT
D02  MULTI_INPUT_SEMANTIC_CONTRACT = REQUIRES_SEPARATE_QUALIFICATION
D03  historical static-array defect NOT resurrected without evidence
D04  cross-platform expansion deferred; ELF boundary witnesses retained
```

## 5. Execution status (see evidence and HANDOFF)

Entry identity reconciled. W0 baseline established; W4 archive
normalization reproduced and repaired with executable witnesses; W1, W6,
W8 reproduced executably; W2, W3, W5, W7 source-classified. The ACT is
not asserted terminally closed merely because a subset of findings was
repaired: the mandatory W7 mutation qualification and the W1/W2/W3/W5/W6
repairs remain owed, and closure requires them. See the HANDOFF for the
measured terminal disposition.

## 6. Successor recommendation

`ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01` — recommendation only, not
authorization to execute inside this ACT.
