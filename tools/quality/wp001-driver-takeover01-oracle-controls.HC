// tools/quality/wp001-driver-takeover01-oracle-controls.HC
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION02.
//
// THE CONTROLLED COMPILER STAND-IN AND THE NEGATIVE-CONTROL SUITE.
//
// WHY THIS FILE EXISTS
//
// The G0/G1 differential runner is being corrected because it produced
// FALSE GREEN evidence. A witness against it therefore cannot be the
// real compilers alone: the real compilers happen to be consistent, so
// their agreement does not exercise the oracle's REJECTION paths.
//
// This tool supplies two complementary witnesses:
//
//   standin  a DETERMINISTIC COMPILER STAND-IN. It receives the same
//            argv the real compiler would receive and materializes one
//            specific, KNOWN artifact combination (an unexpected
//            object, a bundle under a dylib name, a truncated ELF, a
//            file literally named `-`, ...). It is NOT a substitute for
//            production compiler validation: it produces artifacts with
//            the REAL compiler wherever a real artifact is the point,
//            and it only decides WHICH combination appears.
//
//   suite    the bounded negative-control suite NC01..NC16. It drives
//            the CORRECTED runner over a pristine / adverse / restored
//            sequence and requires PASS / FAIL-for-the-intended-reason /
//            PASS respectively.
//
// THE STAND-IN NEVER EMITS A VERDICT. It creates files and exits. The
// verdict is the runner's, which is exactly what a witness of the
// runner must measure.
//
// G0 VERSUS G1. The runner executes the SAME argv line in two DISTINCT
// working directories (<work>/g0 and <work>/g1). The stand-in
// therefore derives its variant from ITS OWN CWD: a cwd ending in "/g1"
// is the second producer. That makes the two producers differ WITHOUT
// any runner cooperation, which is what a differential witness needs.
//
// F-POLYC-TOOLS: PolyC source. No Python, no shell script, no
// dependency. The stand-in drives `System`, which the runtime already
// provides, and it authors every artifact either with the REAL
// compiler or with `cc`, which the existing toolchain already
// requires.

#include "../../src/holyc-lib/memory_defs.HH"
#include "../../src/holyc-lib/io_defs.HH"

// The stand-in is small on purpose. It declares THREE file-scope
// arrays and no function-local static array: the measurement recorded
// in wp001-driver-takeover01-diff.HC is that this compiler fails to
// emit a label for a static array once a file declares enough of them,
// and the tool then fails to link with "Undefined symbols: .L31".
#define CTL_CMD_CAP  8192
#define CTL_PATH_CAP 1024

static U8 CTL_CMD[CTL_CMD_CAP];
static U8 CTL_PATH[CTL_PATH_CAP];
static U8 CTL_AUX[CTL_PATH_CAP];

// Are two byte strings equal?
static I64 CtlEq(U8 *a, U8 *b) {
  I64 i = 0;
  while (a[i] != 0 && b[i] != 0) {
    if (a[i] != b[i]) return 0;
    i = i + 1;
  }
  if (a[i] != 0) return 0;
  if (b[i] != 0) return 0;
  return 1;
}

// The number of bytes before the terminator.
static I64 CtlLen(U8 *s) {
  I64 n = 0;
  while (s[n] != 0) n = n + 1;
  return n;
}

// Copy `src` into `dst`, truncating at `max-1` bytes.
static U0 CtlCpy(U8 *dst, I64 max, U8 *src) {
  I64 i = 0;
  while (i < max - 1 && src[i] != 0) {
    dst[i] = src[i];
    i = i + 1;
  }
  dst[i] = 0;
}

// Append `s` to the command buffer at `*n`.
static U0 CtlApp(I64 *n, U8 *s) {
  I64 i = 0;
  while (s[i] != 0 && *n < CTL_CMD_CAP - 1) {
    CTL_CMD[*n] = s[i];
    *n = *n + 1;
    i = i + 1;
  }
  CTL_CMD[*n] = 0;
}

// Run a command assembled from up to four parts, and return its exit
// status.
static I64 CtlRun4(U8 *a, U8 *b, U8 *c, U8 *d) {
  I64 n = 0;
  CTL_CMD[0] = 0;
  CtlApp(&n, a);
  CtlApp(&n, b);
  CtlApp(&n, c);
  CtlApp(&n, d);
  return System(CTL_CMD);
}

// Run one already-formed command.
static I64 CtlRun(U8 *command) {
  return System(command);
}

// Write exactly `size` bytes to `path`. Returns 0 on success, 1 on a
// failed write.
static I64 CtlWrite(U8 *path, U8 *buf, I64 size) {
  if (!FileWrite(path, buf, size, O_CREAT | O_RDWR | O_TRUNC)) return 1;
  return 0;
}

// Does `s` end with `suffix`?
static I64 CtlEndsWith(U8 *s, U8 *suffix) {
  I64 sl = CtlLen(s);
  I64 xl = CtlLen(suffix);
  if (xl > sl) return 0;
  I64 i = 0;
  while (i < xl) {
    if (s[sl - xl + i] != suffix[i]) return 0;
    i = i + 1;
  }
  return 1;
}

// Append one byte to a file, creating it when it does not exist.
//
// It is used to make the SECOND producer's companion object differ
// from the first producer's by exactly one byte, which is the W3
// witness: the observed artifact is byte-identical, the COMPANION is
// not.
static I64 CtlAppendByte(U8 *path, U8 ch) {
  I64 size = 0;
  U8 *cur = FileRead(path, &size);
  I64 base = 0;
  if (cur != NULL) {
    I64 i = 0;
    while (i < size && i < CTL_PATH_CAP - 2) {
      CTL_AUX[i] = cur[i];
      i = i + 1;
    }
    base = i;
  }
  CTL_AUX[base] = ch;
  return CtlWrite(path, CTL_AUX, base + 1);
}

// ------------------------------------------------------------------
// THE NEGATIVE-CONTROL SUITE.
//
// Every control is a PRISTINE / ADVERSE / RESTORED triple driven through
// the CORRECTED DIFFERENTIAL RUNNER itself. The suite never re-implements
// a validation: it writes a case table, runs the runner, and reads the
// runner's own verdict.
//
// SENSITIVITY is the property being measured. If the production
// assertion the control targets were REMOVED from the runner, the
// ADVERSE phase would stop failing and the control would report
// SENSITIVE=NO.
// ------------------------------------------------------------------

// Build `dir` + "/" + `name`.
static U0 CtlJoin(U8 *dst, I64 max, U8 *dir, U8 *name) {
  I64 w = 0;
  dst[0] = 0;
  while (dir[w] != 0 && w < max - 1) { dst[w] = dir[w]; w = w + 1; }
  if (w > 0 && dst[w - 1] != 47 && w < max - 1) { dst[w] = 47; w = w + 1; }
  I64 i = 0;
  while (name[i] != 0 && w < max - 1) { dst[w] = name[i]; w = w + 1; i = i + 1; }
  dst[w] = 0;
}

// Append text to a bounded buffer.
static U0 CtlPut(U8 *buf, I64 max, I64 *w, U8 *s) {
  I64 i = 0;
  while (s[i] != 0 && *w < max - 1) {
    buf[*w] = s[i];
    *w = *w + 1;
    i = i + 1;
  }
  buf[*w] = 0;
}

// Does the file's text CONTAIN the needle?
static I64 CtlFileHas(U8 *path, U8 *needle) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return 0;
  I64 nl = CtlLen(needle);
  I64 i = 0;
  while (i + nl <= size) {
    I64 j = 0;
    I64 same = 1;
    while (j < nl) {
      if (buf[i + j] != needle[j]) { same = 0; j = nl; }
      else j = j + 1;
    }
    if (same == 1) return 1;
    i = i + 1;
  }
  return 0;
}

// ------------------------------------------------------------------
// W7 -- REASON-SENSITIVE ADJUDICATION.
//
// ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / W7.
//
// `CtlFileHas` is a SUBSTRING search, so it accepted an unrelated
// failure whenever the marker text happened to occur anywhere in the
// log -- including inside the case ID. That was measured: a case named
// `LURE_PRODUCERS_DISAGREE` whose real reason was EXPECTATION_MISMATCH
// made the log contain "PRODUCERS_DISAGREE" once and
// "REASON=PRODUCERS_DISAGREE" zero times.
//
// The suite now reads the runner's own record structure:
//
//   <line> ... RESULT=PASS          a passing case
//   <line> ... REASON=<token>       a failing case, EXACT reason token
//   CASE_TABLE_ERROR=<n>            the table was rejected
//   REASON_DETAIL=<text>            why
//
// A marker that is not in the REASON FIELD does not qualify the control.
// ------------------------------------------------------------------

// Does a case line end in RESULT=PASS?
static I64 CtlHasPass(U8 *path) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return 0;
  I64 i = 0;
  I64 start = 0;
  while (i <= size) {
    I64 atend = 0;
    if (i == size) atend = 1;
    else if (buf[i] == 10) atend = 1;
    if (atend == 1) {
      buf[i] = 0;
      U8 *line = buf + start;
      if (CtlEndsWith(line, " RESULT=PASS") == 1) return 1;
      start = i + 1;
    }
    i = i + 1;
  }
  return 0;
}

// Does a case line carry the EXACT reason token?
static I64 CtlReasonExact(U8 *path, U8 *reason) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return 0;
  I64 rl = CtlLen(reason);
  I64 i = 0;
  I64 start = 0;
  while (i <= size) {
    I64 atend = 0;
    if (i == size) atend = 1;
    else if (buf[i] == 10) atend = 1;
    if (atend == 1) {
      buf[i] = 0;
      U8 *line = buf + start;
      I64 ln = CtlLen(line);
      I64 k = ln - rl;
      if (k >= 8) {
        I64 j = 0;
        I64 same = 1;
        while (j < rl) {
          if (line[k + j] != reason[j]) { same = 0; j = rl; }
          else j = j + 1;
        }
        if (same == 1) {
          I64 p8 = k - 8;
          if (line[p8 + 0] == 32 && line[p8 + 1] == 82 &&
              line[p8 + 2] == 69 && line[p8 + 3] == 65 &&
              line[p8 + 4] == 83 && line[p8 + 5] == 79 &&
              line[p8 + 6] == 78 && line[p8 + 7] == 61) return 1;
        }
      }
      start = i + 1;
    }
    i = i + 1;
  }
  return 0;
}

// Does the string contain the needle?
static I64 CtlHasSub(U8 *s, U8 *needle) {
  I64 sl = CtlLen(s);
  I64 nl = CtlLen(needle);
  if (nl == 0) return 1;
  I64 i = 0;
  while (i + nl <= sl) {
    I64 j = 0;
    I64 same = 1;
    while (j < nl) {
      if (s[i + j] != needle[j]) { same = 0; j = nl; }
      else j = j + 1;
    }
    if (same == 1) return 1;
    i = i + 1;
  }
  return 0;
}

// Was the table REJECTED, and does the detail line name the marker?
static I64 CtlTableRejected(U8 *path, U8 *needle) {
  I64 size = 0;
  U8 *buf = FileRead(path, &size);
  if (buf == NULL) return 0;
  I64 table_error = 0;
  I64 detail = 0;
  I64 i = 0;
  I64 start = 0;
  while (i <= size) {
    I64 atend = 0;
    if (i == size) atend = 1;
    else if (buf[i] == 10) atend = 1;
    if (atend == 1) {
      buf[i] = 0;
      U8 *line = buf + start;
      if (CtlHasSub(line, "CASE_TABLE_ERROR=") == 1) {
        if (line[0] == 67) table_error = 1;
      }
      if (line[0] == 82 && CtlHasSub(line, "REASON_DETAIL=") == 1) {
        if (CtlHasSub(line, needle) == 1) detail = 1;
      }
      start = i + 1;
    }
    i = i + 1;
  }
  if (table_error == 1 && detail == 1) return 1;
  return 0;
}

// Write one eight-field expectation row.
static I64 CtlWriteRow(U8 *path, U8 *id, U8 *scenario,
                       U8 *outkind, U8 *nonempty,
                       U8 *roster, U8 *syms, U8 *runtime) {
  I64 w = 0;
  CTL_AUX[0] = 0;
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, id);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, scenario);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, " input.HC\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "0");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, outkind);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, nonempty);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, roster);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, syms);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\t");
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, runtime);
  CtlPut(CTL_AUX, CTL_PATH_CAP, &w, "\n");
  return CtlWrite(path, CTL_AUX, w);
}

// Run the corrected differential runner and return its exit status.
static I64 CtlRunRunner(U8 *runner, U8 *tab, U8 *g0, U8 *g1,
                        U8 *wd, U8 *fixtures, U8 *outpath) {
  I64 n = 0;
  CTL_CMD[0] = 0;
  CtlApp(&n, runner);
  CtlApp(&n, " ");
  CtlApp(&n, tab);
  CtlApp(&n, " ");
  CtlApp(&n, g0);
  CtlApp(&n, " ");
  CtlApp(&n, g1);
  CtlApp(&n, " ");
  CtlApp(&n, wd);
  CtlApp(&n, " ");
  CtlApp(&n, fixtures);
  CtlApp(&n, " > ");
  CtlApp(&n, outpath);
  CtlApp(&n, " 2>&1");
  return System(CTL_CMD);
}

static U0 MkDir(U8 *path) {
  I64 n = 0;
  CTL_CMD[0] = 0;
  CtlApp(&n, "mkdir -p ");
  CtlApp(&n, path);
  System(CTL_CMD);
}

// ONE table-driven control: PRISTINE / ADVERSE / RESTORED.
//
// The pristine and adverse phases differ ONLY in the DECLARED
// EXPECTATION (and, where the control is about a different artifact
// mutation, in the scenario that produces it). The control therefore
// measures exactly the assertion the expectation encodes: if that
// assertion were removed from the runner, the ADVERSE phase would stop
// failing and the control would report SENSITIVE=FAIL.
static I64 CtlControl(U8 *name,
                      U8 *scGood, U8 *scBad,
                      U8 *goodOut, U8 *goodNon, U8 *goodRos, U8 *goodSym, U8 *goodRt,
                      U8 *badOut, U8 *badNon, U8 *badRos, U8 *badSym, U8 *badRt,
                      U8 *marker,
                      U8 *runner, U8 *g0, U8 *g1, U8 *work, U8 *fixtures) {
  U8 dir[512];
  U8 wd[512];
  U8 tabP[512];
  U8 tabA[512];
  U8 outP[512];
  U8 outA[512];
  U8 outR[512];

  CtlJoin(dir, 512, work, name);
  MkDir(dir);
  CtlJoin(wd, 512, dir, "w");
  MkDir(wd);
  CtlJoin(tabP, 512, dir, "pristine.tsv");
  CtlJoin(tabA, 512, dir, "adverse.tsv");
  CtlJoin(outP, 512, dir, "pristine.log");
  CtlJoin(outA, 512, dir, "adverse.log");
  CtlJoin(outR, 512, dir, "restored.log");

  // PRISTINE: the declared contract is the one the artifact satisfies.
  CtlWriteRow(tabP, name, scGood, goodOut, goodNon, goodRos, goodSym, goodRt);
  I64 st1 = CtlRunRunner(runner, tabP, g0, g1, wd, fixtures, outP);

  // ADVERSE: a contract the produced artifact contradicts.
  CtlWriteRow(tabA, name, scBad, badOut, badNon, badRos, badSym, badRt);
  I64 st2 = CtlRunRunner(runner, tabA, g0, g1, wd, fixtures, outA);

  // RESTORED: the pristine contract again.
  I64 st3 = CtlRunRunner(runner, tabP, g0, g1, wd, fixtures, outR);

  I64 p_ok = 0;
  if (st1 == 0 && CtlHasPass(outP) == 1) p_ok = 1;
  // W7 -- the adverse phase must fail FOR THE INTENDED REASON: the
  // marker has to be the case's own REASON field, not any text in the log.
  I64 a_ok = 0;
  if (st2 != 0 && CtlReasonExact(outA, marker) == 1) a_ok = 1;
  I64 r_ok = 0;
  if (st3 == 0 && CtlHasPass(outR) == 1) r_ok = 1;

  U8 pn[8];
  U8 an[8];
  U8 rn[8];
  CtlCpy(pn, 8, "NO");
  CtlCpy(an, 8, "NO");
  CtlCpy(rn, 8, "NO");
  if (p_ok == 1) CtlCpy(pn, 8, "PASS");
  if (a_ok == 1) CtlCpy(an, 8, "PASS");
  if (r_ok == 1) CtlCpy(rn, 8, "PASS");

  I64 sens = 0;
  if (p_ok == 1 && a_ok == 1 && r_ok == 1) sens = 1;

  if (sens == 1) {
    "%s PRISTINE=%s ADVERSE_REJECTED=%s RESTORED=%s SENSITIVE=PASS MARKER=%s\n",
      name, pn, an, rn, marker;
    return 1;
  }
  "%s PRISTINE=%s ADVERSE_REJECTED=%s RESTORED=%s SENSITIVE=FAIL MARKER=%s\n",
    name, pn, an, rn, marker;
  return 0;
}

// A control whose ADVERSE phase is a MALFORMED TABLE rather than a
// contradicting artifact: the case-table parser must fail closed.
static I64 CtlMalformed(U8 *name, U8 *badText, U8 *marker,
                        U8 *runner, U8 *g0, U8 *g1, U8 *work, U8 *fixtures) {
  U8 dir[512];
  U8 wd[512];
  U8 tabP[512];
  U8 tabA[512];
  U8 outP[512];
  U8 outA[512];
  U8 outR[512];

  CtlJoin(dir, 512, work, name);
  MkDir(dir);
  CtlJoin(wd, 512, dir, "w");
  MkDir(wd);
  CtlJoin(tabP, 512, dir, "pristine.tsv");
  CtlJoin(tabA, 512, dir, "adverse.tsv");
  CtlJoin(outP, 512, dir, "pristine.log");
  CtlJoin(outA, 512, dir, "adverse.log");
  CtlJoin(outR, 512, dir, "restored.log");

  CtlWriteRow(tabP, name, "unexpected-object", "NONE", "NO",
              "case.out.o:OBJECT", "_main", "NONE");
  I64 st1 = CtlRunRunner(runner, tabP, g0, g1, wd, fixtures, outP);

  CtlWrite(tabA, badText, CtlLen(badText));
  I64 st2 = CtlRunRunner(runner, tabA, g0, g1, wd, fixtures, outA);

  I64 st3 = CtlRunRunner(runner, tabP, g0, g1, wd, fixtures, outR);

  I64 p_ok = 0;
  if (st1 == 0 && CtlHasPass(outP) == 1) p_ok = 1;
  // W7 -- a malformed table must be rejected AS A TABLE, and the detail
  // line must name the intended cause.
  I64 a_ok = 0;
  if (st2 != 0 && CtlTableRejected(outA, marker) == 1) a_ok = 1;
  I64 r_ok = 0;
  if (st3 == 0 && CtlHasPass(outR) == 1) r_ok = 1;

  U8 pn[8];
  U8 an[8];
  U8 rn[8];
  CtlCpy(pn, 8, "NO");
  CtlCpy(an, 8, "NO");
  CtlCpy(rn, 8, "NO");
  if (p_ok == 1) CtlCpy(pn, 8, "PASS");
  if (a_ok == 1) CtlCpy(an, 8, "PASS");
  if (r_ok == 1) CtlCpy(rn, 8, "PASS");

  if (p_ok == 1 && a_ok == 1 && r_ok == 1) {
    "%s PRISTINE=%s ADVERSE_REJECTED=%s RESTORED=%s SENSITIVE=PASS MARKER=%s\n",
      name, pn, an, rn, marker;
    return 1;
  }
  "%s PRISTINE=%s ADVERSE_REJECTED=%s RESTORED=%s SENSITIVE=FAIL MARKER=%s\n",
    name, pn, an, rn, marker;
  return 0;
}

// The controlled stand-in.
//
// `scenario` names the artifact combination to materialize. The argv
// that follows is IGNORED: the stand-in deliberately does not interpret
// compiler options, so that a witness cannot silently depend on option
// parsing that the real compiler performs differently.
static I32 CtlStandin(U8 *scenario) {
  U8 *hcc = getenv("WP001_CONTROL_HCC");
  U8 *prefix = getenv("WP001_CONTROL_PREFIX");

  // The variant is derived from the stand-in's OWN working directory.
  // The runner executes the two producers in <work>/g0 and <work>/g1.
  I64 g1 = 0;
  U8 *cwd = Pwd(CTL_PATH, CTL_PATH_CAP);
  if (cwd != NULL) {
    if (CtlEndsWith(CTL_PATH, "/g1")) g1 = 1;
  }

  if (hcc == NULL || prefix == NULL) {
    "REASON_DETAIL=standin: WP001_CONTROL_HCC and WP001_CONTROL_PREFIX must be set\n";
    return 2;
  }

  // W1 -- an artifact where the case expects NONE. The object is a REAL
  // compiler object; only its PRESENCE contradicts the expectation.
  if (CtlEq(scenario, "unexpected-object")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
  }

  // W2 -- a Mach-O MH_BUNDLE (filetype 8) written under the name the
  // dylib route uses. A correct oracle must NOT accept it as MH_DYLIB.
  if (CtlEq(scenario, "bundle-as-dylib")) {
    return CtlRun4(hcc, " --install-dir=", prefix,
      " -c input.HC -o ctl.o && cc -bundle -o libcase.out.dylib ctl.o && rm -f ctl.o");
  }

  // W3 -- the real dynamic-library route, whose OBSERVED artifact is
  // identical in both producers while the COMPANION object differs by
  // one byte. An oracle that counts only one file cannot see this.
  if (CtlEq(scenario, "second-changed")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    if (g1 == 1) return CtlAppendByte("input.o", 88);
    return 0;
  }

  // W4a -- a CLASS-VALID object for the WRONG architecture. `cc` is the
  // host C compiler the repository already builds with; `-arch x86_64`
  // makes it emit an x86_64 Mach-O object on this arm64 host.
  if (CtlEq(scenario, "wrong-arch")) {
    return CtlRun("cc -arch x86_64 -x c -c /dev/null -o case.out.o");
  }

  // W4b -- a CLASS-VALID object that lacks the required symbol. The
  // fixture other.HC defines Other(), not Main().
  if (CtlEq(scenario, "missing-symbol")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " -c other.HC -o case.out.o");
  }

  // W4c -- an EXECUTABLE whose RUNTIME RESULT is not the frozen one.
  // The primary fixture returns 7; this scenario compiles the
  // runtime-other fixture, whose Main returns 3, so the produced
  // executable is a CLASS-VALID arm64 executable that returns a
  // DIFFERENT value.
  if (CtlEq(scenario, "bad-runtime")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " runtime-other.HC -o case.out.o");
  }

  // W5 -- a 17-byte file whose first four bytes are the ELF magic and
  // whose byte 16 is 1 (ET_REL). Reading `e_type` needs EIGHTEEN bytes
  // for a little-endian ELF; the entry classifier reads byte 17
  // anyway. The file is written with FileWrite so that NO shell escape
  // sequence can silently change its length.
  if (CtlEq(scenario, "truncated-elf")) {
    I64 i = 0;
    while (i < 17) { CTL_AUX[i] = 0; i = i + 1; }
    CTL_AUX[0] = 127;
    CTL_AUX[1] = 69;
    CTL_AUX[2] = 76;
    CTL_AUX[3] = 70;
    CTL_AUX[16] = 1;
    return CtlWrite("case.out.o", CTL_AUX, 17);
  }

  // W6 -- the REAL dash-named output. `-o -` makes the compiler write a
  // file literally named `-`; the file is genuine assembly produced by
  // the genuine compiler.
  if (CtlEq(scenario, "dash-file")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " -S input.HC -o -");
  }

  // W6b -- the same invocation, but the dash-named file is CORRUPTED
  // after the compiler succeeds. A correct oracle must reject it.
  if (CtlEq(scenario, "dash-file-corrupt")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -S input.HC -o -");
    if (st != 0) return st;
    CTL_AUX[0] = 0;
    CTL_AUX[1] = 1;
    CTL_AUX[2] = 2;
    CTL_AUX[3] = 3;
    return CtlWrite("-", CTL_AUX, 4);
  }

  // W6c -- the same invocation, but the dash-named file is REMOVED
  // after the compiler succeeds.
  if (CtlEq(scenario, "dash-file-missing")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -S input.HC -o -");
    if (st != 0) return st;
    return CtlRun("rm -f -- -");
  }

  // --- the scenarios the NEGATIVE-CONTROL SUITE needs -----------------
  //
  // The suite requires a PRISTINE phase that PASSES and an ADVERSE
  // phase that FAILS. The scenarios below supply the pristine halves.

  // Only the SECOND producer writes the artifact (NC02: a one-sided
  // unexpected artifact).
  if (CtlEq(scenario, "unexpected-object-g1")) {
    if (g1 == 0) return 0;
    return CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
  }

  // The UNMODIFIED dynamic-library route (NC06/NC07 pristine).
  if (CtlEq(scenario, "dylib-plain")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
  }

  // The same route with the companion OBJECT removed (NC04).
  if (CtlEq(scenario, "dylib-no-object")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    return CtlRun("rm -f input.o");
  }

  // The same route with the static ARCHIVE removed (NC05).
  if (CtlEq(scenario, "dylib-no-archive")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    return CtlRun("rm -f libcase.out.a");
  }

  // The same route plus an UNEXPECTED fourth artifact (NC07).
  if (CtlEq(scenario, "extra-artifact")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    CTL_AUX[0] = 120;
    CTL_AUX[1] = 10;
    return CtlWrite("extra.txt", CTL_AUX, 2);
  }

  // An executable whose runtime result IS the frozen one (NC14
  // pristine).
  if (CtlEq(scenario, "good-runtime")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " input.HC -o case.out.o");
  }

  // The REAL stdout-assembly route (NC10 pristine): `-o-` writes the
  // assembly to STDOUT and writes no file at all.
  if (CtlEq(scenario, "stdout-asm")) {
    return CtlRun4(hcc, " --install-dir=", prefix, " -S input.HC -o-");
  }

  // A producer that succeeds and writes NOTHING (the pristine half of a
  // one-sided-artifact control).
  if (CtlEq(scenario, "noop")) {
    return 0;
  }

  // --- ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 ---------
  //
  // W5 -- a CLASS-VALID arm64 object that carries the required symbol as
  // an UNDEFINED REFERENCE. `nm` reports `U _main`; the symbol NAME is
  // present as a whole token, so the entry symbol check (a text search of
  // the `nm` output) accepts it. A DEFINITION contract must not be
  // satisfied by a reference.
  if (CtlEq(scenario, "undefined-symbol")) {
    I64 st = CtlRun("printf 'extern int main(void);\\nint f(void){return main();}\\n' > usym.c && cc -c usym.c -o case.out.o && rm -f usym.c");
    return st;
  }

  // W2 -- eight artifacts, each with a LONG name, so that a table of
  // many such cases consumes the observation arena while the TABLE
  // itself is still small enough to load. This is the bounded
  // OBSERVATION_CAPACITY_EXHAUSTION fixture: the digests that cannot be
  // produced are missing, and a missing mandatory observation must not
  // be able to satisfy equivalence.
  if (CtlEq(scenario, "eight-long-artifacts")) {
    I64 i = 1;
    while (i <= 8) {
      I64 w = 0;
      CTL_AUX[0] = 0;
      I64 k = 0;
      while (k < 240) { CTL_AUX[k] = 97; k = k + 1; }
      CTL_AUX[240] = 48 + i;
      CTL_AUX[241] = 0;
      CTL_AUX[242] = 120;
      CTL_AUX[243] = 10;
      if (CtlWrite(CTL_AUX, CTL_AUX + 242, 2) != 0) return 1;
      i = i + 1;
    }
    return 0;
  }

  // The observed artifact is correct and the run still reports PASS, so
  // the entry oracle has no original fixture identity to compare with.
  if (CtlEq(scenario, "fixture-mutated")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
    if (st != 0) return st;
    return CtlRun("printf '\\n// tampered\\n' >> input.HC");
  }

  // --- ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / RESUME01 R4 ---
  //
  // AC09 -- the bounded fixture-identity contract must detect all three
  // adverse shapes. The contract is CONTENT based: a missing file is a
  // REMOVAL, a different digest is a MODIFICATION or a REPLACEMENT. It
  // does not and must not claim file-type or inode identity.
  if (CtlEq(scenario, "fixture-removed")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
    if (st != 0) return st;
    return CtlRun("rm -f input.HC >/dev/null 2>&1");
  }
  if (CtlEq(scenario, "fixture-replaced")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
    if (st != 0) return st;
    // SAME name, SAME length, different bytes.
    return CtlRun("sed 's/return 7/return 6/' input.HC > fx.tmp 2>/dev/null && mv fx.tmp input.HC");
  }

  // AC10 -- INDEPENDENT ENUMERATION-FAILURE witness. The workspace keeps
  // write+execute but loses read, so the runner's own `ls -1A` fails and
  // `echo $? > case.enum` records a NONZERO status. Preparation succeeded
  // and the compiler succeeded: the two failures are independent.
  //
  // MEASURED alternative that was REJECTED: making `case.enum` (or
  // `case.listing`) a DIRECTORY hangs the runner, because FileRead on a
  // directory never reaches EOF. The witness therefore uses a permission
  // transition, never a directory-shaped status file.
  if (CtlEq(scenario, "enum-failure")) {
    return CtlRun("chmod 0300 .");
  }

  // AC16 -- SYMBOL-EXTRACTION FAILURE with a VALID applicable artifact and
  // a NONEMPTY required-symbol contract. The object keeps a valid Mach-O
  // header (so it is still classified OBJECT/arm64) but is truncated
  // before its symbol table, so `nm` fails. That is an extraction
  // failure, not a missing definition, and must be classified
  // INVALID_OBSERVATION rather than EXPECTATION_MISMATCH.
  if (CtlEq(scenario, "nm-failure")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -c input.HC -o case.out.o");
    if (st != 0) return st;
    return CtlRun("dd if=case.out.o of=case.out.trunc bs=256 count=1 >/dev/null 2>&1 && mv case.out.trunc case.out.o");
  }

  // W4a -- COMPANION-ONLY change. Both producers run the same `-lib`
  // route; only the SECOND producer's companion object changes. A
  // detected disagreement is therefore attributable to the companion
  // artifact alone.
  if (CtlEq(scenario, "companion-only-changed")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    if (g1 == 1) return CtlAppendByte("input.o", 88);
    return 0;
  }

  // W4b -- ARCHIVE-MEMBER-ONLY change. The companion object `input.o` is
  // identical in BOTH producers; only the SECOND producer's archive has
  // one member PAYLOAD replaced, with the member NAME and ORDER kept by
  // `ar r`. A detected disagreement is therefore attributable to the
  // archive member payload alone.
  //
  // ACT-POLYC-SELFHOST-WP001-DRIVER-TAKEOVER01-CORRECTION04 / RESUME01 R1.
  //
  // MEASURED DEFECT in the predecessor revision of this scenario: the
  // tamper-time compile below was NOT output-suppressed, so the SECOND
  // producer's stderr carried three extra clang linker warnings. The
  // isolated diagnostic build reported FIRST_REJECTING_PREDICATE=P07_ERRDIG
  // (the STDERR digest comparison), which is reached BEFORE the
  // archive member-payload comparison. The witness therefore never
  // isolated OB_MEMDIG: removing that predicate left the case failing
  // through ERRDIG instead. Every command of the tamper path is now
  // output-suppressed so the ONLY equivalent-relevant difference between
  // the two producers is the archive member payload.
  if (CtlEq(scenario, "archive-member-only-changed")) {
    I64 st = CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
    if (st != 0) return st;
    if (g1 == 0) return 0;
    st = CtlRun("mkdir -p tamper && sed 's/return 7/return 8/' input.HC > tamper/input.HC 2>/dev/null");
    if (st != 0) return st;
    I64 n = 0;
    CTL_CMD[0] = 0;
    CtlApp(&n, hcc);
    CtlApp(&n, " --install-dir=");
    CtlApp(&n, prefix);
    CtlApp(&n, " -c tamper/input.HC -o tamper/input.o >/dev/null 2>&1");
    st = CtlRun(CTL_CMD);
    if (st != 0) return st;
    return CtlRun("ar d libcase.out.a input.o >/dev/null 2>&1 && ar r libcase.out.a tamper/input.o >/dev/null 2>&1 && rm -rf tamper");
  }

  // M11 -- the SAME `-lib` route, but the second producer compiles two
  // seconds later, so the member mtimes (and therefore the raw archive
  // bytes) differ while every member PAYLOAD is identical. This is the
  // witness for the authorized normalization policy: an oracle that
  // compares raw archive bytes must report a nondeterministic
  // disagreement here.
  if (CtlEq(scenario, "delayed-lib")) {
    if (g1 == 1) CtlRun("sleep 2");
    return CtlRun4(hcc, " --install-dir=", prefix, " -lib case.out input.HC");
  }

  "REASON_DETAIL=standin: unknown scenario\n";

  return 2;
}

// The entry point.
//
// The tool has TWO modes and the mode is selected by argv[1]:
//
//   suite <cases> <g0> <g1> <workdir>   the negative-control suite
//   <scenario> [argv...]                the controlled stand-in
//
// The stand-in is selected by DEFAULT, and deliberately so: the
// differential runner PREPENDS the compiler path to the case table's
// argv line, so from the runner's point of view this tool IS a
// compiler and its first argument is the scenario word. Requiring an
// extra `standin` word would make the runner's own invocation shape
// impossible to express.
I32 Main(I32 argc, U8 **argv) {
  if (argc < 2) {
    "REASON_DETAIL=usage: wp001-oracle-controls <scenario|suite> [...]\n";
    return 2;
  }
  if (CtlEq(argv[1], "suite") == 0) return CtlStandin(argv[1]);

  // THE NEGATIVE-CONTROL SUITE.
  //   suite <runner> <g0> <g1> <work> <fixtures>
  if (argc < 7) {
    "REASON_DETAIL=usage: suite <runner> <g0> <g1> <work> <fixtures>\n";
    return 2;
  }
  U8 *r  = argv[2];
  U8 *g0 = argv[3];
  U8 *g1 = argv[4];
  U8 *wk = argv[5];
  U8 *fx = argv[6];

  I64 ok = 0;
  I64 total = 0;
  total = total + 1; ok = ok + CtlControl("NC01",
    "unexpected-object", "unexpected-object",
    "NONE", "NO", "case.out.o:OBJECT", "_main", "NONE",
    "NONE", "NO", "NONE", "NONE", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC02",
    "noop", "unexpected-object-g1",
    "NONE", "NO", "NONE", "NONE", "NONE",
    "NONE", "NO", "NONE", "NONE", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC03",
    "bundle-as-dylib", "bundle-as-dylib",
    "NONE", "NO", "libcase.out.dylib:BUNDLE", "NONE", "NONE",
    "NONE", "NO", "libcase.out.dylib:DYLIB", "NONE", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC04",
    "dylib-no-object", "dylib-no-object",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE", "_main", "NONE",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE,input.o:OBJECT", "_main", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC05",
    "dylib-no-archive", "dylib-no-archive",
    "NONE", "NO", "libcase.out.dylib:DYLIB,input.o:OBJECT", "_main", "NONE",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE,input.o:OBJECT", "_main", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC06",
    "dylib-plain", "second-changed",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE,input.o:OBJECT", "_main", "NONE",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE,input.o:OBJECT", "_main", "NONE",
    "PRODUCERS_DISAGREE", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC07",
    "extra-artifact", "extra-artifact",
    "NONE", "NO", "extra.txt:TEXT,input.o:OBJECT,libcase.out.a:ARCHIVE,libcase.out.dylib:DYLIB", "_main", "NONE",
    "NONE", "NO", "libcase.out.dylib:DYLIB,libcase.out.a:ARCHIVE,input.o:OBJECT", "_main", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC08",
    "dash-file", "dash-file-missing",
    "NONE", "NO", "-:ASM", "NONE", "NONE",
    "NONE", "NO", "-:ASM", "NONE", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC09",
    "dash-file", "dash-file-corrupt",
    "NONE", "NO", "-:ASM", "NONE", "NONE",
    "NONE", "NO", "-:ASM", "NONE", "NONE",
    "INVALID_OBSERVATION", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC10",
    "stdout-asm", "dash-file",
    "ASM", "YES", "NONE", "NONE", "NONE",
    "ASM", "YES", "NONE", "NONE", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC11",
    "unexpected-object", "truncated-elf",
    "NONE", "NO", "case.out.o:OBJECT", "NONE", "NONE",
    "NONE", "NO", "case.out.o:OBJECT", "NONE", "NONE",
    "INVALID_OBSERVATION", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC12",
    "unexpected-object", "wrong-arch",
    "NONE", "NO", "case.out.o:OBJECT", "_main", "NONE",
    "NONE", "NO", "case.out.o:OBJECT", "_main", "NONE",
    "INVALID_OBSERVATION", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC13",
    "unexpected-object", "missing-symbol",
    "NONE", "NO", "case.out.o:OBJECT", "_main", "NONE",
    "NONE", "NO", "case.out.o:OBJECT", "_main", "NONE",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlControl("NC14",
    "good-runtime", "bad-runtime",
    "NONE", "NO", "case.out.o:EXEC", "_main", "7",
    "NONE", "NO", "case.out.o:EXEC", "_main", "7",
    "EXPECTATION_MISMATCH", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlMalformed("NC15",
    "NC15_UNKNOWN_CLASS\tunexpected-object input.HC\t0\tNONE\tNO\tcase.out.o:WIDGET\t_main\tNONE\n",
    "unknown class", r, g0, g1, wk, fx);
  total = total + 1; ok = ok + CtlMalformed("NC16",
    "NC16_DUP\tunexpected-object input.HC\t0\tNONE\tNO\tcase.out.o:OBJECT\t_main\tNONE\nNC16_DUP\tunexpected-object input.HC\t0\tNONE\tNO\tcase.out.o:OBJECT\t_main\tNONE\n",
    "duplicate case id", r, g0, g1, wk, fx);

  "SUITE_CONTROLS=%d\n", total;
  "SUITE_SENSITIVE=%d\n", ok;
  if (ok != total) {
    "SUITE=FAIL\n";
    return 1;
  }
  "SUITE=PASS\n";
  return 0;
}
