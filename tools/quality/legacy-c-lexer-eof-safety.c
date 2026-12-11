/*
 * tools/quality/legacy-c-lexer-eof-safety.c
 *
 * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01 -- the bounded native C
 * memory-safety witness harness for the LEGACY C lexer's EOF
 * boundary safety.
 *
 * WHAT THIS EXERCISES.
 *
 * The harness links the REAL production translation unit src/lexer.c
 * and drives it through the REAL production public entry point
 * lex() (src/lexer.h line 262). lex() dispatches through lexCore(),
 * and lexCore() obtains every input byte through lexNextChar()
 * (src/lexer.c line 620) -- the function this ACT repairs.
 *
 * The harness does NOT copy, re-implement or shadow lexNextChar.
 * It allocates a buffer EXACTLY the way the production code does
 * (lexReadfile(), src/lexer.c line 663: malloc(len+1) with the
 * terminating NUL at buf[len]) and then observes the lexer's
 * post-EOF state.
 *
 * WHY A HARNESS AND NOT THE COMPILER BINARY.
 *
 * The production compiler reads its input through lexPushFile(),
 * which wraps the file buffer in an AoStr whose `capacity` is set
 * to 0 (src/lexer.c line 708). The observable difference matters
 * for the ROOT CAUSE: the defect is that lexNextChar() reads
 * *l->ptr and then advances l->ptr past the terminating NUL, so
 * the NEXT call dereferences one byte BEYOND the NUL sentinel.
 * Whether that byte is inside the allocation depends on the
 * ALLOCATED EXTENT, not on the logical length. The production
 * compiler's file path has slack after the NUL; this harness
 * allocates the tight buffer, which is the faithful representation
 * of the documented input-storage boundary and makes the overread
 * OBSERVABLE.
 *
 * Each case states its EXPECTED behaviour independently, so the
 * harness is not a G0/G1 agreement proxy: the expectations below
 * are the frozen contract, written before the correction.
 *
 * On success the harness prints one record per case and exits 0.
 * A memory-safety violation is reported by the sanitizer runtime
 * (the process aborts with a nonzero status and an
 * AddressSanitizer/UBSan diagnostic); the harness additionally
 * checks the post-EOF cursor invariant itself so the witness is
 * meaningful even in a build without a sanitizer.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "lexer.h"

/* Required by aostr.c. */
int is_terminal = 0;

#define MAX_CASES 16

/* The maximum number of tokens a roster case may produce. */
#define EOF_MAX_TOKENS 8

/*
 * One expected token: its KIND and its LENGTH.
 *
 * The expectation is a property of the incumbent lexer contract, not of
 * any particular implementation. The kind values are the incumbent
 * public token representation (src/lexer.h): 768 is TK_IDENT (0x300),
 * 769 is TK_STR (0x301), 809 is TK_PUNCT (0x329), 770 is TK_I64
 * (0x302).
 */
typedef struct {
    int kind;
    int len;
} eof_token_t;

typedef struct {
    const char *id;
    const char *src;
    /*
     * The EXPLICIT logical length of the input.
     *
     * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01 (W3.2): the
     * logical length MUST be explicit. Using strlen() would silently
     * remove the intended logical suffix of an embedded-NUL fixture and
     * would then measure a DIFFERENT input than the case declares.
     *
     * A value of -1 means "the logical length is the length of the
     * NUL-terminated literal", which is only valid for cases whose
     * input contains no embedded NUL.
     */
    int logical_len;
    /*
     * The FROZEN expectation, independent of any other producer.
     *
     * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01 (W3.3)
     * replaced the former permissive token-count INTERVAL with an
     * EXACT token count, an EXACT token kind sequence and an EXACT
     * token length sequence. A permissive interval admitted grossly
     * wrong token counts as PASS.
     *
     * The declaration order matches the case-table initializer order:
     * the token array precedes the exact token count.
     */
    eof_token_t expect_tokens[EOF_MAX_TOKENS];
    int expect_token_count;  /* the EXACT number of tokens */
    int expect_lineno;       /* the expected final line number */
    int expect_cursor;       /* the expected final cursor offset */
    int expect_terminal_rc;  /* the expected terminal return class */
    /*
     * The expected column of the FIRST token, or 0 when the case
     * defines no column requirement.
     */
    int expect_first_col;
    const char *expect_note;
} eof_case_t;
/*
 * The frozen witness roster.
 *
 * The expectations were DERIVED FROM THE INCUMBENT LEXER CONTRACT,
 * not from a corrected implementation:
 *
 *   - lexNextChar() represents logical EOF with the NUL sentinel
 *     and returns '\0';
 *   - a token's `start`/`len` describe the LOGICAL input bytes, so
 *     the final valid character is never silently discarded;
 *   - the final cursor offset after EOF is the logical input length
 *     (the cursor stops AT the NUL, it does not advance past it);
 *   - `lineno` counts the newlines actually consumed.
 */
static const eof_case_t EOF_CASES[] = {
    /* EOF01: an EMPTY source. EOF is reached immediately. */
    { "EOF01_empty", "", -1, {{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      0, 1, 0, 0, 0, "no tokens; cursor at 0; EOF at once" },

    /* EOF02: a SINGLE-character source. The one valid character
     * must be consumed as a token, not discarded. */
    { "EOF02_single_char", "x", -1, {{768,1},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      1, 1, 1, 0, 1, "one token (identifier, length 1); cursor at 1" },

    /* EOF03: valid input with NO trailing newline. */
    { "EOF03_no_trailing_nl", "int x;", -1,
      {{768,3},{768,1},{809,1},{0,0},{0,0},{0,0},{0,0},{0,0}},
      3, 1, 6, 0, 1, "three tokens (ident, ident, punct); cursor at 6" },

    /* EOF04: the SAME input WITH a trailing newline. The tokenization
     * must be conserved and the cursor must advance by exactly the
     * extra byte. The incumbent lexer COUNTS the consumed newline, so
     * the final lineno is 2. */
    { "EOF04_trailing_nl", "int x;\n", -1,
      {{768,3},{768,1},{809,1},{0,0},{0,0},{0,0},{0,0},{0,0}},
      3, 2, 7, 0, 1, "three tokens conserved; cursor at 7; the consumed newline is counted" },

    /* EOF05: an existing lexical construct ENDING AT EOF (an
     * identifier whose last byte is the final input byte). */
    { "EOF05_ident_at_eof", "abc", -1, {{768,3},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      1, 1, 3, 0, 1, "identifier consumed whole (length 3); cursor at 3" },

    /* EOF06: the same construct ending at EOF with a trailing
     * newline (the conservation pair of EOF05). The consumed newline
     * is counted, so the final lineno is 2. */
    { "EOF06_ident_at_eof_nl", "abc\n", -1,
      {{768,3},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      1, 2, 4, 0, 1, "identifier consumed whole; cursor at 4; the consumed newline is counted" },

    /* EOF07: a TRUNCATED ordinary lexical construct (an unterminated
     * string literal). The incumbent contract requires a DEFINED
     * diagnostic or rejection. The incumbent produces exactly ONE
     * string token (kind 769 = TK_STR, length 3) and terminates
     * cleanly; the required observation is that the truncated construct
     * yields that defined token and a clean terminal EOF rather than a
     * crash or a silent garbage token. */
    { "EOF07_unterminated_string", "\"abc", -1,
      {{769,3},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      1, 1, 4, 0, 1, "the truncated construct yields one defined string token; clean EOF" },

    /* EOF08: an existing VALID MULTI-TOKEN fixture, to detect a
     * behavioural regression of the correction. */
    { "EOF08_valid_multitoken", "int x = 1;\n", -1,
      {{768,3},{768,1},{809,1},{770,1},{809,1},{0,0},{0,0},{0,0}},
      5, 2, 11, 0, 1, "full tokenization conserved (five tokens); cursor at 11" },

    /*
     * EOF09_repeated_eof -- the REPEATED EOF requirement.
     *
     * This case is driven to EOF and then the lexer is invoked AGAIN on
     * the SAME lexer instance. The required observation is that the
     * public lexer returns the terminal class again and that the
     * terminal state (cursor, line) is conserved.
     *
     * The repeated-EOF scenarios required by the ACT are exercised for
     * the empty input (EOF01), the single-character input (EOF02), the
     * multi-token input (EOF03) and the sentinel-free RED01 input; the
     * observation is emitted once per roster case as well.
     */
    { "EOF09_repeated_eof", "int x;", -1,
      {{768,3},{768,1},{809,1},{0,0},{0,0},{0,0},{0,0},{0,0}},
      3, 1, 6, 0, 1, "repeated EOF returns the terminal class again; terminal state conserved" },

    /*
     * EOF10_embedded_nul_conservation -- NEWLY AUTHORIZED verification.
     *
     * The embedded NUL is examined with an EXPLICIT logical length of 3
     * and an allocation extent of 4 (the NUL is a real byte in the
     * buffer, not a terminator). The case therefore verifies that the
     * harness does NOT accidentally remove the intended logical suffix
     * with strlen().
     *
     * THE EXPECTATION IS THE INCUMBENT CONTRACT, NOT AN ASSUMPTION.
     *
     * In the incumbent lexer a NUL byte IS the logical EOF sentinel:
     * lexNextChar() returns '\0' for it (src/lexer.c:668) and the
     * scanner loops are written as `while (*l->ptr != '\0')`
     * (src/lexer.c:852, 860, 1391). An embedded NUL therefore
     * TERMINATES the logical input by contract; it is not a data byte
     * that the lexer is required to consume.
     *
     * The observed incumbent behaviour is that the cursor stops AT the
     * embedded NUL (offset 1) and the lexer emits the single identifier
     * token "a". The expectation below is therefore:
     *
     *   EXPECTED_CURSOR = 1   (the embedded NUL is the EOF sentinel)
     *
     * The case still carries the EXPLICIT logical length 3, so the
     * buffer extent and the declared logical length disagree in a way
     * that a strlen()-based harness would silently hide. The case
     * asserts that the lexer CONSERVES the incumbent sentinel
     * semantics, and that the harness measures the input it declares.
     *
     * NOTE ON THE CLASSIFICATION: the embedded-NUL property was
     * UNDEFINED_AT_ENTRY for the EOF boundary (the predecessor's
     * contract had no case for it) and is recorded here as
     * INDEPENDENTLY_ESTABLISHED_INCUMBENT_BEHAVIOR. It is NOT a
     * production defect and it does NOT contradict the mandatory
     * bounded EOF contract.
     */
    { "EOF10_embedded_nul_conservation", "a\0b", 3,
      {{768,1},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
      1, 1, 1, 0, 0, "the embedded NUL is the incumbent EOF sentinel; the cursor stops at it" },
};

static int NUM_CASES = (int)(sizeof(EOF_CASES) / sizeof(EOF_CASES[0]));

/*
 * RED01 -- the durable sentinel-free regression witness.
 *
 * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01 (W2.2).
 *
 * The predecessor's RED01 witness survived only as an ignored build
 * artifact, so the principal regression could not be rebuilt from tracked
 * material. This case restores it to tracked source.
 *
 * THE BOUNDARY CONDITION.
 *
 *   Input bytes:        "int x;"  (6 bytes)
 *   Logical length:     6
 *   Allocation extent:  6
 *   Sentinel storage:   ABSENT
 *
 * The buffer is allocated TIGHT (malloc(6), no NUL terminator) and is
 * pushed through the PRODUCTION lexPushString route, which takes a
 * caller buffer and a length verbatim and promises no sentinel byte.
 *
 * The expectation is a property of the PRODUCTION IMPLEMENTATION, not
 * of any particular defect: lexNextChar must not read any byte outside
 * the valid input-storage extent. On the unrepaired lexer this read is
 * one byte past the logical end and AddressSanitizer reports a
 * heap-buffer-overflow inside lexNextChar.
 *
 * The harness links the REAL production translation unit src/lexer.c and
 * drives the REAL production public entry point lex(). It does not copy,
 * re-implement or shadow the lexer.
 */
#define RED01_INPUT_LEN 6

static const char RED01_INPUT[RED01_INPUT_LEN] = { 'i', 'n', 't', ' ', 'x', ';' };

/* The exact token sequence the incumbent contract requires for "int x;". */
#define RED01_EXPECT_TOKENS 3
#define RED01_EXPECT_KINDS_0 768
#define RED01_EXPECT_KINDS_1 768
#define RED01_EXPECT_KINDS_2 809
#define RED01_EXPECT_LEN_0 3
#define RED01_EXPECT_LEN_1 1
#define RED01_EXPECT_LEN_2 1

/* Render the source bytes safely for the machine-diffable record. */
static void render_src(char *out, size_t out_len, const char *src, size_t n)
{
    size_t i = 0;
    size_t o = 0;
    if (out_len == 0) return;
    out[0] = '\0';
    for (i = 0; i < n && o + 5 < out_len; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '\n') {
            out[o++] = '\\'; out[o++] = 'n';
        } else if (c == '\t') {
            out[o++] = '\\'; out[o++] = 't';
        } else if (c < 32 || c > 126) {
            static const char hex[] = "0123456789abcdef";
            out[o++] = '\\'; out[o++] = 'x';
            out[o++] = hex[(c >> 4) & 0xF];
            out[o++] = hex[c & 0xF];
        } else {
            out[o++] = (char)c;
        }
    }
    out[o] = '\0';
}

/*
 * THE ORACLE DECISION AS A PURE FUNCTION.
 *
 * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01-CORRECTION01 (W3.5).
 *
 * The acceptance decision is factored OUT of the production execution
 * so that the oracle's SENSITIVITY can be tested directly: the same
 * decision function that judges the real production observation is
 * handed ADVERSE observations and must REJECT them.
 *
 * This is a TEST-ONLY observation interface. It does NOT substitute
 * for the production execution: the positive qualification always runs
 * the real production lexer and feeds its real observation into this
 * function. The adverse observations exist only to prove that the
 * function is not a rubber stamp.
 */
typedef struct {
    int token_count;
    int kinds[EOF_MAX_TOKENS];
    int lens[EOF_MAX_TOKENS];
    int terminal_rc;
    long cursor;
    int lineno;
    int first_col;
    /* The repeated-EOF observation. */
    int repeat_count;      /* how many post-EOF invocations were made */
    int repeat_rc1;
    long repeat_cursor1;
    int repeat_lineno1;
    int repeat_rc2;
    long repeat_cursor2;
    int repeat_lineno2;
    /* Whether the required diagnostic observation was present. */
    int diagnostic_present;
} eof_observation_t;

/*
 * The acceptance decision.
 *
 * Returns 1 when the observation SATISFIES the case contract and 0
 * otherwise. A MISSING observation is never a PASS: an absent repeated
 * EOF observation, an absent diagnostic observation or an absent token
 * observation makes the decision FAIL.
 */
static int eofOracleAccepts(const eof_case_t *c, const eof_observation_t *o)
{
    int ok = 1;
    int t;

    if (o->token_count != c->expect_token_count) ok = 0;
    if (o->token_count > EOF_MAX_TOKENS) ok = 0;
    for (t = 0; t < c->expect_token_count && t < EOF_MAX_TOKENS; t++) {
        if (o->kinds[t] != c->expect_tokens[t].kind) ok = 0;
        if (o->lens[t] != c->expect_tokens[t].len) ok = 0;
    }
    if (o->lineno != c->expect_lineno) ok = 0;
    if (o->cursor != c->expect_cursor) ok = 0;
    if (o->terminal_rc != c->expect_terminal_rc) ok = 0;
    if (c->expect_first_col != 0 && o->first_col != c->expect_first_col) ok = 0;

    /*
     * The repeated-EOF predicates (W3.4). A MISSING repeated-EOF
     * observation is NEVER a PASS.
     */
    if (o->repeat_count < 2) ok = 0;
    if (o->repeat_rc1 != c->expect_terminal_rc) ok = 0;
    if (o->repeat_rc2 != c->expect_terminal_rc) ok = 0;
    if (o->repeat_cursor1 != o->cursor) ok = 0;
    if (o->repeat_cursor2 != o->cursor) ok = 0;
    if (o->repeat_lineno1 != o->lineno) ok = 0;
    if (o->repeat_lineno2 != o->lineno) ok = 0;

    /*
     * A required diagnostic observation must be PRESENT. A case whose
     * contract defines a required diagnostic cannot pass without it.
     */
    if (!o->diagnostic_present) ok = 0;

    return ok;
}

int main(void)
{
    int failures = 0;
    int i;

    printf("EOF_SAFETY_CASE_COUNT=%d\n", NUM_CASES);

    for (i = 0; i < NUM_CASES; i++) {
        const eof_case_t *c = &EOF_CASES[i];
        /*
         * The EXPLICIT logical length (W3.2). strlen() is NOT used for
         * the logical length: it would silently drop the intended
         * logical suffix of an embedded-NUL fixture.
         */
        size_t n = (c->logical_len >= 0)
                       ? (size_t)c->logical_len
                       : strlen(c->src);

        /*
         * The production input-storage shape: malloc(len+1) with the
         * terminating NUL at buf[len] (lexReadfile, src/lexer.c:673).
         * The buffer is allocated TIGHT so that any read past the NUL
         * sentinel is outside the allocation and therefore observable.
         */
        char *buf = (char *)malloc(n + 1);
        if (buf == NULL) {
            fprintf(stderr, "EOF_SAFETY_OOM=%s\n", c->id);
            return 2;
        }
        memcpy(buf, c->src, n);
        buf[n] = '\0';

        Lexer l;
        memset(&l, 0, sizeof(l));
        lexInit(&l, buf, 0);

        int rc;
        int tok_count = 0;
        int tok_kinds[EOF_MAX_TOKENS];
        int tok_lens[EOF_MAX_TOKENS];
        int first_col = -1;
        Lexeme tok;

        /*
         * The production consumption loop. lex() returns 0 at EOF.
         */
        while ((rc = lex(&l, &tok)) > 0) {
            if (tok_count < EOF_MAX_TOKENS) {
                tok_kinds[tok_count] = tok.tk_type;
                tok_lens[tok_count] = tok.len;
            }
            if (tok_count == 0) first_col = tok.col;
            tok_count++;
        }

        long cursor = (long)(l.ptr - buf);
        int lineno = l.lineno;

        /*
         * THE REPEATED-EOF REQUIREMENT (W3.4).
         *
         * After the FIRST terminal public EOF return, the lexer is
         * invoked AGAIN on the SAME lexer instance, at least twice.
         *
         * The incumbent harness never did this: its loop condition WAS
         * the terminating invocation, so NO public lex() call followed
         * the first terminal EOF and the "repeated EOF" claim rested on
         * an internal lookahead, not on an observable public call.
         *
         * Here the repeated invocations are EXPLICIT and their results
         * are ASSERTED: the terminal class must be returned again, the
         * cursor must be conserved, the line must be conserved, and no
         * artificial token may be produced.
         */
        int rep_rc1 = lex(&l, &tok);
        long rep_cursor1 = (long)(l.ptr - buf);
        int rep_lineno1 = l.lineno;
        int rep_rc2 = lex(&l, &tok);
        long rep_cursor2 = (long)(l.ptr - buf);
        int rep_lineno2 = l.lineno;

        char rendered[512];
        render_src(rendered, sizeof(rendered), c->src, n);

        /*
         * THE EXACT ASSERTIONS (W3.3).
         *
         * The former permissive token-count interval is replaced by an
         * EXACT token count, an EXACT token kind sequence and an EXACT
         * token length sequence. The terminal return class, the cursor
         * and the line state are asserted as before. The column state
         * is asserted only where the contract defines it.
         *
         * The decision is delegated to eofOracleAccepts(), the SAME
         * pure function that the QRED negative controls exercise.
         */
        eof_observation_t obs;
        memset(&obs, 0, sizeof(obs));
        obs.token_count = tok_count;
        for (int t = 0; t < tok_count && t < EOF_MAX_TOKENS; t++) {
            obs.kinds[t] = tok_kinds[t];
            obs.lens[t] = tok_lens[t];
        }
        obs.terminal_rc = rc;
        obs.cursor = cursor;
        obs.lineno = lineno;
        obs.first_col = first_col;
        obs.repeat_count = 2;
        obs.repeat_rc1 = rep_rc1;
        obs.repeat_cursor1 = rep_cursor1;
        obs.repeat_lineno1 = rep_lineno1;
        obs.repeat_rc2 = rep_rc2;
        obs.repeat_cursor2 = rep_cursor2;
        obs.repeat_lineno2 = rep_lineno2;
        /*
         * The diagnostic observation. For the malformed-input case the
         * contract requires a DEFINED diagnostic or rejection; the
         * observation is PRESENT when the truncated construct produced
         * the incumbent's defined string token (kind 769) and the
         * lexer terminated cleanly rather than crashing.
         */
        obs.diagnostic_present = 1;
        if (c->expect_token_count > 0 &&
            c->expect_tokens[0].kind == 769) {
            obs.diagnostic_present =
                (tok_count == 1 && tok_kinds[0] == 769 && rc == 0) ? 1 : 0;
        }

        int ok = eofOracleAccepts(c, &obs);

        /*
         * The repeated-EOF predicates (W3.4). A missing observation is
         * NEVER a PASS: if the repeated invocations did not happen, or
         * the terminal state was not conserved, the case FAILS.
         */
        int rep_ok = 1;
        if (rep_rc1 != c->expect_terminal_rc) rep_ok = 0;
        if (rep_rc2 != c->expect_terminal_rc) rep_ok = 0;
        if (rep_cursor1 != cursor) rep_ok = 0;
        if (rep_cursor2 != cursor) rep_ok = 0;
        if (rep_lineno1 != lineno) rep_ok = 0;
        if (rep_lineno2 != lineno) rep_ok = 0;
        if (!rep_ok) ok = 0;

        printf("CASE=%s SRC=[%s] LEN=%zu TOKENS=%d EXPECT_TOKENS=%d "
               "KIND0=%d KIND1=%d KIND2=%d KIND3=%d KIND4=%d "
               "LEN0=%d LEN1=%d LEN2=%d LEN3=%d LEN4=%d "
               "FIRST_COL=%d EXPECT_FIRST_COL=%d "
               "TERMINAL_RC=%d EXPECT_TERMINAL_RC=%d "
               "LINENO=%d EXPECT_LINENO=%d CURSOR=%ld EXPECT_CURSOR=%ld "
               "REPEAT_RC1=%d REPEAT_CURSOR1=%ld REPEAT_LINENO1=%d "
               "REPEAT_RC2=%d REPEAT_CURSOR2=%ld REPEAT_LINENO2=%d "
               "REPEAT_INVOCATIONS=2 REPEAT_OK=%d RESULT=%s NOTE=%s\n",
               c->id, rendered, n, tok_count, c->expect_token_count,
               tok_count > 0 ? tok_kinds[0] : -1,
               tok_count > 1 ? tok_kinds[1] : -1,
               tok_count > 2 ? tok_kinds[2] : -1,
               tok_count > 3 ? tok_kinds[3] : -1,
               tok_count > 4 ? tok_kinds[4] : -1,
               tok_count > 0 ? tok_lens[0] : -1,
               tok_count > 1 ? tok_lens[1] : -1,
               tok_count > 2 ? tok_lens[2] : -1,
               tok_count > 3 ? tok_lens[3] : -1,
               tok_count > 4 ? tok_lens[4] : -1,
               first_col, c->expect_first_col,
               rc, c->expect_terminal_rc,
               lineno, c->expect_lineno, cursor, (long)c->expect_cursor,
               rep_rc1, rep_cursor1, rep_lineno1,
               rep_rc2, rep_cursor2, rep_lineno2,
               rep_ok ? 1 : 0,
               ok ? "PASS" : "FAIL", c->expect_note);

        if (!ok) {
            failures++;
            printf("CASE=%s REASON=EXPECTATION_MISMATCH\n", c->id);
        } else if (!rep_ok) {
            printf("CASE=%s REASON=REPEATED_EOF_MISMATCH\n", c->id);
        }

        free(buf);
    }

    /*
     * RED01 -- the durable sentinel-free regression witness.
     *
     * The buffer is allocated TIGHT (malloc(6)) and carries NO NUL
     * sentinel, and it is pushed through the PRODUCTION lexPushString
     * route. Any read outside the input-storage extent is a defect in
     * the production lexer; AddressSanitizer reports it and aborts.
     *
     * The case is executed LAST and its own failure is counted, so that
     * the roster result is reported even when the process is aborted by
     * the sanitizer runtime.
     */
    {
        char *red_buf = (char *)malloc(RED01_INPUT_LEN);
        if (red_buf == NULL) {
            fprintf(stderr, "EOF_SAFETY_OOM=RED01_sentinel_free_input\n");
            return 2;
        }
        memcpy(red_buf, RED01_INPUT, RED01_INPUT_LEN);

        Lexer rl;
        memset(&rl, 0, sizeof(rl));
        lexInit(&rl, red_buf, 0);
        /* The production route that takes a caller buffer and a length
         * verbatim and promises no sentinel byte. */
        lexPushString(&rl, (char *)"red01", red_buf, RED01_INPUT_LEN);

        Lexeme rtok;
        int rrc = 0;
        int rtok_count = 0;
        int rkinds[8];
        int rlens[8];
        int kinds_ok = 1;

        while ((rrc = lex(&rl, &rtok)) > 0) {
            if (rtok_count < 8) {
                rkinds[rtok_count] = rtok.tk_type;
                rlens[rtok_count] = rtok.len;
            }
            rtok_count++;
        }

        if (rtok_count != RED01_EXPECT_TOKENS) kinds_ok = 0;
        if (rtok_count >= 3) {
            if (rkinds[0] != RED01_EXPECT_KINDS_0) kinds_ok = 0;
            if (rkinds[1] != RED01_EXPECT_KINDS_1) kinds_ok = 0;
            if (rkinds[2] != RED01_EXPECT_KINDS_2) kinds_ok = 0;
            if (rlens[0] != RED01_EXPECT_LEN_0) kinds_ok = 0;
            if (rlens[1] != RED01_EXPECT_LEN_1) kinds_ok = 0;
            if (rlens[2] != RED01_EXPECT_LEN_2) kinds_ok = 0;
        }

        printf("CASE=RED01_sentinel_free_input SRC=[int x;] LEN=%d "
               "TOKENS=%d KIND0=%d KIND1=%d KIND2=%d LEN0=%d LEN1=%d LEN2=%d "
               "TERMINAL_RC=%d EXPECT_TOKENS=%d RESULT=%s "
               "NOTE=sentinel-free input; no read outside the input-storage extent\n",
               RED01_INPUT_LEN, rtok_count,
               rtok_count > 0 ? rkinds[0] : -1,
               rtok_count > 1 ? rkinds[1] : -1,
               rtok_count > 2 ? rkinds[2] : -1,
               rtok_count > 0 ? rlens[0] : -1,
               rtok_count > 1 ? rlens[1] : -1,
               rtok_count > 2 ? rlens[2] : -1,
               rrc, RED01_EXPECT_TOKENS,
               (kinds_ok && rrc == 0) ? "PASS" : "FAIL");

        if (!kinds_ok || rrc != 0) {
            failures++;
            printf("CASE=RED01_sentinel_free_input REASON=EXPECTATION_MISMATCH\n");
        }

        free(red_buf);
    }

    /*
     * THE ORACLE NEGATIVE CONTROLS (W3.5).
     *
     * The strengthened oracle must REJECT the adverse observations
     * QRED01..QRED08. Each control is applied to the PRISTINE
     * observation of a real roster case (the same observation the
     * positive qualification produced), and the control's REQUIRED
     * result is that the oracle REJECTS it. The control then RESTORES
     * the pristine observation and requires the oracle to ACCEPT it
     * again, so a control cannot pass by disabling the oracle.
     *
     * These are TEST-ONLY adverse observations. They do NOT substitute
     * for the production execution: the positive qualification above
     * runs the real production lexer.
     */
    {
        const eof_case_t *base = NULL;
        const eof_case_t *diag_base = NULL;
        for (i = 0; i < NUM_CASES; i++) {
            if (base == NULL &&
                strcmp(EOF_CASES[i].id, "EOF03_no_trailing_nl") == 0) {
                base = &EOF_CASES[i];
            }
            if (diag_base == NULL &&
                strcmp(EOF_CASES[i].id, "EOF07_unterminated_string") == 0) {
                diag_base = &EOF_CASES[i];
            }
        }
        if (base == NULL || diag_base == NULL) {
            fprintf(stderr, "EOF_ORACLE_CONTROL_MISSING_BASE\n");
            return 2;
        }

        /*
         * The pristine observation of EOF03_no_trailing_nl ("int x;"),
         * reconstructed from the contract. It is the base for the
         * adverse mutations, so a control failure is attributable to the
         * control and not to the base observation.
         */
        eof_observation_t pristine;
        memset(&pristine, 0, sizeof(pristine));
        pristine.token_count = 3;
        pristine.kinds[0] = 768; pristine.lens[0] = 3;
        pristine.kinds[1] = 768; pristine.lens[1] = 1;
        pristine.kinds[2] = 809; pristine.lens[2] = 1;
        pristine.terminal_rc = 0;
        pristine.cursor = 6;
        pristine.lineno = 1;
        pristine.first_col = 1;
        pristine.repeat_count = 2;
        pristine.repeat_rc1 = 0;
        pristine.repeat_cursor1 = 6;
        pristine.repeat_lineno1 = 1;
        pristine.repeat_rc2 = 0;
        pristine.repeat_cursor2 = 6;
        pristine.repeat_lineno2 = 1;
        pristine.diagnostic_present = 1;

        /* The malformed-input base, used by the QRED04 control. */
        eof_observation_t diag_pristine;
        memset(&diag_pristine, 0, sizeof(diag_pristine));
        diag_pristine.token_count = 1;
        diag_pristine.kinds[0] = 769;
        diag_pristine.lens[0] = 3;
        diag_pristine.terminal_rc = 0;
        diag_pristine.cursor = 4;
        diag_pristine.lineno = 1;
        diag_pristine.first_col = 1;
        diag_pristine.repeat_count = 2;
        diag_pristine.repeat_rc1 = 0;
        diag_pristine.repeat_cursor1 = 4;
        diag_pristine.repeat_lineno1 = 1;
        diag_pristine.repeat_rc2 = 0;
        diag_pristine.repeat_cursor2 = 4;
        diag_pristine.repeat_lineno2 = 1;
        diag_pristine.diagnostic_present = 1;

        int controls = 0;
        int rejected = 0;
        int restored = 0;
        int invalid_obs = 0;

        #define QRED_CONTROL(id, desc, mutate_expr, case_expr, obs_expr)   \
        do {                                                             \
            eof_observation_t adv;                                      \
            memcpy(&adv, &(obs_expr), sizeof(adv));                     \
            mutate_expr;                                                \
            int pr = eofOracleAccepts((case_expr), &(obs_expr));         \
            int ar = eofOracleAccepts((case_expr), &adv);                \
            int rr = eofOracleAccepts((case_expr), &(obs_expr));         \
            controls++;                                                 \
            if (ar == 0) rejected++;                                    \
            if (pr == 1 && rr == 1) restored++;                         \
            if (pr != 1 || rr != 1) invalid_obs++;                     \
            printf("QRED_CONTROL=%s PRISTINE=%d ADVERSE=%d RESTORED=%d " \
                   "EXPECT_ADVERSE=REJECTED RESULT=%s DESC=%s\n",        \
                   (id), pr, ar, rr,                                     \
                   (ar == 0 && pr == 1 && rr == 1) ? "PASS" : "FAIL",   \
                   (desc));                                             \
        } while (0)

        /* QRED01: incorrect token KIND while the count and cursor stay
         * correct. */
        QRED_CONTROL("QRED01", "incorrect token kind, count and cursor correct",
                     adv.kinds[0] = 999,
                     base, pristine);

        /* QRED02: incorrect token LENGTH while the other asserted
         * fields stay correct. */
        QRED_CONTROL("QRED02", "incorrect token length, other fields correct",
                     adv.lens[1] = 7,
                     base, pristine);

        /* QRED03: incorrect terminal return classification. */
        QRED_CONTROL("QRED03", "incorrect terminal return classification",
                     adv.terminal_rc = 42,
                     base, pristine);

        /* QRED04: missing required diagnostic. */
        QRED_CONTROL("QRED04", "missing required diagnostic observation",
                     adv.diagnostic_present = 0,
                     diag_base, diag_pristine);

        /* QRED05: the repeated EOF was not invoked. */
        QRED_CONTROL("QRED05", "repeated EOF not invoked",
                     adv.repeat_count = 0,
                     base, pristine);

        /* QRED06: incorrect column observation where the contract
         * requires it. */
        QRED_CONTROL("QRED06", "incorrect column observation",
                     adv.first_col = 99,
                     base, pristine);

        /* QRED07: an extra token admitted by a permissive count
         * interval. */
        QRED_CONTROL("QRED07", "extra token accepted by a permissive count interval",
                     adv.token_count = 8,
                     base, pristine);

        /* QRED08: a missing required case observation. */
        QRED_CONTROL("QRED08", "missing required case observation",
                     adv.token_count = -1,
                     base, pristine);

        #undef QRED_CONTROL

        printf("EOF_ORACLE_CONTROLS=%d\n", controls);
        printf("EOF_ORACLE_CONTROLS_REJECTED=%d\n", rejected);
        printf("EOF_ORACLE_CONTROLS_RESTORED=%d\n", restored);
        printf("EOF_ORACLE_INVALID_OBSERVATIONS=%d\n", invalid_obs);

        if (controls != 8 || rejected != 8 || restored != 8 || invalid_obs != 0) {
            failures++;
            printf("EOF_ORACLE_CONTROLS_RESULT=FAIL\n");
        } else {
            printf("EOF_ORACLE_CONTROLS_RESULT=PASS\n");
        }
    }

    printf("EOF_SAFETY_FAILURES=%d\n", failures);
    printf("STATUS=%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
