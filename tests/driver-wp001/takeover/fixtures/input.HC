// The frozen PRIMARY fixture for
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// It is the input every D01..D30 case names as `input.HC`.
//
// The body is deliberately trivial and deterministic:
//
//   * Main returns the fixed value 7, so an EXECUTABLE produced from
//     this fixture has a KNOWN runtime result (exit status 7), which
//     the corrected oracle validates by RUNNING the executable;
//   * the function is defined, so an object or a dynamic library
//     produced from this fixture carries the symbol `_Main`, which
//     the corrected oracle validates with an independent symbol
//     reader;
//   * nothing else is emitted, so the artifact roster is small and
//     its expected content is unambiguous.
I64 Main() {
    return 7;
}
