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

typedef struct {
    const char *id;
    const char *src;
    /* The FROZEN expectation, independent of any other producer. */
    int expect_tokens_min;   /* at least this many tokens */
    int expect_tokens_max;   /* at most this many tokens */
    int expect_lineno;       /* the expected final line number */
    int expect_cursor;       /* the expected final cursor offset */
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
    { "EOF01_empty", "", 0, 0, 1, 0, "no tokens; cursor at 0; EOF at once" },

    /* EOF02: a SINGLE-character source. The one valid character
     * must be consumed as a token, not discarded. */
    { "EOF02_single_char", "x", 1, 1, 1, 1, "one token; cursor at 1" },

    /* EOF03: valid input with NO trailing newline. */
    { "EOF03_no_trailing_nl", "int x;", 1, 8, 1, 6, "tokens emitted; cursor at 6" },

    /* EOF04: the SAME input WITH a trailing newline. The tokenization
     * must be conserved and the cursor must advance by exactly the
     * extra byte. The incumbent lexer COUNTS the consumed newline, so
     * the final lineno is 2. */
    { "EOF04_trailing_nl", "int x;\n", 1, 8, 2, 7, "tokens emitted; cursor at 7; the consumed newline is counted" },

    /* EOF05: an existing lexical construct ENDING AT EOF (an
     * identifier whose last byte is the final input byte). */
    { "EOF05_ident_at_eof", "abc", 1, 1, 1, 3, "identifier consumed whole; cursor at 3" },

    /* EOF06: the same construct ending at EOF with a trailing
     * newline (the conservation pair of EOF05). The consumed newline
     * is counted, so the final lineno is 2. */
    { "EOF06_ident_at_eof_nl", "abc\n", 1, 1, 2, 4, "identifier consumed whole; cursor at 4; the consumed newline is counted" },

    /* EOF07: a TRUNCATED ordinary lexical construct (an unterminated
     * string literal). A defined diagnostic or rejection is required;
     * a crash or a silent success is not. */
    { "EOF07_unterminated_string", "\"abc", 0, 4, 1, 4, "defined handling of the truncated construct" },

    /* EOF08: an existing VALID MULTI-TOKEN fixture, to detect a
     * behavioural regression of the correction. */
    { "EOF08_valid_multitoken", "int x = 1;\n", 1, 12, 2, 11, "full tokenization conserved" },
};

static int NUM_CASES = (int)(sizeof(EOF_CASES) / sizeof(EOF_CASES[0]));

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

int main(void)
{
    int failures = 0;
    int i;

    printf("EOF_SAFETY_CASE_COUNT=%d\n", NUM_CASES);

    for (i = 0; i < NUM_CASES; i++) {
        const eof_case_t *c = &EOF_CASES[i];
        size_t n = strlen(c->src);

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
        memcpy(buf, c->src, n + 1);

        Lexer l;
        memset(&l, 0, sizeof(l));
        lexInit(&l, buf, 0);

        int rc;
        int tok_count = 0;
        int last_type = -1;
        int last_len = 0;
        Lexeme tok;

        /*
         * The production consumption loop. lex() returns 0 at EOF.
         * The loop therefore performs the FINAL lexNextChar() call
         * that observes EOF, and the loop condition performs the one
         * after it -- which is exactly the repeated-EOF operation
         * the defect requires to be safe.
         */
        while ((rc = lex(&l, &tok)) > 0) {
            tok_count++;
            last_type = tok.tk_type;
            last_len = tok.len;
        }

        long cursor = (long)(l.ptr - buf);
        int lineno = l.lineno;

        char rendered[512];
        render_src(rendered, sizeof(rendered), c->src, n);

        int ok = 1;
        if (tok_count < c->expect_tokens_min) ok = 0;
        if (tok_count > c->expect_tokens_max) ok = 0;
        if (lineno != c->expect_lineno) ok = 0;
        if (cursor != c->expect_cursor) ok = 0;

        printf("CASE=%s SRC=[%s] LEN=%zu TOKENS=%d LAST_TYPE=%d LAST_LEN=%d "
               "LINENO=%d CURSOR=%ld EXPECT_TOKENS=%d..%d EXPECT_LINENO=%d "
               "EXPECT_CURSOR=%ld RESULT=%s NOTE=%s\n",
               c->id, rendered, n, tok_count, last_type, last_len,
               lineno, cursor,
               c->expect_tokens_min, c->expect_tokens_max,
               c->expect_lineno, (long)c->expect_cursor,
               ok ? "PASS" : "FAIL", c->expect_note);

        if (!ok) {
            failures++;
            printf("CASE=%s REASON=EXPECTATION_MISMATCH\n", c->id);
        }

        free(buf);
    }

    printf("EOF_SAFETY_FAILURES=%d\n", failures);
    printf("STATUS=%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
