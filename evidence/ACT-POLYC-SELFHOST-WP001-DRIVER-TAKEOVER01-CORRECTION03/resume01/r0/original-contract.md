# Recovered CORRECTION03 contract (RESUME01 / R0)

Factory-Version: 2
Subject commit: `6719adb21dc9c3085e2c78962b5da458870daf8e`
Status: recovered roster freeze, NOT an execution report

## 1. Why this file exists

`docs/acts/ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION03.md`
states that the binding technical contract (W0–W8, AC01–AC35, evidence
layout, lifecycle and terminal dispositions) is "the enumerated
CORRECTION03 contract under which this ACT was opened" and that the file
"does not re-derive the contract". The enumerated contract was never
committed to this repository.

The continuation authorization therefore requires the roster to be
recovered from an authorized source and frozen before implementation.
This file records exactly what was recovered, from where, and what
remains under-specified.

## 2. Recovered W0–W8 findings

Recovered from the committed ACT document section 3 (verbatim):

```text
W0  entry baseline / identity
W1  runtime expectation parsing accepts malformed input
W2  mandatory observation presence / capacity conservation
W3  bounded filesystem observation integrity
W4  archive equivalence vs declared timestamp policy
W5  required symbol DEFINITION vs mere occurrence
W6  strict eight-field case-table grammar
W7  oracle assertion load-bearing (mutation) qualification
W8  canonical caller / gate integration
```

## 3. Recovered acceptance roster

AC01–AC35, recovered verbatim from the predecessor authorization export
(the operator-issued authorization under which CORRECTION03 was opened).
The exact identifiers and short requirements are frozen in
`original-acceptance-criteria.tsv`.

```text
ORIGINAL_AC_IDS=35
ORIGINAL_AC_ID_SET_EXACT=YES
DUPLICATE_IDS=0
MISSING_IDS=0
UNKNOWN_IDS=0
```

## 4. Recovered mutation roster

M01–M16, identifiers and target assertions recovered verbatim from the
same export; frozen in `original-mutations.tsv`.

```text
ORIGINAL_MUTATION_IDS=16
ORIGINAL_MUTATION_ID_SET_EXACT=YES
DUPLICATE_IDS=0
MISSING_IDS=0
UNKNOWN_IDS=0
```

Per-mutation source-level edit text does not exist in any recovered
source, because the predecessor session executed zero mutants. That is a
statement about the predecessor's state, not an unrecoverable contract
gap: the per-mutation record schema is recovered, and the edit is
derivable from the named target assertion against the oracle source at
execution time.

## 5. What this recovery does NOT establish

This file does not:

* establish that the ACT's lifecycle is legally completable;
* discharge any AC;
* authorize execution beyond the ACT's existing scope.

The lifecycle finding is recorded separately and mechanically in
`lifecycle-reconciliation.tsv`.
