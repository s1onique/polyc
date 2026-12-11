// The frozen FAILING fixture for
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// It is the input the compiler-failure case D18 names as
// `broken.HC`. The source is syntactically invalid on purpose: the
// token `@` is not a PolyC operator and the assignment is unterminated.
I64 Broken() {
    @ = ;
