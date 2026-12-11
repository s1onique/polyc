# Source contract for `lexNextChar` (src/lexer.c)

**ACT:** ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01 / W2
**Subject:** `src/lexer.c` SHA-256 `4e083ce339aa27a11307a3102ce77a7eaca4ea4ada2b197793d9d752f68bd213`
at commit `1dc55c3b44257792038edc50927c7d25068bb0b0`.

## 1. The function under qualification

`lexNextChar` (src/lexer.c line 620) is the legacy C lexer's **only**
source of input bytes. `lexCore` (line 1581) calls it as the first
statement of its dispatch loop (line 1587); every other byte the lexer
consumes is obtained either directly from it or from `l->ptr`, which
`lexNextChar` maintains.

The function is compiled in EVERY selector state: it lies outside every
`#ifdef HCC_USE_SELFHOST_COMPONENTS` block (blocks at lines 764,
1128-1263, 1265-1372, 1389, 1605, 1632, 1966). The production `./hcc`
is built without that selector, so this function is the ACTIVE input
path of the shipped compiler.

## 2. The entry implementation

```c
static char lexNextChar(Lexer *l) {
    l->start = l->ptr;
    LexFile *lex_file;
    char ch = '\0';
    if (l->ptr) {
        ch = *l->ptr;              /* (A) THE ONLY INPUT READ */
    }
    if (ch == '\0') {
        if (listEmpty(l->files)) return '\0';   /* (B) EOF, no advance */
        if ((lex_file = listPop(l->files)) == NULL) {
            return '\0';
        }
        l->cur_file = lex_file;
        l->ptr = lex_file->ptr;
        l->lineno = lex_file->lineno;
        l->line_start_ptr = lex_file->line_start_ptr;
        ch = *l->ptr;              /* (C) read of the popped file */
        l->cur_ch = ch;
        l->start = l->ptr;
        l->ptr++;                 /* (D) UNCONDITIONAL advance */
        return ch;
    } else {
        l->cur_ch = ch;
        l->start = l->ptr;
        l->ptr++;                 /* (E) advance past the byte read */
    }
    return ch;
}
```

## 3. The measured defect

**(A) is the whole of the input-boundary logic.** The function decides
"is this EOF?" by looking at ONE BYTE at the cursor. It has **no
access to the logical input length**: `Lexer` carries `ptr` and
`start` but no extent, and `LexFile` carries `ptr`, `lineno`,
`line_start_ptr` and `src` (an `AoStr` whose `len` IS the logical
length, set at line 741 and 707) but no extent the cursor is compared
against.

The function therefore requires an **incidental** property of its
input: that a NUL byte exists at the logical end. That property holds
for the file route (`lexReadfile`, line 673, allocates `len+1` and
writes `buf[len] = '\0'`) but is **not part of the lexer's contract**:
`lexPushString` (line 737) takes a caller buffer and a length and
stores them verbatim (`src_code->data = src; src_code->len = len;`),
making no sentinel promise. The REPL (src/repl.c:1331) and the LSP
(src/lsp.c:254) both use that route.

When the sentinel is absent, (A) reads **one byte beyond the valid
input-storage extent** and (E) advances the cursor past the logical
end, so the overread is repeated and unbounded by the input.

### Executable observation (RED01)

A 6-byte input (`"int x;"`) pushed through the production
`lexPushString` route with a **tight** `malloc(6)` (no sentinel slot)
produces, under AddressSanitizer:

```
ERROR: AddressSanitizer: heap-buffer-overflow on address 0x000107b00716
READ of size 1 at 0x000107b00716 thread T0
    #0 lexNextChar+0x188
    #1 lexCore+0x1b8
    #2 lex+0x2c
0x000107b00716 is located 0 bytes after 6-byte region [0x000107b00710,0x000107b00716)
SUMMARY: AddressSanitizer: heap-buffer-overflow ... in lexNextChar
```

The faulting frame is the production function itself and the faulting
address is exactly one byte past the logical end of the input.

## 4. What is NOT the defect

These were measured and are **excluded**, so the correction does not
chase them:

| Hypothesis | Measurement | Verdict |
|---|---|---|
| `lexNextChar` advances the cursor past the NUL on the ordinary path | instrumented trace: `normal_advance` leaves `l->ptr` AT the NUL (offset == length); EOF is then taken at (B) without advancing | EXCLUDED |
| the block-comment scanner's `*(l->ptr + 1)` (line 815) overreads | ASAN subject with a tight buffer and an unterminated `/*a`: no finding | EXCLUDED for this defect (it reads the NUL, which is in bounds on a sentinel-terminated buffer) |
| the operator-classify path promotes the cursor | probe over `=`, `<`, `<<`, `++`, `&`, `>>` at EOF: cursor == length in every case | EXCLUDED |
| the empty-include file-pop route | include of a 0-byte file through the real `lexInclude` route: no finding | EXCLUDED |
| the EOF roster on sentinel-terminated buffers | the eight frozen cases: 8/8 PASS, no ASAN finding | EXCLUDED -- the roster is a conservation witness, not the RED |

## 5. The contract the correction must satisfy

* **S01** every character access respects the valid input-storage extent;
* **S02** logical EOF is represented according to the existing lexer contract -- the incumbent contract represents EOF by the NUL sentinel and the `'\0'` return; the correction must keep that representation **and** make it hold when no sentinel exists;
* **S03** repeated EOF operations do not cause out-of-bounds access;
* **S04** valid final input characters are not silently discarded;
* **S05** EOF does not introduce artificial tokens;
* **S06** EOF does not cause unbounded cursor advancement -- the cursor must stop at the logical end;
* **S07** valid-input tokenization remains unchanged;
* **S08** existing diagnostic semantics are preserved unless the old behaviour was undefined -- the old behaviour *was* undefined (an out-of-bounds read), so only that is permitted to change;
* **S09** input ownership and lifecycle remain valid;
* **S10** the correction must not require callers to satisfy a NEW undocumented buffer contract -- the length the caller already passes is the bound to use.

## 6. The length the correction may use

`LexFile->src->len` is the logical length of the current file and is
already maintained by both producers:

* `lexPushFile` line 707: `src_code->len = file_len;`
* `lexPushString` line 741: `src_code->len = len;`

`l->cur_file` is the file the cursor is currently in. The correction
can therefore bound its reads by the incumbent length the callers
already supply, with no new caller obligation and no ownership change.
