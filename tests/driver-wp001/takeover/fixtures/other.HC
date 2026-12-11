// The frozen SECONDARY fixture for
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// It is the second input named by the multiple-input case D29. It
// deliberately does NOT define Main, so that only ONE of the two
// inputs can satisfy the executable's entry symbol and the route's
// behaviour is unambiguous.
I64 Other() {
    return 3;
}
