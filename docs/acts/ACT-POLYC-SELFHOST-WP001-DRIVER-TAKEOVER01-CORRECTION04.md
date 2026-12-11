# `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04`

**Title:** Complete the bounded qualification of the WP-001 compiler-driver
differential oracle: execute the outstanding mutation, prove the driver
causal witnesses, execute the exact lexer conservation contract, and
serialize the canonical caller's recursive dependency build.

**Repository:** `https://github.com/s1onique/polyc`

**Branch:** `main`

**Class:** BOUNDED SAME-ACT COMPLETION / TEST-ORACLE QUALIFICATION

**Predecessor:** `ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03`
(`PRESERVED_UNCLOSED`; its range carries no terminal CLOSE and is not
mutated by this ACT).

**Factory-Version:** 2

**Production semantic changes:** **FORBIDDEN**. The measured production
delta of this ACT is **zero**: no file under `src/`, `src/holyc-lib/`,
`tools/bootstrap/` or `scripts/quality/` changed in the whole range.

**Push authorization:** **NOT GRANTED**.

**Re-mutation of the predecessor's evidence directories:** **FORBIDDEN**
(F14). This ACT's evidence lives only in
`evidence/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04/**`,
and additions under `resume01/` and `resume02/` APPEND to the `c0/`..`c3/`
records without rewriting them.

---

## 0. Mission

The WP-001 G0/G1 differential oracle is qualified for bounded verification
infrastructure use. This ACT closes the residual obligations that its
predecessor left open: the outstanding M13 mutation experiment, the
driver causal-conservation witnesses, the exact lexer conservation
contract, and the serialization of the canonical caller's recursive
dependency build.

The objective is trustworthy, bounded verification infrastructure for
later self-hosting migrations. It is not a universal compiler-verification
framework.

---

## 1. Authorized scope

Implementation paths:

```text
tools/quality/wp001-driver-takeover01-diff.HC
tools/quality/wp001-driver-takeover01-oracle-controls.HC
Makefile
```

Governance / evidence paths:

```text
docs/acts/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04.md
docs/factory/HANDOFF-ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04.md
docs/factory/act-handoff-map.tsv
docs/ROADMAP.md
evidence/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04/**
```

FORBIDDEN: `src/**`, `src/holyc-lib/**`, `tools/bootstrap/**`; any
production compiler behaviour change; driver ownership / selector default
changes; new ABI; new dependencies; maintained Python; generic
Factory-governance changes; mutation of closed ACT evidence; weakening or
deleting witnesses; silent changes to the 30 frozen production-case
contracts; new branches; push / merge / history rewrite.

---

## 2. Findings registered separately (NOT repaired here)

```text
D01..D10  the residual compiler findings, carried from the predecessor
R01       DIRECTORY-SHAPED OBSERVATION HANG: a directory-shaped status
          file makes the runner hang, because FileRead on a directory
          never reaches EOF. Registered as a bounded compiler/observer
          finding; NOT repaired here.
R02       the twelve repository-wide pre-existing tracked Python files
R03       the unlanded F-POLYC-TOOLS authoritative checker
```

---

## 3. Execution status

Entry identity reconciled at `7636ca770a644d069ddc441025efdeabafc51544`
with the dirty continuation subject expressly authorized. The canonical
caller's lock order was repaired and committed; M13 was completed on both
of its witnesses with a contract-valid KILLED disposition; the driver
causal witnesses E08, E09, E10 and E11 were executed against the real
production compiler; the exact lexer conservation contract was executed;
and the recursive dependency build was measured to be non-serial under
inherited parallel Make options, then fixed and re-qualified.

See the HANDOFF for the measured terminal disposition and the evidence
tree for every row.

---

## 4. Successor recommendation

`ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01` — recommendation only, not
authorization to execute inside this ACT.
