// The frozen RUNTIME-RESULT fixture for
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// It is the SAME SHAPE as input.HC -- a defined entry point, nothing
// else -- but the entry point returns a DIFFERENT value (3 instead of
// 7). An oracle that claims to validate EXECUTION_RESULT must be able
// to tell the two executables apart.
I64 Main() {
    return 3;
}
