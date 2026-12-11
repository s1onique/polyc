// tools/quality/wp001-driver-takeover01-diff.HC
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// THE PRODUCTION G0/G1 DIFFERENTIAL RUNNER -- CORRECTED OBSERVATION MODEL.
//
// WHAT WAS WRONG
//
// The predecessor runner compared ONE selected file per case, and it
// read the expected class only when that class was nonzero. Six
// independently reproduced defects followed from that design:
//
//   W1  an artifact produced for a case that expects NONE was accepted
//   W2  MH_BUNDLE (filetype 8) was accepted as MH_DYLIB
//   W3  "artifact count" was 0 or 1, so a route that writes three files
//       was observed through one of them
//   W4  ARCHITECTURE, REQUIRED_SYMBOLS and EXECUTION_RESULT were
//       ADVERTISED and never checked
//   W5  the ELF branch read `e_type` past a truncated file's logical
//       length, and it ignored its own `path` parameter
//   W6  a file literally named `-` was never observed, so the case
//       reported NONE
//
// WHAT THIS RUNNER DOES NOW
//
// One invocation is observed as a COMPLETE BOUNDED OBSERVATION:
//
//   exit status, stdout digest and kind, stderr digest, the FULL
//   filesystem artifact roster (relative path, class, architecture,
//   content digest, required-symbol status, semantic validation
//   status, archive members and member payload digest), and the
//   runtime result of any produced executable.
//
// Every case must then satisfy THREE INDEPENDENT predicates:
//
//   A. OBSERVATION VALIDITY  every required observation is well formed
//                            and independently validated
//   B. EXPECTED BEHAVIOUR    each producer matches the table
//   C. DIFFERENTIAL EQUIVALENCE  the two producers agree on the
//                            dimensions that apply to the case
//
//   CASE_PASS = G0_VALID AND G1_VALID
//               AND G0_MATCHES AND G1_MATCHES AND EQUIVALENT
//
// Two invalid or two unexpected outputs therefore CANNOT pass: the
// comparison is no longer the only gate.
//
// USAGE
//
//   wp001-driver-takeover01-diff <cases.tsv> <g0-hcc> <g1-hcc> \
//                                <workdir> <fixture-dir>
//
// THE CASE TABLE is ONE keyed table, 8 TSV fields per non-comment row:
//
//   case_id argv expected_exit stdout_kind stdout_nonempty
//   fs_roster required_symbols runtime_exit
//
//   stdout_kind      NONE | TEXT | ASM
//   stdout_nonempty  YES | NO
//   fs_roster        `relative_path:CLASS` comma separated, or NONE
//   required_symbols comma separated symbol names, or NONE
//   runtime_exit     integer, or NONE
//
// Each row is consumed EXACTLY ONCE. A duplicate case_id, a missing
// field, an unparsable row, an unknown class name or a roster larger
// than the runner can hold is an ERROR: the run fails closed with exit
// status 2 and no case is reported as passing.
//
// F-POLYC-TOOLS: PolyC source. No Python, no shell script, no
// dependency. The runner drives the platform tools the repository
// already requires (`cc`, `nm`, `ar`) for the independent dimension
// checks; it does not reimplement them.

#include "../../src/holyc-lib/memory_defs.HH"
#include "../../src/holyc-lib/io_defs.HH"

#define MAXCASE      64
#define MAXART        8
#define MAXSYM        4
#define MAXFLD        9
#define NAMECAP     256

// The artifact classes. They are DISJOINT, and each is derived from the
// artifact's BYTES, never from its name.
#define CLASS_NONE    0
#define CLASS_OBJECT  1
#define CLASS_EXEC    2
#define CLASS_ASM     3
#define CLASS_DYLIB   4
#define CLASS_ARCHIVE 5
#define CLASS_BUNDLE  6
#define CLASS_TEXT    7
#define CLASS_INVALID 8

// The stdout kinds.
#define OUTK_NONE 0
#define OUTK_TEXT 1
#define OUTK_ASM  2
#define OUTK_BAD  9

// The architectures this runner can name.
#define ARCH_UNKNOWN 0
#define ARCH_ARM64   1
#define ARCH_X86_64  2

// THE EXPECTED ARCHITECTURE OF EVERY MACH-O ARTIFACT.
//
// It is the architecture of the PRODUCERS themselves on this target
// (verified with `file`), not an assumption: a valid x86_64 object must
// be rejected where an arm64 one is expected.
#define EXPECTED_ARCH ARCH_ARM64

// The Mach-O filetypes, from Apple's loader.h. They are DISJOINT: a
// bundle is NOT a dynamic library.
#define MH_OBJECT  1
#define MH_EXECUTE 2
#define MH_DYLIB   6
#define MH_BUNDLE  8

// The arena: every variable-length value (paths, symbol names, digests)
// lives in ONE byte arena and is referenced by OFFSET. The runner
// declares a small, fixed number of file-scope arrays on purpose: this
// compiler is measured to fail to emit a label for a static array once
// a file declares many of them, and the tool then fails to link.
#define ARENA_CAP 262144
static U8  ARENA[ARENA_CAP];
static I64 ARENA_N;

// The integer fields.
#define PC_STRIDE  8
#define EA_STRIDE  4
#define OB_STRIDE  8

// Per-producer, per-case fields.
#define PC_EXIT     0
#define PC_OUTKIND  1
#define PC_OUTDIG   2
#define PC_ERRDIG   3
#define PC_ARTCOUNT 4
#define PC_RUNTIME  5
#define PC_VALID    6
#define PC_OUTSIZE  7

// Per-observation artifact fields.
#define OB_CLASS    0
#define OB_ARCH     1
#define OB_DIG      2
#define OB_SYMS     3
#define OB_MEMBERS  4
#define OB_MEMDIG   5
#define OB_SEM      6
#define OB_PATH     7

// Per-case expectation fields.
#define EX_EXIT        0
#define EX_OUTKIND     1
#define EX_OUTNONEMPTY 2
#define EX_ARTCOUNT    3
#define EX_SYMCOUNT    4
#define EX_RUNTIME     5
#define EX_PRESENT     6
#define EX_SYMBASE     7

// Per-expectation artifact fields.
#define EA_CLASS  0
#define EA_PATH   1
#define EA_RES1   2
#define EA_RES2   3

#define IVC_EXP_TOTAL  (MAXCASE * PC_STRIDE)
#define IVC_CAP        (IVC_EXP_TOTAL + 2 * MAXCASE * PC_STRIDE)
#define IVA_EXP_TOTAL  (MAXCASE * MAXART * EA_STRIDE)
#define IVA_CAP        (IVA_EXP_TOTAL + 2 * MAXCASE * MAXART * OB_STRIDE)

static I64 IVC[IVC_CAP];
static I64 IVA[IVA_CAP];

// The scratch buffers. They are file-scope for the same measured reason.
static U8 CMD_BUF[8192];
static U8 PATH_BUF[2048];
static U8 TMP_BUF[2048];
static U8 *FLD[MAXFLD];

// Split one TSV line in place. Returns the field count.
//
// It is defined HERE, before its first use, because this compiler needs
// a definition rather than a forward declaration.
static I64 SplitTabs(U8 *line, I64 max) {
  I64 n = 0;
  U8 *p = line;
  while (n < max) {
    FLD[n] = p;
    n = n + 1;
    U8 *e = p;
    while (*e != 0 && *e != '\t') e = e + 1;
    if (*e == 0) break;
    *e = 0;
    p = e + 1;
  }
  return n;
}


static I64 CASECOUNT;
static I64 failures;
static I64 g0_expect_failures;
static I64 g1_expect_failures;
static I64 invalid_observations;
static I64 disagreements;
static I64 executed;

// The classification side channel. `ClassifyArtifact` returns the class
// and records two facts about the file it just read.
static I64 CLS_ARCH;
static I64 CLS_SEM;

static I64 ExpBase(I64 c) { return c * PC_STRIDE; }
static I64 ProdBase(I64 p, I64 c) { return IVC_EXP_TOTAL + ((p * MAXCASE) + c) * PC_STRIDE; }
static I64 ExpArtBase(I64 c, I64 a) { return (c * MAXART + a) * EA_STRIDE; }
static I64 ArtBase(I64 p, I64 c, I64 a) {
  return IVA_EXP_TOTAL + (((p * MAXCASE) + c) * MAXART + a) * OB_STRIDE;
}

// ------------------------------------------------------------------
// The arena.
// ------------------------------------------------------------------
static I64 ArenaReserve(I64 n) {
  if (ARENA_N + n > ARENA_CAP) return -1;
  I64 off = ARENA_N;
  ARENA_N = ARENA_N + n;
  I64 i = 0;
  while (i < n) { ARENA[off + i] = 0; i = i + 1; }
  return off;
}

static U8 *ArenaAt(I64 off) {
  if (off < 0) return TMP_BUF;
  return ARENA + off;
}

static I64 ArenaPut(U8 *s) {
  I64 n = 0;
  while (s[n] != 0) n = n + 1;
  I64 off = ArenaReserve(n + 1);
  if (off < 0) return -1;
  I64 i = 0;
  while (i < n) { ARENA[off + i] = s[i]; i = i + 1; }
  ARENA[off + n] = 0;
  return off;
}

static I64 Len(U8 *s) {
  I64 n = 0;
  while (s[n] != 0) n = n + 1;
  return n;
}

static I64 StrEq(U8 *a, U8 *b) {
  I64 i = 0;
  while (a[i] != 0 && b[i] != 0) {
    if (a[i] != b[i]) return 0;
    i = i + 1;
  }
  if (a[i] != 0) return 0;
  if (b[i] != 0) return 0;
  return 1;
}

static U0 CopyStr(U8 *dst, I64 max, U8 *src) {
  I64 i = 0;
  while (i < max - 1 && src[i] != 0) {
    dst[i] = src[i];
    i = i + 1;
  }
  dst[i] = 0;
}

static U0 App(U8 *buf, I64 max, I64 *n, U8 *s) {
  I64 i = 0;
  while (s[i] != 0 && *n < max - 1) {
    buf[*n] = s[i];
    *n = *n + 1;
    i = i + 1;
  }
  buf[*n] = 0;
}

static U0 AppCh(U8 *buf, I64 max, I64 *n, U8 c) {
  if (*n < max - 1) {
    buf[*n] = c;
    *n = *n + 1;
  }
  buf[*n] = 0;
}

// A 64-bit FNV-1a digest of a byte range, rendered as 16 hex digits.
//
// The runner needs a CONTENT digest so that two artifacts are compared
// by their BYTES and not by their names. FNV-1a is not a cryptographic
// hash and is not claimed to be: it is a stable content fingerprint
// that DETECTS a difference.
static U0 Digest(U8 *buf, I64 size, U8 *out) {
  I64 h = 14695981039346656037;
  I64 i = 0;
  while (i < size) {
    h = h ^ buf[i];
    h = h * 1099511628211;
    i = i + 1;
  }
  I64 k = 0;
  while (k < 16) {
    I64 nib = h & 15;
    U8 *p = out + k;
    if (nib < 10) *p = 48 + nib;
    else *p = 87 + nib;
    h = h >> 4;
    k = k + 1;
  }
  out[16] = 0;
}

// Digest a byte range into a fresh arena slot. Returns the offset, or
// -1 when the arena is exhausted.
static I64 DigestIntoArena(U8 *buf, I64 size) {
  I64 off = ArenaReserve(17);
  if (off < 0) return -1;
  Digest(buf, size, ARENA + off);
  return off;
}

// Build `dir` + "/" + `name` into `dst`.
static U0 JoinPath(U8 *dst, I64 max, U8 *dir, U8 *name) {
  I64 n = 0;
  dst[0] = 0;
  App(dst, max, &n, dir);
  I64 i = 0;
  while (dir[i] != 0) i = i + 1;
  if (i > 0) {
    if (dir[i - 1] != 47) AppCh(dst, max, &n, 47);
  }
  App(dst, max, &n, name);
}

// The symbol-name offsets, one per (case, symbol). They live beside the
// arena because a symbol NAME is variable-length but its slot count is
// fixed by the table's declared maximum.
static I64 SYMOFF[MAXCASE * MAXSYM];

// The argv-line offset of each case. The line is interned into the arena
// so that it survives the case table's own buffer.
static I64 ARGOFF[MAXCASE];

// The class of an artifact, named by the table.
static I64 ClassFromName(U8 *s) {
  if (StrEq(s, "NONE"))    return CLASS_NONE;
  if (StrEq(s, "OBJECT"))  return CLASS_OBJECT;
  if (StrEq(s, "EXEC"))    return CLASS_EXEC;
  if (StrEq(s, "ASM"))     return CLASS_ASM;
  if (StrEq(s, "DYLIB"))   return CLASS_DYLIB;
  if (StrEq(s, "ARCHIVE")) return CLASS_ARCHIVE;
  if (StrEq(s, "BUNDLE"))  return CLASS_BUNDLE;
  if (StrEq(s, "TEXT"))    return CLASS_TEXT;
  if (StrEq(s, "INVALID")) return CLASS_INVALID;
  return -1;
}

static I64 OutKindFromName(U8 *s) {
  if (StrEq(s, "NONE")) return OUTK_NONE;
  if (StrEq(s, "TEXT")) return OUTK_TEXT;
  if (StrEq(s, "ASM"))  return OUTK_ASM;
  return -1;
}

// Parse a non-negative decimal integer. Returns -1 when the string is
// not a plain integer, and -2 when it would overflow a signed 64-bit
// value.
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / W1.
//
// The predecessor guarded the MULTIPLY precondition only
// (`v > 922337203685477580`), so the ADDITION could still overflow: at
// v == 922337203685477580 the product is exactly representable, but
// `v * 10 + digit` wraps for digit >= 8. A long enough digit string then
// wraps back into a SMALL POSITIVE value, and "92233720368547758080"
// was measured to parse as 0 and satisfy an exit expectation of 0.
//
// Both preconditions are now established BEFORE the arithmetic.
static I64 ParseInt(U8 *s) {
  I64 n = 0;
  I64 v = 0;
  if (s[0] == 0) return -1;
  while (s[n] != 0) {
    I64 digit = s[n] - 48;
    if (digit < 0 || digit > 9) return -1;
    if (v > 922337203685477580) return -2;
    if (v == 922337203685477580 && digit > 7) return -2;
    v = v * 10 + digit;
    n = n + 1;
  }
  return v;
}

// Parse the runtime field into THREE distinct states (W1):
//
//   RUNTIME_EXPECTATION_ABSENT  -> -1   (`NONE`)
//   RUNTIME_EXPECTATION_PRESENT -> 0..255 (the required ordinary exit status)
//   RUNTIME_EXPECTATION_INVALID -> -2   (bad syntax, overflow, or a value
//                                        outside the platform's ordinary
//                                        8-bit exit-status domain)
//
// The predecessor represented both ABSENT and INVALID as -1, and the
// caller rejected only values below -1, so a malformed runtime value
// silently disabled runtime validation. The caller now rejects every
// value below -1, i.e. exactly the INVALID state.
static I64 ParseRuntime(U8 *s) {
  if (StrEq(s, "NONE")) return -1;
  I64 r = ParseInt(s);
  if (r < 0) return -2;
  if (r > 255) return -2;
  return r;
}

// Split a comma-separated list in place, writing the item pointers into
// `items`. Returns the number of items, or -1 on overflow.
static U8 *ITEM[MAXART + MAXSYM + 1];
static I64 SplitCommas(U8 *s, I64 max) {
  I64 n = 0;
  U8 *p = s;
  while (1) {
    if (n >= max) return -1;
    ITEM[n] = p;
    n = n + 1;
    U8 *e = p;
    while (*e != 0 && *e != ',') e = e + 1;
    if (*e == 0) break;
    *e = 0;
    p = e + 1;
  }
  return n;
}

// Load the keyed case table. Returns the number of cases, or a negative
// error code. Every row is consumed EXACTLY ONCE: a duplicate case_id is
// an error, and so is a row that does not carry all eight fields.
static I64 LoadCases(U8 *path) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return -1;
  ARENA_N = 0;
  CASECOUNT = 0;
  I64 i = 0;
  U8 *line = buf;
  I64 lineno = 0;
  I64 finished = 0;
  while (finished == 0) {
    I64 atend = 0;
    if (i >= size) {
      atend = 1;
      finished = 1;
    } else if (buf[i] == 10) {
      buf[i] = 0;
      atend = 1;
    }
    if (atend == 1) {
      lineno = lineno + 1;
      if (*line != 0 && *line != '#') {
        I64 n = SplitTabs(line, MAXFLD);
        // W6 -- EXACT EIGHT-FIELD GRAMMAR.
        //
        // The predecessor rejected only rows with FEWER than eight
        // fields, so any number of EXTRA trailing fields was silently
        // ignored. A row that does not carry exactly the eight declared
        // fields is now a hard error.
        if (n != 8) {
          "REASON_DETAIL=case table row %d does not carry exactly 8 fields (got %d)\n", lineno, n;
          return -3;
        }
        if (CASECOUNT >= MAXCASE) return -5;

        // The id is the join key. A duplicate is a hard error.
        U8 *id = FLD[0];
        // W6 -- NONEMPTY_CASE_ID. An empty key is not a key.
        if (*id == 0) {
          "REASON_DETAIL=empty case id at row %d (%d chars)\n", lineno, 0;
          return -3;
        }
        if (*FLD[1] == 0) {
          "REASON_DETAIL=empty argv at row %d\n", lineno;
          return -3;
        }
        I64 d = 0;
        while (d < CASECOUNT) {
          if (StrEq(ArenaAt(IVC[ExpBase(d) + EX_PRESENT]), id)) {
            "REASON_DETAIL=duplicate case id at row %d\n", lineno;
            return -4;
          }
          d = d + 1;
        }

        I64 c = CASECOUNT;
        I64 b = ExpBase(c);
        I64 idoff = ArenaPut(id);
        if (idoff < 0) return -6;
        IVC[b + EX_PRESENT] = idoff;

        I64 argoff = ArenaPut(FLD[1]);
        if (argoff < 0) return -6;
        ARGOFF[c] = argoff;

        I64 ex = ParseInt(FLD[2]);
        if (ex < 0) { "REASON_DETAIL=bad exit field at row %d\n", lineno; return -3; }
        IVC[b + EX_EXIT] = ex;

        I64 k = OutKindFromName(FLD[3]);
        if (k < 0) { "REASON_DETAIL=bad stdout kind at row %d\n", lineno; return -3; }
        IVC[b + EX_OUTKIND] = k;

        if (StrEq(FLD[4], "YES")) IVC[b + EX_OUTNONEMPTY] = 1;
        else if (StrEq(FLD[4], "NO")) IVC[b + EX_OUTNONEMPTY] = 0;
        else { "REASON_DETAIL=bad stdout_nonempty at row %d\n", lineno; return -3; }

        // W6 -- CROSS_FIELD_CONSISTENCY. "there is no stdout kind" and
        // "stdout must be nonempty" contradict each other: the row would
        // be unsatisfiable by construction, so it is rejected BEFORE a
        // compiler is invoked instead of failing later as a case.
        if (IVC[b + EX_OUTKIND] == OUTK_NONE && IVC[b + EX_OUTNONEMPTY] == 1) {
          "REASON_DETAIL=contradictory stdout expectation at row %d\n", lineno;
          return -3;
        }

        I64 rt = ParseRuntime(FLD[7]);
        if (rt < -1) { "REASON_DETAIL=bad runtime field at row %d\n", lineno; return -3; }
        IVC[b + EX_RUNTIME] = rt;

        // The filesystem roster.
        I64 arts = 0;
        if (!StrEq(FLD[5], "NONE")) {
          I64 m = SplitCommas(FLD[5], MAXART);
          if (m < 0) { "REASON_DETAIL=roster too large at row %d\n", lineno; return -3; }
          I64 a = 0;
          while (a < m) {
            U8 *spec = ITEM[a];
            U8 *colon = 0;
            I64 q = 0;
            while (spec[q] != 0) {
              if (spec[q] == 58 && colon == 0) colon = spec + q;
              q = q + 1;
            }
            if (colon == 0) { "REASON_DETAIL=roster entry without class at row %d\n", lineno; return -3; }
            *colon = 0;
            I64 cls = ClassFromName(colon + 1);
            if (cls < 0) { "REASON_DETAIL=unknown class in roster at row %d\n", lineno; return -3; }
            if (cls == CLASS_NONE || cls == CLASS_INVALID) {
              "REASON_DETAIL=invalid expected class in roster at row %d\n", lineno;
              return -3;
            }
            // W6 -- EXPECTED_ARTIFACT_PATH_UNIQUENESS. Two roster entries
            // for the same relative path describe one file twice, so the
            // row cannot be satisfied by any observation. Reject it as a
            // TABLE error rather than as a later case mismatch.
            I64 dupx = 0;
            while (dupx < arts) {
              I64 xb = ExpArtBase(c, dupx);
              if (StrEq(ArenaAt(IVA[xb + EA_PATH]), spec)) dupx = arts + 1;
              else dupx = dupx + 1;
            }
            if (dupx > arts) {
              "REASON_DETAIL=duplicate expected artifact path at row %d\n", lineno;
              return -3;
            }
            I64 poff = ArenaPut(spec);
            if (poff < 0) return -6;
            I64 ab = ExpArtBase(c, a);
            IVA[ab + EA_PATH] = poff;
            IVA[ab + EA_CLASS] = cls;
            arts = arts + 1;
            a = a + 1;
          }
        }
        IVC[b + EX_ARTCOUNT] = arts;

        // The required-symbol roster.
        I64 syms = 0;
        if (!StrEq(FLD[6], "NONE")) {
          I64 m = SplitCommas(FLD[6], MAXSYM);
          if (m < 0) { "REASON_DETAIL=symbol roster too large at row %d\n", lineno; return -3; }
          I64 a = 0;
          while (a < m) {
            I64 soff = ArenaPut(ITEM[a]);
            if (soff < 0) return -6;
            SYMOFF[c * MAXSYM + a] = soff;
            syms = syms + 1;
            a = a + 1;
          }
        }
        IVC[b + EX_SYMCOUNT] = syms;
        CASECOUNT = CASECOUNT + 1;
      }
      line = buf + i + 1;
    }
    i = i + 1;
  }
  return CASECOUNT;
}

// ------------------------------------------------------------------
// THE CLASSIFIER.
//
// Every class is derived from the artifact's BYTES. The filename is
// never consulted: a compiler that writes an executable into a .o path
// must be detected as the wrong class.
//
// The Mach-O filetypes are DISJOINT. A bundle (8) is NOT a dynamic
// library (6), and an unsupported filetype is INVALID rather than
// silently "assembly".
//
// The ELF branch validates the identity bytes, the class, the
// endianness and the FULL header length BEFORE it interprets `e_type`.
// A 17-byte ELF-magic file is therefore rejected instead of being
// classified from a byte beyond its recorded length.
// ------------------------------------------------------------------

static I64 LE16(U8 *p) { return p[0] + p[1] * 256; }
static I64 LE32(U8 *p) { return p[0] + p[1] * 256 + p[2] * 65536 + p[3] * 16777216; }
static I64 BE16(U8 *p) { return p[1] + p[0] * 256; }
static I64 BE32(U8 *p) {
  return p[3] + p[2] * 256 + p[1] * 65536 + p[0] * 16777216;
}

static I64 MachArch(I64 cputype) {
  if (cputype == 0x01000007) return ARCH_X86_64;
  if (cputype == 0x0100000C) return ARCH_ARM64;
  if (cputype == 7) return ARCH_X86_64;
  if (cputype == 12) return ARCH_ARM64;
  return ARCH_UNKNOWN;
}

static I64 MachClass(I64 filetype) {
  if (filetype == MH_OBJECT)  return CLASS_OBJECT;
  if (filetype == MH_EXECUTE) return CLASS_EXEC;
  if (filetype == MH_DYLIB)   return CLASS_DYLIB;
  if (filetype == MH_BUNDLE)  return CLASS_BUNDLE;
  return CLASS_INVALID;
}

// The Mach-O branch. `magic64` selects the 64-bit header layout.
//
// The header length, the command-table length and the CPU type are all
// validated BEFORE the filetype is believed: a file whose magic and
// filetype merely LOOK plausible is not a valid Mach-O image.
static I64 ClassifyMachO(U8 *buf, I64 size, I64 magic64) {
  I64 hdr = 0;
  if (magic64 == 1) hdr = 32;
  else hdr = 28;
  if (size < hdr) return CLASS_INVALID;
  I64 cputype = LE32(buf + 4);
  I64 filetype = LE32(buf + 12);
  I64 ncmds = LE32(buf + 16);
  I64 sizeofcmds = LE32(buf + 20);
  if (ncmds > 4096) return CLASS_INVALID;
  if (sizeofcmds > size - hdr) return CLASS_INVALID;
  I64 cls = MachClass(filetype);
  I64 arch = MachArch(cputype);
  CLS_ARCH = arch;
  if (cls == CLASS_INVALID) { CLS_SEM = 0; return CLASS_INVALID; }
  if (arch == ARCH_UNKNOWN) { CLS_SEM = 0; return CLASS_INVALID; }
  CLS_SEM = 1;
  return cls;
}

// The ELF branch.
//
// EI_CLASS (byte 4) and EI_DATA (byte 5) are validated first. `e_type`
// lives at offset 16 and needs EIGHTEEN bytes, and the FULL header needs
// 52 (ELF32) or 64 (ELF64) bytes; every one of those lengths is checked
// before the field is read.
static I64 ClassifyELF(U8 *buf, I64 size) {
  if (size < 16) return CLASS_INVALID;
  I64 eclass = buf[4];
  I64 edata = buf[5];
  if (eclass != 1 && eclass != 2) return CLASS_INVALID;
  if (edata != 1 && edata != 2) return CLASS_INVALID;
  I64 hdr = 0;
  if (eclass == 1) hdr = 52;
  else hdr = 64;
  if (size < hdr) return CLASS_INVALID;
  if (size < 18) return CLASS_INVALID;
  I64 etype = 0;
  I64 machine = 0;
  if (edata == 1) {
    etype = LE16(buf + 16);
    machine = LE16(buf + 18);
  } else {
    etype = BE16(buf + 16);
    machine = BE16(buf + 18);
  }
  I64 arch = ARCH_UNKNOWN;
  if (machine == 183) arch = ARCH_ARM64;      // EM_AARCH64
  if (machine == 62) arch = ARCH_X86_64;      // EM_X86_64
  CLS_ARCH = arch;
  if (arch == ARCH_UNKNOWN) { CLS_SEM = 0; return CLASS_INVALID; }
  CLS_SEM = 1;
  if (etype == 1) return CLASS_OBJECT;        // ET_REL
  if (etype == 2) return CLASS_EXEC;          // ET_EXEC
  if (etype == 3) return CLASS_DYLIB;         // ET_DYN
  return CLASS_INVALID;
}

// Is the buffer printable text? A NUL byte, or any byte outside the
// printable/layout range, means it is NOT text.
static I64 IsTextBytes(U8 *buf, I64 size) {
  I64 i = 0;
  while (i < size) {
    I64 ch = buf[i];
    I64 ok = 0;
    if (ch == 9) ok = 1;
    if (ch == 10) ok = 1;
    if (ch == 13) ok = 1;
    if (ch >= 32 && ch <= 126) ok = 1;
    if (ok == 0) return 0;
    i = i + 1;
  }
  return 1;
}

// Does the file assemble? This is the SEMANTIC validation for the ASM
// class: a garbage file that two producers happen to share must not
// satisfy an assembly expectation.
static I64 Assembles(U8 *path, U8 *wd) {
  I64 n = 0;
  CMD_BUF[0] = 0;
  App(CMD_BUF, 8192, &n, "mkdir -p ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp && cp ");
  App(CMD_BUF, 8192, &n, path);
  App(CMD_BUF, 8192, &n, " ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp/check.s >/dev/null 2>&1 && cc -c ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp/check.s -o ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp/check.o >/dev/null 2>&1");
  I64 st = System(CMD_BUF);
  if (st == 0) return 1;
  return 0;
}

// The complete classifier for one file.
//
// It respects its `path` parameter: the predecessor read a GLOBAL
// pathname buffer and classified whatever happened to be in it.
static I64 ClassifyFile(U8 *path, U8 *wd) {
  CLS_ARCH = ARCH_UNKNOWN;
  CLS_SEM = 0;
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return CLASS_NONE;
  if (size <= 0) return CLASS_INVALID;
  if (size >= 4) {
    I64 m = LE32(buf);
    if (m == 0xFEEDFACF) return ClassifyMachO(buf, size, 1);
    if (m == 0xFEEDFACE) return ClassifyMachO(buf, size, 0);
  }
  if (size >= 4) {
    if (buf[0] == 127 && buf[1] == 69 && buf[2] == 76 && buf[3] == 70) {
      return ClassifyELF(buf, size);
    }
  }
  if (size >= 8) {
    if (buf[0] == 33 && buf[1] == 60 && buf[2] == 97 && buf[3] == 114 &&
        buf[4] == 99 && buf[5] == 104 && buf[6] == 62 && buf[7] == 10) {
      CLS_ARCH = ARCH_UNKNOWN;
      CLS_SEM = 1;
      return CLASS_ARCHIVE;
    }
  }
  // Unknown binary data must NOT become "assembly" automatically.
  if (!IsTextBytes(buf, size)) return CLASS_INVALID;
  CLS_ARCH = ARCH_UNKNOWN;
  if (Assembles(path, wd) == 1) {
    CLS_SEM = 1;
    return CLASS_ASM;
  }
  CLS_SEM = 1;
  return CLASS_TEXT;
}

// Is `sym` present in `buf` as a DEFINED symbol record?
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / W5.
//
// The predecessor searched the `nm` output for the symbol name as a
// whole TOKEN, so `nm` line "                 U _main" -- an UNDEFINED
// REFERENCE -- satisfied a contract that requires a DEFINITION. A
// longer symbol containing the required name was rejected by the token
// boundary, but a reference was not, and the name could also occur in
// any other text the reader printed.
//
// The record is now parsed FIELD BY FIELD:
//
//   <address> <type> <name>      a defined record (type is not U/u)
//           U <name>             an undefined reference
//
// The name must occupy the WHOLE remainder of the line, so a longer
// name cannot match, and only a defined type letter satisfies the
// contract.
static I64 SymbolDefined(U8 *buf, I64 size, U8 *sym) {
  I64 sl = Len(sym);
  if (sl == 0) return 0;
  I64 i = 0;
  while (i < size) {
    I64 ls = i;
    while (i < size && buf[i] != 10) i = i + 1;
    I64 le = i;
    if (i < size) i = i + 1;

    I64 a = ls;
    while (a < le && buf[a] == 32) a = a + 1;
    I64 b = a;
    while (b < le && buf[b] != 32) b = b + 1;
    I64 t1 = b - a;

    I64 typech = 0;
    I64 p = b;
    if (t1 == 1) {
      // An undefined record has NO address column.
      typech = buf[a];
    } else if (t1 > 1) {
      while (p < le && buf[p] == 32) p = p + 1;
      if (p < le) { typech = buf[p]; p = p + 1; }
    }
    while (p < le && buf[p] == 32) p = p + 1;
    while (le > p && buf[le - 1] == 32) le = le - 1;
    I64 nl = le - p;
    if (typech != 0 && nl == sl) {
      I64 k = 0;
      I64 same = 1;
      while (k < sl) {
        if (buf[p + k] != sym[k]) { same = 0; k = sl; }
        else k = k + 1;
      }
      // 85 = 'U', 117 = 'u': an UNDEFINED reference is not a definition.
      if (same == 1 && typech != 85 && typech != 117) return 1;
    }
  }
  return 0;
}

// Which of the case's required symbols does this artifact carry?
//
// The symbol table is read with the platform's own `nm`; the runner does
// not reimplement a Mach-O symbol reader. Returns -1 when the reader
// could not be run at all, otherwise a bitmask over the case's symbols.
static I64 SymbolMask(U8 *path, U8 *wd, I64 c) {
  I64 ns = IVC[ExpBase(c) + EX_SYMCOUNT];
  if (ns == 0) return 0;
  I64 n = 0;
  CMD_BUF[0] = 0;
  App(CMD_BUF, 8192, &n, "mkdir -p ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp && nm ");
  App(CMD_BUF, 8192, &n, path);
  App(CMD_BUF, 8192, &n, " > ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/asmtmp/syms.txt 2>/dev/null");
  I64 st = System(CMD_BUF);
  if (st != 0) return -1;
  JoinPath(PATH_BUF, 2048, wd, "asmtmp/syms.txt");
  I64 size = 0;
  U8 *buf = FileRead(PATH_BUF, &size);
  if (buf == NULL) return -1;
  I64 mask = 0;
  I64 i = 0;
  I64 bit = 1;
  while (i < ns) {
    U8 *sym = ArenaAt(SYMOFF[c * MAXSYM + i]);
    if (SymbolDefined(buf, size, sym) == 1) mask = mask + bit;
    bit = bit * 2;
    i = i + 1;
  }
  return mask;
}

// The member roster and payload digest of a static archive.
//
// The archive is compared by its MEMBERS, not by its outer size: the
// member identities and their PAYLOADS must agree. The archive's own
// timestamp metadata is deliberately NOT part of the comparison, and it
// is reported separately by the evidence, never normalised into
// equivalence.
//
// The members are read from the ARCHIVE BYTES with the standard `ar`
// layout (60-byte header, name in bytes 0..15, size in bytes 48..57,
// payload 2-byte aligned), which is deterministic and does not depend on
// a second extraction step or on the filesystem's state.
static I64 ArchiveMembers(U8 *path, U8 *wd, I64 *memdig) {
  *memdig = -1;
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return -1;
  if (size < 68) return -1;
  if (!(buf[0] == 33 && buf[1] == 60 && buf[2] == 97 && buf[3] == 114 &&
        buf[4] == 99 && buf[5] == 104 && buf[6] == 62 && buf[7] == 10)) return -1;

  I64 count = 0;
  I64 w = 0;
  TMP_BUF[0] = 0;
  I64 off = 8;
  while (off + 60 <= size) {
    U8 *hdr = buf + off;
    // The name field, trimmed of trailing spaces and of the BSD '/'.
    U8 name[32];
    I64 nlen = 0;
    I64 k = 0;
    while (k < 16 && hdr[k] != 0) {
      if (k < 31) { name[nlen] = hdr[k]; nlen = nlen + 1; }
      k = k + 1;
    }
    while (nlen > 0 && (name[nlen - 1] == 32 || name[nlen - 1] == 47)) nlen = nlen - 1;
    name[nlen] = 0;

    // The size field, decimal, space padded.
    I64 msize = 0;
    k = 48;
    while (k < 58) {
      I64 c = hdr[k];
      if (c >= 48 && c <= 57) msize = msize * 10 + (c - 48);
      k = k + 1;
    }
    if (msize < 0) return -1;
    if (off + 60 + msize > size) return -1;
    I64 msize_raw = msize;

    U8 *payload = hdr + 60;
    // BSD `ar` stores a name that does not fit in the 16-byte field as
    // `#1/<n>`, with the real name in the first `n` payload bytes. The
    // SYMBOL TABLE member is stored that way, so this must be handled
    // before the index members can be recognised and skipped.
    if (hdr[0] == 35 && hdr[1] == 49 && hdr[2] == 47) {
      I64 extlen = 0;
      k = 3;
      while (k < 16) {
        I64 c = hdr[k];
        if (c >= 48 && c <= 57) extlen = extlen * 10 + (c - 48);
        k = k + 1;
      }
      if (extlen <= 0 || extlen > msize) return -1;
      nlen = 0;
      k = 0;
      while (k < extlen && k < 31) { name[nlen] = payload[k]; nlen = nlen + 1; k = k + 1; }
      name[nlen] = 0;
      payload = payload + extlen;
      msize = msize - extlen;
    }
    // `__.SYMDEF` and friends are an INDEX, not member payloads.
    I64 symdef = 0;
    if (name[0] == 95 && name[1] == 95 && name[2] == 46) symdef = 1;
    if (symdef == 0 && nlen > 0) {
      U8 md[17];
      Digest(payload, msize, md);
      if (w + 96 > 2000) return -1;
      k = 0;
      while (name[k] != 0 && w < 2000) { TMP_BUF[w] = name[k]; w = w + 1; k = k + 1; }
      TMP_BUF[w] = 32;
      w = w + 1;
      k = 0;
      while (k < 16 && w < 2000) { TMP_BUF[w] = md[k]; w = w + 1; k = k + 1; }
      TMP_BUF[w] = 10;
      w = w + 1;
      TMP_BUF[w] = 0;
      count = count + 1;
    }
    off = off + 60 + msize_raw;
    if ((msize_raw & 1) == 1) off = off + 1;
  }
  if (wd == NULL) return count;
  *memdig = DigestIntoArena(TMP_BUF, w);
  return count;
}

// ------------------------------------------------------------------
// THE OBSERVATION.
// ------------------------------------------------------------------

// ------------------------------------------------------------------
// THE FIXTURE IDENTITY.
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / W3.
//
// The predecessor excluded the fixtures from the artifact roster BY
// NAME and never established what the fixtures ORIGINALLY were. A
// fixture that the invocation modified, removed or replaced was
// therefore invisible: with `input.HC` tampered after the compiler had
// read it, the case still reported PASS.
//
// The fixture directory is fingerprinted ONCE at startup, before any
// invocation, and every observation must leave that identity intact.
//
//   FIXTURE_MODIFIED / FIXTURE_REMOVED / FIXTURE_REPLACED
//        => INVALID_OBSERVATION
//
// This is not a general filesystem auditor: it covers exactly the
// bounded fixture set the case table consumes.
// ------------------------------------------------------------------

#define MAXFIX 16

// name-offset, digest-offset pairs.
static I64 FIX[2 * MAXFIX];
static I64 FIXCOUNT;

// Fingerprint the fixture directory. Returns 1 when the identity was
// established, 0 when it could not be (which is itself a failure: an
// unestablished identity cannot detect a modification).
static I64 LoadFixtures(U8 *dir, U8 *workroot) {
  FIXCOUNT = 0;
  I64 n = 0;
  CMD_BUF[0] = 0;
  App(CMD_BUF, 8192, &n, "mkdir -p ");
  App(CMD_BUF, 8192, &n, workroot);
  App(CMD_BUF, 8192, &n, " && ls -1A ");
  App(CMD_BUF, 8192, &n, dir);
  App(CMD_BUF, 8192, &n, " > ");
  App(CMD_BUF, 8192, &n, workroot);
  App(CMD_BUF, 8192, &n, "/fix.listing");
  I64 st = System(CMD_BUF);
  if (st != 0) return 0;

  JoinPath(PATH_BUF, 2048, workroot, "fix.listing");
  I64 size = 0;
  U8 *buf = FileRead(PATH_BUF, &size);
  if (buf == NULL) return 0;

  I64 i = 0;
  I64 start = 0;
  while (i <= size) {
    I64 atend = 0;
    if (i == size) atend = 1;
    else if (buf[i] == 10) atend = 1;
    if (atend == 1) {
      buf[i] = 0;
      U8 *name = buf + start;
      if (name[0] != 0) {
        if (FIXCOUNT >= MAXFIX) return 0;
        JoinPath(TMP_BUF, 2048, dir, name);
        I64 fsz = 0;
        U8 *fb = FileRead(TMP_BUF, &fsz);
        if (fb == NULL) return 0;
        I64 noff = ArenaPut(name);
        if (noff < 0) return 0;
        I64 doff = DigestIntoArena(fb, fsz);
        if (doff < 0) return 0;
        FIX[FIXCOUNT * 2] = noff;
        FIX[FIXCOUNT * 2 + 1] = doff;
        FIXCOUNT = FIXCOUNT + 1;
      }
      start = i + 1;
    }
    i = i + 1;
  }
  return 1;
}

// Does the observation keep every fixture's ORIGINAL identity?
// A missing file is a removal; a different digest is a modification or
// a replacement. The contract distinguishes the three by the caller's
// evidence, not by a different predicate.
static I64 FixturesIntact(U8 *wd) {
  I64 i = 0;
  while (i < FIXCOUNT) {
    U8 *name = ArenaAt(FIX[i * 2]);
    JoinPath(TMP_BUF, 2048, wd, name);
    I64 size = 0;
    U8 *buf = FileRead(TMP_BUF, &size);
    if (buf == NULL) return 0;
    U8 md[17];
    Digest(buf, size, md);
    if (StrEq(md, ArenaAt(FIX[i * 2 + 1])) == 0) return 0;
    i = i + 1;
  }
  return 1;
}

// Refresh the per-case working directory: it starts EMPTY except for the
// fixtures, so a stale artifact from an earlier case or producer can
// never be observed as a fresh one.
//
// W3: the preparation RESULT is now propagated. The predecessor ignored
// the shell's status, so a failed copy left the case to fail later as an
// EXPECTATION_MISMATCH instead of as preparation failure.
static I64 PrepWork(U8 *wd, U8 *fixtures) {
  I64 n = 0;
  CMD_BUF[0] = 0;
  App(CMD_BUF, 8192, &n, "rm -rf ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, " && mkdir -p ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, " && cp ");
  App(CMD_BUF, 8192, &n, fixtures);
  App(CMD_BUF, 8192, &n, "/*.HC ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, "/");
  I64 st = System(CMD_BUF);
  if (st != 0) return 0;
  return 1;
}

// Read a status file produced by the shell. Returns -1 when it cannot be
// read.
static I64 ReadStatusFile(U8 *path) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return -1;
  I64 v = 0;
  I64 k = 0;
  while (k < size) {
    I64 ch = buf[k];
    if (ch < 48 || ch > 57) { k = size; }
    else { v = v * 10 + (ch - 48); k = k + 1; }
  }
  return v;
}

static I64 ReadStatus(U8 *wd) {
  JoinPath(PATH_BUF, 2048, wd, "case.status");
  return ReadStatusFile(PATH_BUF);
}

// Is this directory entry a RUNNER-OWNED or FIXTURE name? Neither is a
// generated artifact of the compiler invocation.
static I64 ExcludedName(U8 *name) {
  if (StrEq(name, "case.stdout")) return 1;
  if (StrEq(name, "case.stderr")) return 1;
  if (StrEq(name, "case.status")) return 1;
  if (StrEq(name, "case.listing")) return 1;
  if (StrEq(name, "case.rt")) return 1;
  if (StrEq(name, "case.enum")) return 1;
  if (StrEq(name, "asmtmp")) return 1;
  if (StrEq(name, "input.HC")) return 1;
  if (StrEq(name, "other.HC")) return 1;
  if (StrEq(name, "broken.HC")) return 1;
  if (StrEq(name, "runtime-other.HC")) return 1;
  return 0;
}

// Compare two interned paths, byte by byte.
static I64 PathCmp(I64 aoff, I64 boff) {
  U8 *a = ArenaAt(aoff);
  U8 *b = ArenaAt(boff);
  I64 i = 0;
  while (a[i] != 0 && b[i] != 0) {
    if (a[i] < b[i]) return -1;
    if (a[i] > b[i]) return 1;
    i = i + 1;
  }
  if (a[i] == 0 && b[i] == 0) return 0;
  if (a[i] == 0) return -1;
  return 1;
}

// Sort one case's EXPECTED roster by relative path.
//
// The observed rosters are sorted, so the expectation must be sorted by
// the same rule or the positional comparison would compare a dylib with
// an object. The table author therefore does NOT have to know the sort
// order, and a table row cannot drift from the observation by ordering.
static U0 SortExpectation(I64 c) {
  I64 n = IVC[ExpBase(c) + EX_ARTCOUNT];
  I64 i = 1;
  while (i < n) {
    I64 j = i;
    while (j > 0) {
      I64 a = ExpArtBase(c, j - 1);
      I64 b = ExpArtBase(c, j);
      if (PathCmp(IVA[a + EA_PATH], IVA[b + EA_PATH]) <= 0) j = 0;
      else {
        I64 k = 0;
        while (k < EA_STRIDE) {
          I64 t = IVA[a + k];
          IVA[a + k] = IVA[b + k];
          IVA[b + k] = t;
          k = k + 1;
        }
        j = j - 1;
      }
    }
    i = i + 1;
  }
}

// Sort one observation's artifacts by relative path, so the two
// producers are compared positionally and deterministically.
static U0 SortArtifacts(I64 p, I64 c, I64 count) {
  I64 i = 1;
  while (i < count) {
    I64 j = i;
    while (j > 0) {
      I64 a = ArtBase(p, c, j - 1);
      I64 b = ArtBase(p, c, j);
      if (PathCmp(IVA[a + OB_PATH], IVA[b + OB_PATH]) <= 0) j = 0;
      else {
        I64 k = 0;
        while (k < OB_STRIDE) {
          I64 t = IVA[a + k];
          IVA[a + k] = IVA[b + k];
          IVA[b + k] = t;
          k = k + 1;
        }
        j = j - 1;
      }
    }
    i = i + 1;
  }
}

// Classify, digest, symbol-check and, for an EXECUTABLE, RUN one
// discovered artifact. Everything the observation later asserts about
// this file is established HERE, from the file itself.
static U0 ObserveArtifact(I64 p, I64 c, I64 a, U8 *wd, U8 *name) {
  I64 ab = ArtBase(p, c, a);
  IVA[ab + OB_CLASS] = CLASS_INVALID;
  IVA[ab + OB_ARCH] = ARCH_UNKNOWN;
  IVA[ab + OB_DIG] = -1;
  IVA[ab + OB_SYMS] = 0;
  IVA[ab + OB_MEMBERS] = 0;
  IVA[ab + OB_MEMDIG] = -1;
  IVA[ab + OB_SEM] = 0;

  JoinPath(TMP_BUF, 2048, wd, name);
  I64 fsize = 0;
  U8 *fbuf = FileRead(TMP_BUF, &fsize);
  if (fbuf == NULL) return;

  I64 cls = ClassifyFile(TMP_BUF, wd);
  IVA[ab + OB_CLASS] = cls;
  IVA[ab + OB_ARCH] = CLS_ARCH;
  IVA[ab + OB_SEM] = CLS_SEM;
  IVA[ab + OB_DIG] = DigestIntoArena(fbuf, fsize);

  if (cls == CLASS_OBJECT || cls == CLASS_EXEC || cls == CLASS_DYLIB) {
    IVA[ab + OB_SYMS] = SymbolMask(TMP_BUF, wd, c);
  }
  if (cls == CLASS_ARCHIVE) {
    I64 md = -1;
    I64 mc = ArchiveMembers(TMP_BUF, wd, &md);
    IVA[ab + OB_MEMBERS] = mc;
    IVA[ab + OB_MEMDIG] = md;
  }
  // EXECUTION_RESULT is MEASURED, never inferred from the filetype: the
  // produced executable is actually RUN.
  if (cls == CLASS_EXEC) {
    I64 n = 0;
    CMD_BUF[0] = 0;
    App(CMD_BUF, 8192, &n, "\"");
    App(CMD_BUF, 8192, &n, TMP_BUF);
    App(CMD_BUF, 8192, &n, "\" >/dev/null 2>&1 ; echo $? > ");
    App(CMD_BUF, 8192, &n, wd);
    App(CMD_BUF, 8192, &n, "/case.rt");
    System(CMD_BUF);
    JoinPath(PATH_BUF, 2048, wd, "case.rt");
    IVC[ProdBase(p, c) + PC_RUNTIME] = ReadStatusFile(PATH_BUF);
  }
}

// Enumerate the generated artifacts of one observation.
//
// The roster is built from the DIRECTORY LISTING taken immediately after
// the compiler ran, minus the runner's own files and minus the input
// fixtures. Every entry is then classified from its BYTES.
static U0 Enumerate(I64 p, I64 c, U8 *wd) {
  I64 b = ProdBase(p, c);
  IVC[b + PC_ARTCOUNT] = 0;
  JoinPath(PATH_BUF, 2048, wd, "case.listing");
  I64 size = 0;
  U8 *buf = FileRead(PATH_BUF, &size);
  if (buf == NULL) {
    IVC[b + PC_VALID] = 0;
    return;
  }
  I64 count = 0;
  I64 i = 0;
  I64 start = 0;
  while (i <= size) {
    I64 atend = 0;
    if (i == size) atend = 1;
    else if (buf[i] == 10) atend = 1;
    if (atend == 1) {
      buf[i] = 0;
      U8 *name = buf + start;
      if (name[0] != 0) {
        if (ExcludedName(name) == 0) {
          if (count >= MAXART) {
            // More artifacts than the observation can hold is NOT a
            // silent truncation: the observation is invalid.
            IVC[b + PC_VALID] = 0;
          } else {
            I64 so = ArenaPut(name);
            IVA[ArtBase(p, c, count) + OB_PATH] = so;
            ObserveArtifact(p, c, count, wd, name);
            count = count + 1;
          }
        }
      }
      start = i + 1;
    }
    i = i + 1;
  }
  IVC[b + PC_ARTCOUNT] = count;
  SortArtifacts(p, c, count);
}

// Run one compiler over one case and record the COMPLETE observation.
//
// W3: `prep_ok` propagates the workspace-preparation RESULT. A failed
// preparation is not a case mismatch; it is an invalid observation and
// no compiler is invoked.
static U0 Observe(I64 p, I64 c, U8 *wd, U8 *compiler, U8 *argvline, I64 prep_ok) {
  I64 b = ProdBase(p, c);
  IVC[b + PC_VALID] = prep_ok;
  IVC[b + PC_RUNTIME] = -1;
  IVC[b + PC_OUTKIND] = OUTK_BAD;
  IVC[b + PC_OUTDIG] = -1;
  IVC[b + PC_ERRDIG] = -1;
  IVC[b + PC_OUTSIZE] = 0;
  IVC[b + PC_EXIT] = -1;
  IVC[b + PC_ARTCOUNT] = 0;
  if (prep_ok == 0) return;

  I64 n = 0;
  CMD_BUF[0] = 0;
  App(CMD_BUF, 8192, &n, "cd ");
  App(CMD_BUF, 8192, &n, wd);
  App(CMD_BUF, 8192, &n, " && ");
  App(CMD_BUF, 8192, &n, compiler);
  AppCh(CMD_BUF, 8192, &n, 32);
  App(CMD_BUF, 8192, &n, argvline);
  App(CMD_BUF, 8192, &n,
      " > case.stdout 2> case.stderr ; echo $? > case.status ; ls -1A > case.listing ; echo $? > case.enum");
  System(CMD_BUF);

  IVC[b + PC_EXIT] = ReadStatus(wd);

  // W3 -- the ENUMERATION must have succeeded. A failed directory read is
  // not evidence that no artifact exists.
  JoinPath(PATH_BUF, 2048, wd, "case.enum");
  if (ReadStatusFile(PATH_BUF) != 0) IVC[b + PC_VALID] = 0;

  // STDOUT: size, digest and KIND. An assembly artifact on stdout is
  // PROVEN to be assembly by assembling it, exactly like a file.
  JoinPath(PATH_BUF, 2048, wd, "case.stdout");
  I64 ssz = 0;
  U8 *sb = FileRead(PATH_BUF, &ssz);
  if (sb == NULL) {
    IVC[b + PC_VALID] = 0;
  } else {
    IVC[b + PC_OUTSIZE] = ssz;
    IVC[b + PC_OUTDIG] = DigestIntoArena(sb, ssz);
    if (ssz == 0) {
      IVC[b + PC_OUTKIND] = OUTK_NONE;
    } else if (IsTextBytes(sb, ssz) == 0) {
      IVC[b + PC_OUTKIND] = OUTK_BAD;
      IVC[b + PC_VALID] = 0;
    } else if (Assembles(PATH_BUF, wd) == 1) {
      IVC[b + PC_OUTKIND] = OUTK_ASM;
    } else {
      IVC[b + PC_OUTKIND] = OUTK_TEXT;
    }
  }

  // STDERR: digest only. Its CONTENT is compared between the producers
  // and its EXACT bytes are never normalised away.
  JoinPath(PATH_BUF, 2048, wd, "case.stderr");
  I64 esz = 0;
  U8 *eb = FileRead(PATH_BUF, &esz);
  if (eb == NULL) {
    IVC[b + PC_VALID] = 0;
  } else {
    IVC[b + PC_ERRDIG] = DigestIntoArena(eb, esz);
  }

  Enumerate(p, c, wd);

  // W3 -- the fixtures must keep their ORIGINAL identity. A modified,
  // removed or replaced fixture invalidates the observation instead of
  // passing as if nothing had changed.
  if (FixturesIntact(wd) == 0) IVC[b + PC_VALID] = 0;
}

// ------------------------------------------------------------------
// THE THREE PREDICATES.
// ------------------------------------------------------------------

// A. Is the observation WELL FORMED?
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / W2.
//
// The predecessor treated "the value was never produced" and "the
// producers agree" as independent questions, and `SameArena(-1,-1)`
// answers YES: two MISSING mandatory digests compared EQUAL. A digest
// slot is -1 exactly when its production failed (arena capacity
// exhausted), so a failed observation could satisfy equivalence.
//
// The invariant is now explicit and checked FIRST:
//
//   MISSING_MANDATORY_OBSERVATION => INVALID_OBSERVATION
//
// A VALID EMPTY STREAM is different: an empty stdout has a digest (of
// zero bytes), so it stays valid.
static I64 ValidObservation(I64 p, I64 c) {
  I64 b = ProdBase(p, c);
  if (IVC[b + PC_VALID] != 1) return 0;
  if (IVC[b + PC_EXIT] < 0) return 0;
  if (IVC[b + PC_OUTKIND] == OUTK_BAD) return 0;
  // The mandatory per-invocation observations must EXIST. A digest is
  // -1 only when its production failed, which includes arena capacity
  // exhaustion.
  if (IVC[b + PC_OUTDIG] < 0) return 0;
  if (IVC[b + PC_ERRDIG] < 0) return 0;
  I64 n = IVC[b + PC_ARTCOUNT];
  I64 a = 0;
  while (a < n) {
    I64 ab = ArtBase(p, c, a);
    I64 cls = IVA[ab + OB_CLASS];
    if (cls == CLASS_INVALID || cls == CLASS_NONE) return 0;
    // Every observed artifact must carry a CONTENT digest.
    if (IVA[ab + OB_DIG] < 0) return 0;
    if (cls == CLASS_OBJECT || cls == CLASS_EXEC ||
        cls == CLASS_DYLIB || cls == CLASS_BUNDLE) {
      if (IVA[ab + OB_ARCH] != EXPECTED_ARCH) return 0;
      if (IVA[ab + OB_SEM] != 1) return 0;
      // W5 -- a FAILED symbol extraction (nm could not be run, or its
      // output could not be read) is not a valid observation of an
      // artifact whose required-symbol contract applies.
      if (IVC[ExpBase(c) + EX_SYMCOUNT] > 0 && IVA[ab + OB_SYMS] < 0) return 0;
    }
    if (cls == CLASS_ASM) {
      if (IVA[ab + OB_SEM] != 1) return 0;
    }
    if (cls == CLASS_ARCHIVE) {
      if (IVA[ab + OB_MEMBERS] < 1) return 0;
      if (IVA[ab + OB_MEMDIG] < 0) return 0;
    }
    if (cls == CLASS_EXEC) {
      // An executable whose RUN was not observed is not a valid
      // observation of an executable.
      if (IVC[b + PC_RUNTIME] < 0) return 0;
    }
    a = a + 1;
  }
  return 1;
}

// The names of the classes, for the diagnostic ledger.
static U8 *ClassName(I64 cls) {
  if (cls == CLASS_OBJECT)  return "OBJECT";
  if (cls == CLASS_EXEC)    return "EXEC";
  if (cls == CLASS_ASM)     return "ASM";
  if (cls == CLASS_DYLIB)   return "DYLIB";
  if (cls == CLASS_ARCHIVE) return "ARCHIVE";
  if (cls == CLASS_BUNDLE)  return "BUNDLE";
  if (cls == CLASS_TEXT)    return "TEXT";
  if (cls == CLASS_INVALID) return "INVALID";
  return "NONE";
}

static U8 *OutKindName(I64 k) {
  if (k == OUTK_NONE) return "NONE";
  if (k == OUTK_TEXT) return "TEXT";
  if (k == OUTK_ASM)  return "ASM";
  return "BAD";
}

// Are two arena-referenced strings the same? A missing value (-1) equals
// only another missing value.
static I64 SameArena(I64 a, I64 b) {
  if (a < 0 && b < 0) return 1;
  if (a < 0 || b < 0) return 0;
  return StrEq(ArenaAt(a), ArenaAt(b));
}

// B. Does this producer MATCH the table's declared expectation?
//
// This is the predicate the predecessor never applied to a NONE
// expectation. It is applied UNCONDITIONALLY to every case.
static I64 MatchesExpectation(I64 p, I64 c) {
  I64 b = ProdBase(p, c);
  I64 e = ExpBase(c);
  if (IVC[b + PC_EXIT] != IVC[e + EX_EXIT]) return 0;
  if (IVC[b + PC_OUTKIND] != IVC[e + EX_OUTKIND]) return 0;
  if (IVC[e + EX_OUTNONEMPTY] == 1 && IVC[b + PC_OUTSIZE] <= 0) return 0;
  I64 n = IVC[e + EX_ARTCOUNT];
  if (IVC[b + PC_ARTCOUNT] != n) return 0;
  I64 ns = IVC[e + EX_SYMCOUNT];
  I64 allmask = 0;
  I64 bit = 1;
  I64 i = 0;
  while (i < ns) {
    allmask = allmask + bit;
    bit = bit * 2;
    i = i + 1;
  }
  I64 a = 0;
  while (a < n) {
    I64 ab = ArtBase(p, c, a);
    I64 eb = ExpArtBase(c, a);
    if (SameArena(IVA[ab + OB_PATH], IVA[eb + EA_PATH]) == 0) return 0;
    if (IVA[ab + OB_CLASS] != IVA[eb + EA_CLASS]) return 0;
    I64 cls = IVA[ab + OB_CLASS];
    if (cls == CLASS_OBJECT || cls == CLASS_EXEC || cls == CLASS_DYLIB) {
      if (ns > 0) {
        if (IVA[ab + OB_SYMS] != allmask) return 0;
      }
    }
    if (cls == CLASS_ASM) {
      if (IVA[ab + OB_SEM] != 1) return 0;
    }
    if (cls == CLASS_ARCHIVE) {
      if (IVA[ab + OB_MEMBERS] < 1) return 0;
    }
    a = a + 1;
  }
  if (IVC[e + EX_RUNTIME] >= 0) {
    if (IVC[b + PC_RUNTIME] != IVC[e + EX_RUNTIME]) return 0;
  }
  return 1;
}

// C. Do the two producers AGREE?
//
// The comparison is over the COMPLETE observation, so artifacts the
// predecessor never looked at are compared too.
static I64 Equivalent(I64 c) {
  I64 b0 = ProdBase(0, c);
  I64 b1 = ProdBase(1, c);
  if (IVC[b0 + PC_EXIT] != IVC[b1 + PC_EXIT]) return 0;
  if (IVC[b0 + PC_OUTKIND] != IVC[b1 + PC_OUTKIND]) return 0;
  if (IVC[b0 + PC_OUTSIZE] != IVC[b1 + PC_OUTSIZE]) return 0;
  if (IVC[b0 + PC_ARTCOUNT] != IVC[b1 + PC_ARTCOUNT]) return 0;
  if (IVC[b0 + PC_RUNTIME] != IVC[b1 + PC_RUNTIME]) return 0;
  if (SameArena(IVC[b0 + PC_OUTDIG], IVC[b1 + PC_OUTDIG]) == 0) return 0;
  if (SameArena(IVC[b0 + PC_ERRDIG], IVC[b1 + PC_ERRDIG]) == 0) return 0;
  I64 n = IVC[b0 + PC_ARTCOUNT];
  I64 a = 0;
  while (a < n) {
    I64 x = ArtBase(0, c, a);
    I64 y = ArtBase(1, c, a);
    if (SameArena(IVA[x + OB_PATH], IVA[y + OB_PATH]) == 0) return 0;
    if (IVA[x + OB_CLASS] != IVA[y + OB_CLASS]) return 0;
    if (IVA[x + OB_ARCH] != IVA[y + OB_ARCH]) return 0;
    // W4 -- ARCHIVE EQUIVALENCE POLICY.
    //
    // A static archive's RAW digest embeds the `ar` member TIMESTAMPS, so
    // two archives whose member payloads are byte-identical can still
    // differ in their outer bytes whenever the two producers run in
    // different seconds. Requiring raw archive equality therefore makes
    // the differential NONDETERMINISTIC and contradicts the declared
    // timestamp-exclusion policy.
    //
    // The raw archive digest stays OBSERVABLE (OB_DIG is still recorded
    // and dumped), but SEMANTIC equivalence for an archive is decided by
    // its canonical member identity: the member COUNT, the ORDERED member
    // roster and each member's PAYLOAD digest, which are compared below
    // and carry no timestamp. Non-archive artifacts keep byte equality.
    if (IVA[x + OB_CLASS] != CLASS_ARCHIVE) {
      if (SameArena(IVA[x + OB_DIG], IVA[y + OB_DIG]) == 0) return 0;
    }
    if (IVA[x + OB_SYMS] != IVA[y + OB_SYMS]) return 0;
    if (IVA[x + OB_MEMBERS] != IVA[y + OB_MEMBERS]) return 0;
    if (SameArena(IVA[x + OB_MEMDIG], IVA[y + OB_MEMDIG]) == 0) return 0;
    if (IVA[x + OB_SEM] != IVA[y + OB_SEM]) return 0;
    a = a + 1;
  }
  return 1;
}

// The single reason a case did not pass, in the ledger's vocabulary.
static U8 *CaseReason(I64 v0, I64 v1, I64 e0, I64 e1, I64 eq) {
  if (v0 == 0 || v1 == 0) return "INVALID_OBSERVATION";
  if (e0 == 0 || e1 == 0) return "EXPECTATION_MISMATCH";
  if (eq == 0) return "PRODUCERS_DISAGREE";
  return "OK";
}

// Print the observed roster of one producer, for the failure ledger.
static U0 DumpRoster(U8 *tag, I64 p, I64 c) {
  I64 b = ProdBase(p, c);
  I64 n = IVC[b + PC_ARTCOUNT];
  "%s ROLL EXIT=%d OUT=%s(%d) ART=%d RUNTIME=%d\n",
    tag,
    IVC[b + PC_EXIT],
    OutKindName(IVC[b + PC_OUTKIND]),
    IVC[b + PC_OUTSIZE],
    n,
    IVC[b + PC_RUNTIME];
  I64 a = 0;
  while (a < n) {
    I64 ab = ArtBase(p, c, a);
    "  %s ART %s CLASS=%s ARCH=%d SEM=%d SYMS=%d MEMBERS=%d DIG=%s\n",
      tag,
      ArenaAt(IVA[ab + OB_PATH]),
      ClassName(IVA[ab + OB_CLASS]),
      IVA[ab + OB_ARCH],
      IVA[ab + OB_SEM],
      IVA[ab + OB_SYMS],
      IVA[ab + OB_MEMBERS],
      ArenaAt(IVA[ab + OB_DIG]);
    a = a + 1;
  }
}

// The entry point.
//
//   <cases.tsv> <g0-hcc> <g1-hcc> <workdir> <fixture-dir>
I32 Main(I32 argc, U8 **argv) {
  if (argc < 6) {
    "REASON_DETAIL=usage: <cases.tsv> <g0-hcc> <g1-hcc> <workdir> <fixture-dir>\n";
    return 2;
  }

  I64 n = LoadCases(argv[1]);
  if (n < 0) {
    // FAIL CLOSED. A table that cannot be consumed exactly once is not a
    // reason to run a subset.
    "CASE_TABLE_ERROR=%d\n", n;
    "REASON_DETAIL=the case table was rejected\n";
    return 2;
  }
  if (n == 0) {
    "CASE_TABLE_ERROR=empty\n";
    return 2;
  }

  U8 g0dir[1024];
  U8 g1dir[1024];
  JoinPath(g0dir, 1024, argv[4], "g0");
  JoinPath(g1dir, 1024, argv[4], "g1");

  // W3 -- establish the ORIGINAL fixture identity before any invocation.
  // An unestablished identity is a hard error: without it a fixture
  // modification cannot be detected, so the run would not qualify
  // anything.
  if (LoadFixtures(argv[5], argv[4]) == 0) {
    "CASE_TABLE_ERROR=fixture-identity\n";
    "REASON_DETAIL=the fixture identity could not be established\n";
    return 2;
  }

  // The expected rosters are sorted once, by the same rule the observed
  // rosters are sorted by.
  I64 s = 0;
  while (s < CASECOUNT) {
    SortExpectation(s);
    s = s + 1;
  }

  failures = 0;
  g0_expect_failures = 0;
  g1_expect_failures = 0;
  invalid_observations = 0;
  disagreements = 0;
  executed = 0;

  I64 c = 0;
  while (c < CASECOUNT) {
    U8 *arg = ArenaAt(ARGOFF[c]);
    U8 *id = ArenaAt(IVC[ExpBase(c) + EX_PRESENT]);

    I64 prep0 = PrepWork(g0dir, argv[5]);
    Observe(0, c, g0dir, argv[2], arg, prep0);
    I64 prep1 = PrepWork(g1dir, argv[5]);
    Observe(1, c, g1dir, argv[3], arg, prep1);

    I64 v0 = ValidObservation(0, c);
    I64 v1 = ValidObservation(1, c);
    I64 e0 = MatchesExpectation(0, c);
    I64 e1 = MatchesExpectation(1, c);
    I64 eq = Equivalent(c);

    executed = executed + 1;
    if (v0 == 0 || v1 == 0) invalid_observations = invalid_observations + 1;
    if (e0 == 0) g0_expect_failures = g0_expect_failures + 1;
    if (e1 == 0) g1_expect_failures = g1_expect_failures + 1;
    if (eq == 0) disagreements = disagreements + 1;

    I64 pass = 1;
    if (v0 == 0 || v1 == 0) pass = 0;
    if (e0 == 0 || e1 == 0) pass = 0;
    if (eq == 0) pass = 0;
    if (pass == 0) failures = failures + 1;

    if (pass == 1) {
      "%s VALID=%d/%d EXPECT=%d/%d EQUIV=%d RESULT=PASS\n",
        id, v0, v1, e0, e1, eq;
    } else {
      "%s VALID=%d/%d EXPECT=%d/%d EQUIV=%d RESULT=FAIL REASON=%s\n",
        id, v0, v1, e0, e1, eq, CaseReason(v0, v1, e0, e1, eq);
      DumpRoster("G0", 0, c);
      DumpRoster("G1", 1, c);
    }
    c = c + 1;
  }

  "CASES=%d\n", CASECOUNT;
  "CASES_EXECUTED=%d\n", executed;
  "INVALID_OBSERVATIONS=%d\n", invalid_observations;
  "G0_EXPECTATION_FAILURES=%d\n", g0_expect_failures;
  "G1_EXPECTATION_FAILURES=%d\n", g1_expect_failures;
  "EXPECTED_BEHAVIOR_FAILURES=%d\n", g0_expect_failures + g1_expect_failures;
  "G0_G1_DISAGREEMENTS=%d\n", disagreements;
  if (failures > 0) {
    "FAILED_CASES=%d\n", failures;
    "DIFFERENTIAL=FAIL\n";
    return 1;
  }
  "DIFFERENTIAL=PASS\n";
  return 0;
}
