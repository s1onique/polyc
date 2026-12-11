# Implementation account — the legacy C lexer's EOF boundary

**ACT:** ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01 / W3
**Authorized production scope:** `src/lexer.c`, function `lexNextChar`
and the smallest directly necessary supporting logic in the same file.

## 1. The demonstrated cause

`lexNextChar` obtained **every** input byte from a single place:

```c
if (l->ptr) {
    ch = *l->ptr;      /* the only input read */
}
```

It then decided "is this EOF?" by asking whether that byte was NUL.
The function had **no access to the logical input length**: neither
`Lexer` nor `LexFile` carried an extent that the cursor was compared
against. So the lexer's EOF detection rested on an *incidental*
property of its input — that a NUL byte happened to sit at the logical
end.

* `lexReadfile` (src/lexer.c:673) allocates `len+1` and writes
  `buf[len] = '\0'`, so the file route happens to satisfy it.
* `lexPushString` (src/lexer.c:737) takes a caller buffer and a
  length **verbatim** (`src_code->data = src; src_code->len = len;`)
  and promises no sentinel. The REPL (src/repl.c:1331) and the LSP
  (src/lsp.c:254) both use that route.

On an input without the sentinel, the read at `l->ptr` is one byte
**past the valid input-storage extent**, and the subsequent `l->ptr++`
advances the cursor past the logical end as well, so the overread
repeats and is not bounded by the input.

That was reproduced executably before any correction: under
AddressSanitizer, a 6-byte input through the production
`lexPushString` route produced `heap-buffer-overflow ... READ of size
1 ... 0 bytes after 6-byte region`, with the faulting frame
`lexNextChar+0x188` ← `lexCore` ← `lex`.

## 2. The correction

Two changes, both inside the authorized scope:

**(a) A directly necessary helper, `lexAtInputEnd`.** It reports
whether the cursor has reached the logical end of the *current* input,
using the length the caller **already supplies**:

```c
static int lexAtInputEnd(Lexer *l) {
    if (!l->ptr || !l->cur_file || !l->cur_file->src) return 0;
    char *base = l->cur_file->src->data;
    if (!base) return 0;
    s64 len = (s64)l->cur_file->src->len;
    if (len < 0) len = 0;
    return (s64)(l->ptr - base) >= len;
}
```

`LexFile->src->len` is the logical length, maintained by both
producers (`lexPushFile` line 707, `lexPushString` line 741). It is
**read only**; the correction takes, copies, frees and re-allocates
nothing, so ownership and lifetime are untouched. When there is no
file context the helper returns 0 and the incumbent behaviour applies
unchanged.

**(b) The two reads in `lexNextChar` are bounded by it**, and the
file-pop branch no longer advances the cursor past the end of a popped
file that is already at its logical end:

```c
if (l->ptr && !lexAtInputEnd(l)) {
    ch = *l->ptr;
}
...
ch = '\0';
if (l->ptr && !lexAtInputEnd(l)) {
    ch = *l->ptr;
}
l->cur_ch = ch;
l->start = l->ptr;
if (ch != '\0') {
    l->ptr++;
}
```

## 3. Why this addresses the demonstrated cause

The cause was an **unbounded read**: the lexer had no notion of where
the input ended, so it read whatever byte was at the cursor. The
correction gives it that notion, using a length that was already
recorded by the incumbent code. Every read is now preceded by a
check that the cursor is strictly inside the logical input, so no
read can be at or beyond the input's end.

The correction therefore changes **only** the behaviour that was
undefined: the read past the end. The sentinel contract is preserved
exactly — a NUL byte *inside* the input is still logical EOF, and
`lexNextChar` still returns `'\0'` at EOF, which `lexCore` maps to
"end of input" (src/lexer.c `case '\0': return 0;`). The only new
case is the input that ends *without* a sentinel, which previously
read out of bounds.

## 4. Why nothing else changed

* For every input whose length the lexer already knew, `lexAtInputEnd`
  is **false** at every byte the incumbent read, so the byte sequence
  the lexer sees, and therefore the token stream, is byte-for-byte the
  incumbent's. The only difference is at the very end of the input.
* No exported symbol, struct field, token kind or selector define was
  touched: `src/lexer.h` is byte-identical, and the helper is
  `static`.
* No caller was changed and no new caller obligation was created
  (S10): the bound used is the length callers already pass.
* `src/lexer.c` is the only modified path; `git diff --numstat` gives
  49 insertions and 3 deletions.

## 5. The measured GREEN

Against the corrected source, with the **unchanged** frozen witnesses:

| Witness | Result |
|---|---|
| RED01 (unchanged) | exit 0, no ASAN finding; the three expected tokens are produced and EOF is reached cleanly — the original RED condition is ABSENT |
| EOF01..EOF08 (unchanged roster) | `EOF_SAFETY_FAILURES=0`, `STATUS=PASS` |
| LEXER07 direct differential | 89 pass / 0 fail |
| LEXER08 direct differential | 45 pass / 0 fail |
| LEXER09 direct differential | 23 pass / 0 fail |

The frozen expectations were **not** modified by the correction: the
harness source is byte-identical to the RED commit's version.

## 6. What was deliberately NOT done

* No sanitizer diagnostic was suppressed and no instrumentation was
  disabled.
* The regression case was not skipped and no expectation was relaxed.
* No arbitrary padding was added: the bound is the incumbent length,
  not a guessed extra margin.
* EOF is not returned unconditionally early: the guard fires only once
  the whole logical input has been consumed.
* G0 was not redirected to a different implementation, and the legacy
  lexer was not disabled: `lexNextChar` remains the active input path
  of the shipped compiler.
* The lexer was not rewritten and no unrelated lexical behaviour was
  touched.
* The existing oracle assertions and the frozen WP-001 case and
  negative-control contracts were not altered.
