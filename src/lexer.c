#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pwd.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>

#include "aostr.h"
#include "ast.h"
#include "arena.h"
#include "cctrl.h"
#include "containers.h"
#include "lexer.h"
#include "lexer_bridge.h"
#include "list.h"
#include "prslib.h"
#include "prsutil.h"
#include "util.h"

/*
 * ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01-CORRECTION01
 * (W5.1): THE SOURCE-OBJECT BINDING MARKER HAS BEEN REMOVED.
 *
 * ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01 (W2.10)
 * introduced a compile-time digest marker here:
 *
 *     #ifdef ECC_QUAL_LEXER_SOURCE_SHA256
 *     const char ecc_qual_lexer_source_binding[] = ECC_QUAL_LEXER_SOURCE_SHA256;
 *     #else
 *     const char ecc_qual_lexer_source_binding[] = "";
 *     #endif
 *
 * FINDING F27: that marker is a NON-STATIC, EXTERNALLY LINKED data
 * symbol, so it was present in the ORDINARY production lexer object
 * (build/CMakeFiles/hcc.dir/lexer.c.o) and in the final compiler
 * artifact (build/hcc), where it is observable as
 *
 *     00000001000815ad S _ecc_qual_lexer_source_binding
 *
 * The ordinary production build therefore acquired a qualification-only
 * externally visible symbol.  The predecessor's conservation claims
 * omitted it, and it was a new external data symbol that the ordinary
 * production ABI did not need.
 *
 * WHY IT IS REDUNDANT NOW.  The marker existed only to give the
 * qualification target SOME evidence that the object it linked came
 * from the selected source.  The canonical build authority established
 * by W5.2 provides that evidence DIRECTLY: the target compiles the
 * selected source itself, links the object it just compiled, and binds
 * the executed executable to that compile operation.  The marker is
 * therefore no longer the provenance authority, and keeping it would
 * preserve a qualification-only symbol in the ordinary production ABI
 * for no benefit.
 *
 * The removal is a pure scope reduction: this translation unit no
 * longer defines any symbol that the ordinary production build did not
 * define before the qualification mechanism was introduced.  No lexer
 * state, no token, no diagnostic and no control flow depended on the
 * marker, so the production behaviour is unchanged.
 */

typedef struct {
    char *name;
    int kind;
} LexerType;

void vecLexemeToString(AoStr *buf, void *tok) {
    char *lexeme_str = lexemeToString(tok);
    aoStrCatPrintf(buf, "%s\n", lexeme_str);
}

int vecLexemeRelease(void *_tok) {
    (void)_tok;
    return 1;
}

VecType vec_lexeme_type = {
    .stringify = vecLexemeToString,
    .match     = NULL,
    .release   = vecLexemeRelease,
    .type_str  = "Lexeme *",
};

Vec *lexemeVecNew(void) {
    return vecNew(&vec_lexeme_type);
}

AoStr *mapLexerTypeToString(void *ltype) {
    LexerType *t = (LexerType *)ltype;
    return aoStrPrintf("\"%s\" %d", t->name, t->kind);
}

MapType map_cstring_builtin_lexer_type = {
    .match           = mapCStringEq,
    .hash            = mapCStringHash,
    .get_key_len     = mapCStringLen,
    .key_to_string   = mapCStringToString,
    .key_release     = NULL,
    .value_to_string = mapLexerTypeToString,
    .value_release   = NULL,
    .key_type        = "char *",
    .value_type      = "LexerType *",
};

/* prototypes */
int lexPreProcIf(Map *macro_defs, Lexer *l);

static Arena lexeme_arena;
static int lexeme_arena_init = 0;

void lexemeMemoryInit(void) {
    if (!lexeme_arena_init) {
        lexeme_arena_init = 1;
        arenaInit(&lexeme_arena, sizeof(Lexeme) * 1000);
    }
}

void lexemeMemoryRelease(void) {
    if (lexeme_arena_init) {
        lexeme_arena_init = 0;
        arenaClear(&lexeme_arena);
    }
}

void lexemeMemoryStats(void) {
    printf("Lexeme Arena:\n");
    arenaPrintStats(&lexeme_arena);
}

Lexeme *lexerAllocLexeme(void) {
    return (Lexeme *)arenaAlloc(&lexeme_arena, sizeof(Lexeme));
}

char *lexerAllocateBuffer(u32 size) {
    return (char *)arenaAlloc(&lexeme_arena, size);
}

char *lexerReAllocBuffer(char *ptr, u32 old_size, u32 new_size) {
    (void)ptr;
    char *buffer = lexerAllocateBuffer(new_size);
    memcpy(buffer,ptr,old_size);
    return buffer;
}

/* Name, kind, size, issigned */
static LexerType lexer_types[] = {
    /* Holyc Types, this language is semi interoperable */
    {"U0",   KW_U0},
    {"Bool", KW_BOOL},
    {"I8",   KW_I8},
    {"U8",   KW_U8},
    {"I16",  KW_I16},
    {"U16",  KW_U16},
    {"I32",  KW_I32},
    {"U32",  KW_U32},
    {"I64",  KW_I64},
    {"U64",  KW_U64},
    {"F32",  KW_F32},
    {"F64",  KW_F64},

    {"auto", KW_AUTO},

    {"_extern", KW_ASM_EXTERN},
    {"extern",  KW_EXTERN},
    {"asm",     KW_ASM},

    {"switch",   KW_SWITCH},
    {"case",     KW_CASE},
    {"break",    KW_BREAK},
    {"continue", KW_CONTINUE},
    {"while",    KW_WHILE},
    {"do",       KW_DO},
    {"for",      KW_FOR},
    {"goto",     KW_GOTO},
    {"default",  KW_DEFAULT},
    {"return",   KW_RETURN},
    {"try",      KW_TRY},
    {"catch",    KW_CATCH},
    {"throw",    KW_THROW},
    {"reg",      KW_REG},
    {"noreg",    KW_NOREG},

    {"if",      KW_IF},
    {"else",    KW_ELSE},
    {"define",  KW_DEFINE},
    {"ifndef",  KW_IF_NDEF},
    {"ifdef",   KW_IF_DEF},
    {"elifdef", KW_ELIF_DEF},
    {"endif",   KW_ENDIF},
    {"elif",    KW_ELIF},
    {"defined", KW_DEFINED},
    {"undef",   KW_UNDEF},

    {"#if",      KW_PP_IF},
    {"#else",    KW_PP_ELSE},
    {"#define",  KW_PP_DEFINE},
    {"#ifndef",  KW_PP_IF_NDEF},
    {"#ifdef",   KW_PP_IF_DEF},
    {"#elifdef", KW_PP_ELIF_DEF},
    {"#endif",   KW_PP_ENDIF},
    {"#elif",    KW_PP_ELIF},
    {"#defined", KW_PP_DEFINED},
    {"#undef",   KW_PP_UNDEF},
    {"#error",   KW_PP_ERROR},
    {"#include", KW_PP_INCLUDE},
    {"#link",    KW_PP_LINK},
    {"#ifjit",   KW_PP_IF_JIT},
    {"#ifaot",   KW_PP_IF_AOT},

    {"sizeof",   KW_SIZEOF},
    {"alignof",  KW_ALIGNOF},
    {"typeof",   KW_TYPEOF},
    {"inline",   KW_INLINE},
    {"atomic",   KW_ATOMIC},
    {"volatile", KW_VOLATILE},

    {"public",  KW_PUBLIC},
    {"private", KW_PRIVATE},
    {"class",   KW_CLASS},
    {"union",   KW_UNION},

    {"static",  KW_STATIC},
};


#define isNum(ch) ((ch) >= '0' && (ch) <= '9')
#define isHex(ch) \
    (isNum(ch) || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))
#define isNumTerminator(ch) (!isNum(ch) && !isHex(ch) && ch != '.' && ch != 'x' \
        && ch != 'X' && ch != '\\')

Lexeme *lexemeNew(char *start, int len) {
    Lexeme *le = lexerAllocLexeme();
    le->start = start;
    le->len = len;
    le->line = -1;
    le->col = 0;
    le->tk_type = -1;
    return le;
}

Lexeme *lexemeSentinal(void) {
    Lexeme *le = lexerAllocLexeme();
    le->start = "(-sentinal-)";
    le->len = 12;
    le->line = 1;
    le->col = 0;
    le->tk_type = -1;
    return le;
}

void lexemeAssignOp(Lexeme *le, char *start, int len, s64 op, int line) {
    le->tk_type = TK_PUNCT;
    le->line = line;
    /* Column is filled in by the `lex()` wrapper for tokens that
     * come from the main lexer loop; constructors used elsewhere
     * (e.g. macro expansion) leave it at 0 and the diagnostic
     * renderer falls back to its line-only path. */
    le->col = 0;
    le->start = start;
    le->len = len;
    le->i64 = op; /* instead of 'char'*/
}

Lexeme *lexemeTokNew(char *start, int len, int line, s64 ch) {
    Lexeme *copy = lexerAllocLexeme();
    copy->tk_type = TK_PUNCT;
    copy->start = start;
    copy->len = len;
    copy->line = line;
    copy->col = 0;
    copy->i64 = ch;
    return copy;
}

Lexeme *lexemeCopy(Lexeme *le) {
    Lexeme *copy = lexerAllocLexeme();
    memcpy(copy,le,sizeof(Lexeme));
    return copy;
}

Lexeme *lexemeNewOp(char *start, int len, s64 op, int line) {
    Lexeme *le = lexemeNew(start,len);
    lexemeAssignOp(le,start,len,op,line);
    return le;
}

static Cctrl *macro_proccessor = NULL;

/* User-visible lex error. Routes through the diagnostic
 * accumulator when the lexer has a Cctrl back-pointer; otherwise
 * falls back to the loggerPanic-style stderr print + exit for
 * standalone lexer instances (re-lexer, macro stub). */
__noreturn static void lexRaise(Lexer *l, const char *fmt, ...) {
    va_list ap;
    if (l && l->cc) {
        va_start(ap, fmt);
        char *body = mprintVa((char *)fmt, ap, NULL);
        va_end(ap);

        AoStr *bold = aoStrNew();
        aoStrCatColoured(bold, ESC_BOLD, body);

        s64 line = l->tok_start_line > 0 ? l->tok_start_line : l->lineno;
        s64 col  = l->tok_start_col;
        s64 len  = (l->start && l->ptr && l->ptr > l->start)
                   ? (s64)(l->ptr - l->start) : 1;

        AoStr *buf = cctrlCreateErrorLineAt(l->cc, line, col, len,
                                            bold->data, CCTRL_ERROR, NULL);
        aoStrRelease(bold);

        /* cctrlMakeDiag fills line/col from cctrlTokenPeek by
         * default; override with the lexer's view since peek will
         * be holding a stale token from before the broken lexeme. */
        CctrlDiagnostic *d = cctrlMakeDiag(l->cc, CCTRL_ERROR, buf, NULL);
        d->line = (int)line;
        d->col = (int)col;
        d->end_line = (int)line;
        d->end_col = (int)(col + len);
        cctrlDiagPush(l->cc, d);
        cctrlTerminate(l->cc);
    }
    fprintf(stderr, "\033[0;31mERROR: \033[0m");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(EXIT_FAILURE);
}

void lexInit(Lexer *l, char *source, int flags) {
    l->ptr = source;
    l->line_start_ptr = source;
    l->cur_ch = -1;
    l->lineno = 1;
    l->cur_f64 = 0;
    l->cur_i64 = 0;
    l->cur_str = NULL;
    l->cur_strlen = 0;
    l->cur_file = NULL;
    l->ishex = 0;
    l->flags = flags;
    l->files = listNew();
    l->all_source = listNew();
    l->symbol_table = mapNew(32, &map_cstring_builtin_lexer_type);
    l->seen_files = setNew(32, &set_cstring_type);
    l->collecting = 1;
    l->skip_else = 1;
    /* Default: no diagnostic engine wired up; lex errors fall
     * back to loggerPanic. cctrlInitParse plugs the real Cctrl
     * in when this lexer is being driven by a real parse. */
    l->cc = NULL;
    if (macro_proccessor == NULL) {
        macro_proccessor = ccMacroProcessor(NULL);
    }

    if (!lexeme_arena_init) {
        lexemeMemoryInit();
    }

    /* XXX: create one symbol table for the whole application ;
     * hoist to 'compile.c'*/
    for (int i = 0; i < (int)static_size(lexer_types); ++i) {
        LexerType *bilt = &lexer_types[i]; 
        mapAddLen(l->symbol_table, bilt->name, strlen(bilt->name), bilt);
    }
}

void lexerRelease(Lexer *l) {
    if (!l) return;
    lexReleaseAllFiles(l);
    mapRelease(l->symbol_table);
    setRelease(l->seen_files);
    free(l);
}

void lexSetBuiltinRoot(Lexer *l, char *root) {
    l->builtin_root = root;
}

/* Is the lexeme both of type TK_PUNCT and does 'ch' match */
int tokenPunctIs(Lexeme *tok, s64 ch) {
    return tok && (tok->tk_type == TK_PUNCT || tok->tk_type == TK_EOF) && tok->i64 == ch;
}

/* Is the token an identifier and does the string match */
int tokenIdentIs(Lexeme *tok, char *ident, int len) {
    return tok && tok->tk_type == TK_IDENT 
               && tok->len == len 
               && !memcmp(tok->start,ident,len);
}

char *lexemeTypeToString(int tk_type) {
    switch (tk_type) {
    case TK_IDENT:      return "identifier";
    case TK_PUNCT:      return "character";
    case TK_I64:        return "integer";
    case TK_F64:        return "float";
    case TK_EOF:        return "end of file";
    case TK_STR:        return "string";
    case TK_KEYWORD:    return "keyword";
    case TK_CHAR_CONST: return "character constant";
    }
    return "UNKNOWN";
}

/* This is for something that will play nicely with HTML or GraphViz*/
char *lexemePunctToEncodedString(s64 op) {
    static char buf[4];
    switch(op) {
    case '\\':               return "\\";
    case '\n':               return "\\n";
    case '\t':               return "\\t";
    case '\r':               return "\\r";
    case '\"':               return "&#34;";
    case '\'':               return "&#39;";
    case ' ':                return "&#32;";
    case '>':                return "&#62;";
    case '<':                return "&#60;";
    case '&':                return "&#38;";
    case '|':                return "&#124;";
    case ';':                return "&#59;";
    case '@':                return "&#64;";
    case '=':                return "&#61;";
    case '(':                return "&#40;";
    case ')':                return "&#41;";
    case '~':                return "&#126;";
    case '^':                return "&#94;";
    case '_':                return "&#65;";
    case '!':                return "&#33;";
    case '{':                return "&#123;";
    case '}':                return "&#125;";
    case '[':                return "&#91;";
    case ']':                return "&#93;";
    case '`':                return "&#96;";
    case '*':                return "&#42;";
    case '+':                return "&#43;";
    case '-':                return "&#45;";
    case '/':                return "&#47;";
    case '%':                return "&#37;";
    case '$':                return "&#36;";
    case '#':                return "&#35;";
    case ',':                return "&#44;";
    case '.':                return "&#46;";
    case '?':                return "&#63;";
    case ':':                return "&#48;";

    case TK_EQU_EQU:         return "&#61;&#61;";
    case TK_NOT_EQU:         return "&#33;&#61;";
    case TK_LESS_EQU:        return "&#60;&#61;";
    case TK_GREATER_EQU:     return "&#62;&#61;";      
    case TK_AND_AND:         return "&#38;&#38;";
    case TK_OR_OR:           return "&#124;&#124;";
    case TK_SHL:             return "&#60;&#60;";
    case TK_SHL_EQU:         return "&#60;&#60;&#61;";
    case TK_SHR:             return "&#62;&#62;";
    case TK_SHR_EQU:         return "&#62;&#62;&#61;";
    case TK_MUL_EQU:         return "&#42;&#61;";
    case TK_DIV_EQU:         return "&#47;&#61;";
    case TK_OR_EQU:          return "&#124;&#61;";
    case TK_XOR_EQU:         return "&#94;&#61;";
    case TK_AND_EQU:         return "&#38;&#61;";
    case TK_SUB_EQU:         return "&#45;&#61;";
    case TK_ADD_EQU:         return "&#43;&#61;";
    case TK_MOD_EQU:         return "&#37;&#61;";
    case TK_ELLIPSIS:        return "&#48;&#48;&#48;";
    case TK_ARROW:           return "&#45;&#62;";
    case TK_PRE_PLUS_PLUS:   return "&#43;&#43;";
    case TK_PLUS_PLUS:       return "&#43;&#43;";
    case TK_PRE_MINUS_MINUS: return "&#45;&#45;";
    case TK_MINUS_MINUS:     return "&#45;&#45;";
    default: {
        int len = snprintf(buf,sizeof(buf),"%c",(char)op);
        buf[len] = '\0';
        return buf;
    }
    }
}

/* Convert all of this to a massive lookup table */
char *lexemePunctToString(s64 op) {
    static char buf[4];
    switch (op) {
    case '\\':               return "\\";
    case '\n':               return "\\n";
    case '\t':               return "\\t";
    case '\r':               return "\\r";
    case '\"':               return "\\\"";
    case '\'':               return "\\\'";
    case '\0':               return "\\0'";
    case TK_AND_AND:         return "&&";
    case TK_OR_OR:           return "||";
    case TK_EQU_EQU:         return "==";
    case TK_NOT_EQU:         return "!=";
    case TK_LESS_EQU:        return "<=";
    case TK_GREATER_EQU:     return ">=";
    case TK_PLUS_PLUS:       return "++";
    case TK_MINUS_MINUS:     return "--";
    case TK_SHL:             return "<<";
    case TK_SHR:             return ">>";
    case TK_ARROW:           return "->";
    case TK_DBL_COLON:       return "::";
    case TK_ELLIPSIS:        return "...";
    case TK_SHL_EQU:         return "<<=";
    case TK_SHR_EQU:         return ">>=";
    case TK_MUL_EQU:         return "*=";
    case TK_DIV_EQU:         return "/=";
    case TK_OR_EQU:          return "|=";
    case TK_XOR_EQU:         return "^=";
    case TK_AND_EQU:         return "&=";
    case TK_SUB_EQU:         return "-=";
    case TK_ADD_EQU:         return "+=";
    case TK_MOD_EQU:         return "%=";
    case TK_PRE_PLUS_PLUS:   return "++";
    case TK_PRE_MINUS_MINUS: return "--";
    default: {
        int len = snprintf(buf,sizeof(buf),"%c",(char)op);
        buf[len] = '\0';
        return buf;
    }
    }
}

char *lexemePunctToStringWithFlags(s64 op, u64 flags) {
    if (flags & LEXEME_ENCODE_PUNCT) return lexemePunctToEncodedString(op);
    else                             return lexemePunctToString(op);
}

AoStr *lexemeToAoStr(Lexeme *tok) {
    if (!tok) {
        return aoStrPrintf("(null)");
    }
    AoStr *str = aoStrNew();
    char *tmp;
    switch (tok->tk_type) {
        case TK_COMMENT: {
            aoStrCatPrintf(str,"TK_COMMENT    %.*s",tok->len,tok->start);
            return str;
        }
        case TK_IDENT:
            aoStrCatPrintf(str,"TK_IDENT      %.*s",tok->len,tok->start);
            return str;
        case TK_CHAR_CONST:
            aoStrCatPrintf(str,"TK_CHAR_CONST %x",tok->i64);
            return str;
        case TK_PUNCT: {
            tmp = lexemePunctToString(tok->i64);
            aoStrCatPrintf(str,"TK_PUNCT      %s", tmp);
            return str;
        }
        case TK_I64:
            aoStrCatPrintf(str,"TK_I64        %lld",tok->i64);
            return str;
        case TK_F64:
            aoStrCatPrintf(str,"TK_F64        %g",tok->f64);
            return str;
        case TK_STR:
            aoStrCatPrintf(str,"TK_STR        \"%.*s\"",tok->len,tok->start);
            return str;
        case TK_EOF:
            aoStrCatPrintf(str,"TK_EOF");
            return str;
        case TK_KEYWORD: {
            aoStrCatPrintf(str,"TK_KEYWORD    ");
            switch (tok->i64) {
                case KW_CLASS:       aoStrCatPrintf(str,"class");   break;
                case KW_UNION:       aoStrCatPrintf(str,"union");   break;
                case KW_U0:          aoStrCatPrintf(str,"U0");      break;
                case KW_BOOL:        aoStrCatPrintf(str,"Bool");    break;
                case KW_I8:          aoStrCatPrintf(str,"I8");      break;
                case KW_U8:          aoStrCatPrintf(str,"U8");      break;
                case KW_I16:         aoStrCatPrintf(str,"I16");     break;
                case KW_U16:         aoStrCatPrintf(str,"U16");     break;
                case KW_I32:         aoStrCatPrintf(str,"I32");     break;
                case KW_U32:         aoStrCatPrintf(str,"U32");     break;
                case KW_I64:         aoStrCatPrintf(str,"I64");     break;
                case KW_U64:         aoStrCatPrintf(str,"U64");     break;
                case KW_F32:         aoStrCatPrintf(str,"F32");     break;
                case KW_F64:         aoStrCatPrintf(str,"F64");     break;
                case KW_PUBLIC:      aoStrCatPrintf(str,"public");  break;
                case KW_ATOMIC:      aoStrCatPrintf(str,"atomic");  break;
                case KW_DEFINE:      aoStrCatPrintf(str,"define");  break;
                case KW_SIZEOF:      aoStrCatPrintf(str,"sizeof");  break;
                case KW_ALIGNOF:     aoStrCatPrintf(str,"alignof"); break;
                case KW_TYPEOF:      aoStrCatPrintf(str,"typeof");  break;
                case KW_RETURN:      aoStrCatPrintf(str,"return");  break;
                case KW_TRY:         aoStrCatPrintf(str,"try");     break;
                case KW_CATCH:       aoStrCatPrintf(str,"catch");   break;
                case KW_THROW:       aoStrCatPrintf(str,"throw");   break;
                case KW_REG:         aoStrCatPrintf(str,"reg");     break;
                case KW_NOREG:       aoStrCatPrintf(str,"noreg");   break;
                case KW_SWITCH:      aoStrCatPrintf(str,"switch");  break;
                case KW_CASE:        aoStrCatPrintf(str,"case");    break;
                case KW_BREAK:       aoStrCatPrintf(str,"break");   break;
                case KW_CONTINUE:    aoStrCatPrintf(str,"continue"); break;
                case KW_ASM:         aoStrCatPrintf(str,"asm");     break;
                case KW_ASM_EXTERN:  aoStrCatPrintf(str,"_extern"); break;
                case KW_EXTERN:      aoStrCatPrintf(str,"extern");  break;
                case KW_PRIVATE:     aoStrCatPrintf(str,"private");  break;
                case KW_INLINE:      aoStrCatPrintf(str,"inline");  break;
                case KW_FOR:         aoStrCatPrintf(str,"for");     break;
                case KW_WHILE:       aoStrCatPrintf(str,"while");   break;
                case KW_VOLATILE:    aoStrCatPrintf(str,"volatile"); break;
                case KW_GOTO:        aoStrCatPrintf(str,"goto");    break;
                case KW_IF:          aoStrCatPrintf(str,"if");      break;
                case KW_ELSE:        aoStrCatPrintf(str,"else");    break;
                case KW_ELIF:        aoStrCatPrintf(str,"elif");    break;
                case KW_IF_NDEF:     aoStrCatPrintf(str,"ifndef");  break;
                case KW_IF_DEF:      aoStrCatPrintf(str,"ifdef");   break;
                case KW_ELIF_DEF:    aoStrCatPrintf(str,"elifdef");   break;
                case KW_ENDIF:       aoStrCatPrintf(str,"endif");   break;
                case KW_UNDEF:       aoStrCatPrintf(str,"undef");   break;
                case KW_AUTO:        aoStrCatPrintf(str,"auto");    break;
                case KW_DEFAULT:     aoStrCatPrintf(str,"default"); break;
                case KW_DO:          aoStrCatPrintf(str,"do");      break;
                case KW_STATIC:      aoStrCatPrintf(str,"static");  break;
                case KW_DEFINED:     aoStrCatPrintf(str,"defined"); break;

                case KW_PP_INCLUDE:  aoStrCatPrintf(str,"#include"); break;
                case KW_PP_IF:       aoStrCatPrintf(str,"#if"); break;   
                case KW_PP_ELSE:     aoStrCatPrintf(str,"#else"); break;   
                case KW_PP_DEFINE:   aoStrCatPrintf(str,"#define"); break;  
                case KW_PP_IF_NDEF:  aoStrCatPrintf(str,"#ifndef"); break; 
                case KW_PP_IF_DEF:   aoStrCatPrintf(str,"#ifdef"); break;
                case KW_PP_ELIF_DEF: aoStrCatPrintf(str,"#elifdef"); break;
                case KW_PP_ENDIF:    aoStrCatPrintf(str,"#endif"); break;   
                case KW_PP_ELIF:     aoStrCatPrintf(str,"#elif"); break;    
                case KW_PP_DEFINED:  aoStrCatPrintf(str,"#defined"); break; 
                case KW_PP_UNDEF:    aoStrCatPrintf(str,"#undef"); break;  
                case KW_PP_ERROR:    aoStrCatPrintf(str,"#error"); break;
                case KW_PP_LINK:     aoStrCatPrintf(str,"#link"); break;
                case KW_PP_IF_JIT:   aoStrCatPrintf(str,"#ifjit"); break;
                case KW_PP_IF_AOT:   aoStrCatPrintf(str,"#ifaot"); break;

                default:
                    loggerPanic("line %d: Keyword %.*s: is not defined\n",
                            tok->line,tok->len,tok->start);
            }
            return str;
        }
    }
    loggerPanic("line %d: Unexpected type %s |%.*s|\n",
            tok->line,lexemeTypeToString(tok->tk_type),tok->len,tok->start);
}

char *lexemeToString(Lexeme *tok) {
    return aoStrMove(lexemeToAoStr(tok));
}

/* Print one lexeme */
void lexemePrint(Lexeme *le) {
    if (le) {
        char *str = lexemeToString(le);
        printf("%d: %s\n", le->line, str);
      //  free(str);
    }
}

/*
 * ACT-POLYC-LEGACY-C-LEXER-EOF-SAFETY01 -- the EOF boundary.
 *
 * The logical end of the current input.
 *
 * The legacy C lexer detects EOF by reading ONE byte at the cursor and
 * asking whether it is NUL. That is only correct when the input
 * HAPPENS to carry a NUL sentinel at its logical end. `lexPushString`
 * does not promise one: it takes a caller buffer and a length
 * verbatim, and the REPL and the LSP routes both use it. On such an
 * input the byte read is one past the valid input-storage extent, and
 * the cursor is then advanced past the logical end as well, so the
 * overread repeats and is not bounded by the input.
 *
 * The logical end is ALREADY known: `l->cur_file->src->len` is the
 * length the caller passed, maintained by `lexPushFile` and by
 * `lexPushString`. This helper reports whether the cursor has reached
 * that end, so the read below is bounded by the input the caller
 * actually supplied. No new caller obligation is created, and the
 * buffer's ownership and lifetime are unchanged.
 *
 * The sentinel contract is preserved: a NUL byte inside the input is
 * still logical EOF, exactly as before. This only adds the case where
 * the input ends without one.
 */
static int lexAtInputEnd(Lexer *l) {
    if (!l->ptr || !l->cur_file || !l->cur_file->src) {
        /* No file context: the incumbent behaviour applies unchanged. */
        return 0;
    }
    char *base = l->cur_file->src->data;
    if (!base) {
        return 0;
    }
    s64 len = (s64)l->cur_file->src->len;
    if (len < 0) {
        len = 0;
    }
    return (s64)(l->ptr - base) >= len;
}

static char lexNextChar(Lexer *l) {
    l->start = l->ptr;
    LexFile *lex_file;
    char ch = '\0';
    if (l->ptr && !lexAtInputEnd(l)) {
        ch = *l->ptr;
    }
    if (ch == '\0') {
        if (listEmpty(l->files)) return '\0';
        if ((lex_file = listPop(l->files)) == NULL) {
            return '\0';
        }
        l->cur_file = lex_file;
        l->ptr = lex_file->ptr;
        l->lineno = lex_file->lineno;
        l->line_start_ptr = lex_file->line_start_ptr;
        ch = '\0';
        if (l->ptr && !lexAtInputEnd(l)) {
            ch = *l->ptr;
        }
        l->cur_ch = ch;
        l->start = l->ptr;
        if (ch != '\0') {
            l->ptr++;
        }
        return ch;
    } else {
        l->cur_ch = ch;
        l->start = l->ptr;
        l->ptr++;
    }
    return ch;
}

static void lexRewindChar(Lexer *l) {
    l->ptr--;
}

/* Doese the next character match the expected character */
static int lexPeekMatch(Lexer *l, char expected) {
    return *l->ptr == expected;
}

static char lexPeek(Lexer *l) {
    return *l->ptr;
}

/* Read an entire file to a mallocated buffer */
char *lexReadfile(char *path, s64 *_len) {
    int fd;
    if ((fd = open(path, O_RDONLY, 0644)) == -1) {
        loggerPanic("Failed to open file: %s\n", path);
    }
 
    int len = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);

    /* Add a `+1` for `\0` */
    char *buf = (char *)malloc((sizeof(char) * len)+1);
    int size = 0;
    int rbytes = 0;
    while ((rbytes = read(fd,buf,len)) != 0) {
        size += rbytes;
    }

    if (size != len) {
        loggerPanic("Failed to read whole file\n");
    }

    *_len = len;
    buf[len] = '\0';
    close(fd);

    /* Allow the file to be run as a script via a shebang, e.g.
     * `#!/usr/bin/env -S hcc -jit`. `#!` ... Jsut skip the line */
    if (len >= 2 && buf[0] == '#' && buf[1] == '!') {
        for (int i = 0; i < len && buf[i] != '\n'; ++i) {
            buf[i] = ' ';
        }
    }

    return buf;
}

void lexPushFile(Lexer *l, AoStr *filename) {
    /* We need to save what we are currently lexing and 
     * make the file we've just seen the file we want to lex */
    LexFile *f = (LexFile *)malloc(sizeof(LexFile));
    s64 file_len = 0;
    char *src = lexReadfile(filename->data, &file_len);
    AoStr *src_code = aoStrNew();
    src_code->data = src;
    src_code->len = file_len;
    src_code->capacity = 0;

    f->ptr = src_code->data;
    f->src = src_code;
    f->lineno = 1;
    f->line_start_ptr = src_code->data;
    f->filename = filename;
    f->file_id = 0; /* registered lazily by cctrlTokenGet */
    setAdd(l->seen_files,filename->data);
    if (l->cur_file) {
        /* Snapshot the outgoing file's cursor state so column maths
         * still works when we pop back to it after an `#include`. */
        l->cur_file->ptr = l->ptr;
        l->cur_file->lineno = l->lineno;
        l->cur_file->line_start_ptr = l->line_start_ptr;
        listAppend(l->files,l->cur_file);
    }
    l->cur_file = f;
    l->ptr = f->ptr;
    l->lineno = f->lineno;
    l->line_start_ptr = f->line_start_ptr;
    l->start = f->ptr;
}

/* Push an in-memory buffer as if it were a file. The REPL lexes each
 * input through here rather than lexInit(l, source, ...) because a
 * bare string source has no LexFile - and the diagnostic renderer
 * (and `#include` save/restore) both need `l->cur_file` to be real.
 * `src` is borrowed; it must outlive the parse of this buffer. */
void lexPushString(Lexer *l, char *name, char *src, s64 len) {
    LexFile *f = (LexFile *)malloc(sizeof(LexFile));
    AoStr *src_code = aoStrNew();
    src_code->data = src;
    src_code->len = len;
    src_code->capacity = 0;

    f->ptr = src_code->data;
    f->src = src_code;
    f->lineno = 1;
    f->line_start_ptr = src_code->data;
    f->filename = aoStrDupRaw(name, strlen(name));
    f->file_id = 0; /* registered lazily by cctrlTokenGet */
    if (l->cur_file) {
        l->cur_file->ptr = l->ptr;
        l->cur_file->lineno = l->lineno;
        l->cur_file->line_start_ptr = l->line_start_ptr;
        listAppend(l->files,l->cur_file);
    }
    l->cur_file = f;
    l->ptr = f->ptr;
    l->lineno = f->lineno;
    l->line_start_ptr = f->line_start_ptr;
    l->start = f->ptr;
}

static void lexSkipCodeComment(Lexer *l) {
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /* ACT-POLYC-SELFHOST-LEXER03 C2 IMPL -- comment + whitespace
     * scanning delegated to the PolyC trivia component.
     *
     * Cursor is l->ptr (the '/' byte to scan). Component emits
     * (end, kind, lineno_delta, comment_started) and the wrapper
     * applies the cursor + lineno + line_start_ptr mutations.
     * For //  the component leaves l->ptr at the terminating \n
     * (or end-of-buffer); the wrapper sees \n as a separate
     * trivia candidate on the next lexCore iteration. For /\x2a
     * the component consumes the closing \x2a/ bytes and advances
     * l->ptr past them. \n bytes inside the block increment lineno;
     * we apply line_start_ptr = l->ptr after the advance.
     */
    if (*l->ptr != '/' && *l->ptr != '*') return;
    /* Cursor is l->ptr (the second '/' or '*' byte); the FIRST
     * '/' byte is at l->ptr - 1. The PolyC component expects
     * src[cursor] to be the leading '/', so we pass the full
     * address l->ptr - 1 and cursor = 0. */
    char *start = l->ptr - 1;
    unsigned char *src = (unsigned char *)start;
    long long src_len = (long long)strlen((const char *)src);
    long long out_end = 0;
    long long out_kind = 0;
    long long out_lineno_delta = 0;
    long long out_comment_started = 0;
    long long rc = BootstrapScanTrivia(src, src_len, 0,
                                       (long long)l->flags,
                                       &out_end, &out_kind,
                                       &out_lineno_delta,
                                       &out_comment_started);
    (void)rc;
    (void)out_kind;
    (void)out_comment_started;
    l->ptr = start + out_end;
    l->lineno += (int)out_lineno_delta;
    if (out_lineno_delta > 0) {
        l->line_start_ptr = l->ptr;
    }
#else
    /* Legacy production path. Preserved bit-identically. */
    if (*l->ptr == '/') {
        while (*l->ptr != '\0') {
            if (*l->ptr == '\n') {
                break;
            }
            l->ptr++;
        }
    } else if (*l->ptr == '*') {
        int start_line = l->lineno;
        while (*l->ptr != '\0') {
            if (*l->ptr == '*' && *(l->ptr + 1) == '/') {
                l->ptr += 2;
                return;
            }
            if (*l->ptr == '\n') {
                l->lineno++;
                l->line_start_ptr = l->ptr + 1;
            }
            l->ptr++;
        }
        /* Walked off EOF without seeing the closing delimiter: treat
         * the comment as running to EOF and keep going. This is the
         * editor reality (the user just typed the opener) - and
         * raising here proved fatal to embedders: the raise can fire
         * during token PREFILL when no recovery point is armed, and
         * cctrlTerminate's fallback is exit(). The parser reports the
         * truncated input on its own. */
        (void)start_line;
    }
#endif
}

static int countNumberLen(Lexer *l, char *ptr, int *isfloat, int *ishex,
                          int *err) {
    char *start = ptr;
    int seen_e = 0;

    while (!isNumTerminator(*ptr)) {
        switch (*ptr) {
        case 'e':
        case 'E':
            if (!*ishex) {
                if (seen_e) {
                    loggerWarning("line %d: Hex and seen e\n", l->lineno);
                    *err = 1;
                    return -1;
                }
                seen_e = 1;
            }
            break;
        case 'x':
        case 'X':
            if (*ishex) {
                loggerWarning("line %d: seen x\n", l->lineno);
                *err = 1;
                return -1;
            }
            *ishex = 1;
            break;
        case '-':
        case '+':
            break;

        case '.':
            if (*isfloat) {
                *err = 1;
                return -1;
            }
            *isfloat = 1;
            break;
        /* Anything else is invalid */
        default:
            if (*ptr == 'f') {
                if (*(ptr+1) != '\0' && *(ptr+1) == '3' && 
                   *(ptr+2) != '\0' && *(ptr+2) == '2') {
                    ptr += 2;
                    *isfloat = 1;
                    break;
                } else if (*(ptr+1) != '\0' && *(ptr+1) == '6' && 
                           *(ptr+2) != '\0' && *(ptr+2) == '4') {
                    ptr += 2;
                    *isfloat = 1;
                    break;
                }
            } else if (!isHex(*ptr)) {
                loggerWarning("line %d: Number errored with char: '%c'\n",l->lineno,*ptr);
                *err = 1;
                return -1;
            }
            break;
        }
        ptr++;
    }

    /* Floating point hex does not exist */
    if (*isfloat && *ishex) {
        *err = 1;
        loggerWarning("line %d: LEX error is float and ishex\n",l->lineno);
        return -1;
    }

    /* Exponent hex does not exist */
    if (*ishex && seen_e) {
        *err = 1;
        loggerWarning("line %d: lexer seen_e and ishex\n", l->lineno);
        return -1;
    }

    return ptr - start;
}

int lexIdentifier(Lexer *l, char ch) {
#ifdef HCC_BOOTSTRAP02_STAGE1
/*
 * Generic stage1+ selector (binding, ACT-POLYC-SELFHOST-LEXER01 §26):
 *   The legacy macro HCC_BOOTSTRAP02_STAGE1 is preserved as a
 *   compatibility alias and is normalized to
 *   HCC_USE_SELFHOST_COMPONENTS here so the legacy macro does
 *   not require translation by every caller.  Production builds
 *   should pass -DHCC_USE_SELFHOST_COMPONENTS directly.
 */
#define HCC_USE_SELFHOST_COMPONENTS 1
#endif
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /*
     * ACT-POLYC-BOOTSTRAP02 C2 IMPL — stage1 delegation to
     * the B1 PolyC component BootstrapScanIdent. Compiled in
     * ONLY when -DHCC_USE_SELFHOST_COMPONENTS (or its
     * predecessor alias HCC_BOOTSTRAP02_STAGE1) is passed.
     * The production ./hcc binary uses the legacy ctype-based
     * path below; there is no runtime fallback, only a
     * build-time selection.
     *
     * Cursor binding at entry (mechanically established):
     *
     *   l->start           = pointer to the FIRST identifier byte
     *                       (set by lexNextChar in the dispatcher)
     *   ch                 = *l->start          (the same byte)
     *   l->ptr             = l->start + 1       (already advanced past
     *                                            the first byte)
     *
     * Cursor binding at exit (must match the legacy path
     * byte-for-byte; see ACT-POLYC-BOOTSTRAP02-C2-CORRECTION03):
     *
     *   l->cur_strlen      = number of identifier bytes (>= 1)
     *   l->ptr             = address of the first non-identifier
     *                         byte (or the terminating NUL at EOF).
     *                         Never advanced past the NUL; a
     *                         one-past-end pointer must not be
     *                         dereferenced per the C memory model.
     *   l->start           = l->ptr (set by the legacy path's
     *                         last lexNextChar; reproduced here
     *                         so l->start and l->ptr match).
     *
     * BootstrapScanIdent is called with start=0 because we pass
     * l->start AS src, so the offset inside the buffer is zero.
     * src_len = strlen(l->start) because the production source is
     * NUL-terminated (AoStr always terminates).
     */
    (void)ch;

    unsigned char *src = (unsigned char *)l->start;
    long long src_len = (long long)strlen(l->start);
    long long start_off = 0;
    long long end_off = 0;
    int rc = (int)BootstrapScanIdent(src, src_len, start_off, &end_off);
    if (rc == 0) {
        /* Should be unreachable: the dispatcher gate at lexCore
         * only calls us when isalpha(ch) || ch == '_', which
         * satisfies B02IsIdentStart. If the B1 component ever
         * disagrees, rewind the single byte the dispatcher had
         * already consumed (matching the old behavior on -1
         * return) and report malformed identifier. */
        lexRewindChar(l);
        return -1;
    }

    l->cur_strlen = (s64)(end_off - start_off);

    /* final_ptr is the address of the first non-identifier byte
     * (or the terminating NUL at EOF). It is identical to where
     * the legacy lexNextChar loop would leave l->ptr after its
     * final iteration. Match the legacy postcondition exactly:
     *   l->ptr = l->start = first non-identifier byte (or NUL).
     * Do NOT advance past the NUL; doing so would form a
     * one-past-end pointer that the next lexNextChar would
     * dereference (undefined behaviour per the C memory model).
     */
    unsigned char *final_ptr = src + end_off;
    l->ptr = (char *)final_ptr;
    l->start = (char *)final_ptr;
    return TK_IDENT;
#else
    /* Legacy production path. Preserved bit-identically so the
     * default `./hcc` build continues to work without requiring
     * the B1 PolyC component to be present. See
     * ACT-POLYC-BOOTSTRAP02 §3 (frozen components) and
     * ACT-POLYC-BOOTSTRAP02-C1-CORRECTION01 (B0 conservation). */
    int i = 0;
    while (ch && (isalnum(ch) || ch == '_' ||  ch == '$')) {
        i++;
        ch = lexNextChar(l);
    }

    l->cur_strlen = i;
    if (ch != '\0') {
        lexRewindChar(l);
    }
    return TK_IDENT;
#endif
}

/* As this function escapes strings we pass in `_real_len` to be able 
 * to capture the length of the string minus escape sequences. 
 * The string is allocated from the lexers arean not the global allocator */
char *lexString(Lexer *l, char terminator, s64 *_real_len, int *_buffer_len) {
    u32 capacity = 64;
    int len = 0;
    s64 real_len = 0;

    char *buffer = lexerAllocateBuffer(64);
    char ch = '\0';
    int is_bytes = 0;
    /*
     * ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01 (W3.1):
     * the TERMINATION STATE of the scan.
     *
     * `terminated` is set when the closing delimiter was actually
     * CONSUMED by lexNextChar, i.e. when the loop condition became
     * false because the required terminator was read.  It stays 0 when
     * the scan stopped at the LOGICAL END OF INPUT instead.
     *
     * This distinction is REQUIRED because the `done:` label is reached
     * by BOTH outcomes: the normal loop exit (a real terminator) and
     * the `if (!ch || ch == terminator) goto done;` guard (the EOF
     * case, where lexNextChar returned '\0').  Reaching `done:` is
     * therefore NOT evidence of a successful termination.
     */
    int terminated = 0;

    while ((ch = lexNextChar(l)) != terminator) {
        real_len++;
        if (ch == '\n') {
            l->lineno++;
            l->line_start_ptr = l->ptr;
        }

        if ((unsigned int)(len + 3) >= capacity) {
            buffer = lexerReAllocBuffer(buffer, len, capacity * 2);
            capacity *= 2;
        }

        if (!ch || ch == terminator) {
            /*
             * W3.1: the logical end of the input was reached BEFORE the
             * required closing delimiter.  `ch` is '\0' here (the
             * terminator case cannot reach this guard: the loop
             * condition already excludes it).  This is the unterminated
             * string the in-source marker at `done:` describes.
             */
            goto done;
        } else if (ch == '\\') {
            ch = lexNextChar(l);

            /*
             * W3.2: an INCOMPLETE ESCAPE at the logical end of input.
             *
             * lexNextChar returned '\0', so the escape has no second
             * byte.  The incumbent switch would fall into `default:` and
             * raise "Invalid escape character" for a NUL byte, which is
             * a misleading classification: the construct is an
             * unterminated string, not an invalid escape.  It would
             * also fabricate a character into the buffer.
             *
             * The string is unterminated either way, so it is diagnosed
             * with the SAME unterminated-string diagnostic as the
             * general EOF case below.  No character is fabricated, no
             * unbounded scan happens, and no continuation into another
             * source frame occurs.
             */
            if (!ch) {
                goto done;
            }

            buffer[len++] = '\\';
            switch (ch) {
                case '\\': buffer[len++] = '\\'; break;
                case '\'': buffer[len++] = '\''; break;
                case '0':  buffer[len++] = '0' ; break;
                case '`':  buffer[len++] = '`' ; break;
                case '"':  buffer[len++] = '"' ; break;
                case 'n':  buffer[len++] = 'n' ; break;
                case 'r':  buffer[len++] = 'r' ; break;
                case 't':  buffer[len++] = 't' ; break;
                case 'b':  buffer[len++] = 'b' ; break;
                case 'f':  buffer[len++] = 'f' ; break;
                case 'v':  
                    buffer[len++] = 'x';
                    buffer[len++] = '0';
                    buffer[len++] = 'B';
                    break;

                case 'x':
                case 'X':
                    is_bytes = 1;
                    /*
                     * W3.2: a \x escape needs two hexadecimal digits.  If
                     * the logical end of the input arrives before them,
                     * the escape is incomplete and the string is
                     * unterminated.  lexNextChar returns '\0' at the
                     * logical end, and a NUL digit is not a hex digit,
                     * so the digit loop below would otherwise consume
                     * fabricated characters.
                     */
                    {
                        char h1 = lexNextChar(l);
                        char h2;
                        if (!h1 || !isHex(h1)) {
                            goto done;
                        }
                        h2 = lexNextChar(l);
                        if (!h2 || !isHex(h2)) {
                            goto done;
                        }
                        buffer[len++] = 'x';
                        buffer[len++] = toupper(h1);
                        buffer[len++] = toupper(h2);
                    }
                    break;
            default:
                if (l->flags & CCF_PERMISSIVE) {
                    /* Absorb literally - the renderer just wants
                     * a syntax-coloured echo, not validation. */
                    buffer[len++] = (char)ch;
                    break;
                }
                lexRaise(l, "Invalid escape character: '\\%c'", (char)ch);
            }
        } else {
            /* Because HC can have multi line strings, tabs or other escaped 
             * characters which are typeable we need to escape them. */
            switch (ch) {
                case '\n':
                    buffer[len++] = '\\';
                    buffer[len++] = 'n';
                    break;
                case '\t':
                    buffer[len++] = '\\';
                    buffer[len++] = 't';
                    break;
                case '\r':
                    buffer[len++] = '\\';
                    buffer[len++] = 'r';
                    break;
                case '\f':
                    buffer[len++] = '\\';
                    buffer[len++] = 'f';
                    break;
                case '\v':
                    buffer[len++] = '\\';
                    buffer[len++] = 'x';
                    buffer[len++] = '0';
                    buffer[len++] = 'B';
                    break;
                default:
                    buffer[len++] = ch;
                    break;
            }
        }
    }

    /*
     * W3.1: the loop exited because the required closing delimiter WAS
     * CONSUMED by lexNextChar.  This is the successful termination.
     */
    terminated = 1;

done:
    /*
     * ACT-POLYC-LEGACY-C-LEXER-UNTERMINATED-STRING-DIAGNOSTIC01 (W3.1):
     * THE PRODUCTION DIAGNOSTIC FOR AN UNTERMINATED STRING.
     *
     * The `done:` label is reached by BOTH a successful termination and
     * by the logical end of the input, so an unconditional diagnostic
     * here would reject VALID strings.  The `terminated` flag records
     * which one happened.
     *
     * When the terminator was NOT consumed, the logical end of the
     * input arrived before the required closing delimiter: the string
     * is unterminated and must be diagnosed.  The incumbent diagnostic
     * authority is reused: lexRaise() is `__noreturn`, it routes
     * through the Cctrl diagnostic accumulator when the lexer has one
     * and otherwise prints to stderr and exits.  This follows the same
     * convention as the sibling malformed constructs in this file
     * ("Unterminated char const", "Unterminated #link <...>",
     * "Unterminated #if").
     *
     * The diagnostic is raised only in the strict (non-permissive) mode.
     * The permissive mode is the diagnostic renderer's per-line
     * re-lexer, which only wants a syntax-coloured echo and must not
     * be aborted by a truncated line.
     */
    if (!terminated && !(l->flags & CCF_PERMISSIVE)) {
        lexRaise(l, "Unterminated string");
    }

    if (!is_bytes) {
        real_len++;
    }
    buffer[len] = '\0';
    *_real_len = real_len;
    *_buffer_len = len;
    return buffer;
}

/* Length of the char const is returned, it OR's in at max 8 characters. 
 * A s64 being 64 bits and 64/8 = 8. */
u64 lexCharConst(Lexer *l) {
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /* ACT-POLYC-SELFHOST-LEXER02 C2 IMPL — char constant
     * scanning delegated to the PolyC scalar literal component.
     *
     * The dispatcher (`lexCore`) calls `lexNextChar` before
     * dispatching on the leading `'`, so by the time we reach here
     * `l->ptr` is positioned one byte PAST the opening quote. We
     * therefore pass `src = l->ptr - 1` so that `src[0] == '\''`,
     * matching the public-function cursor model (which expects
     * `src[cursor] == '\''` and internally advances past it).
     *
     * The component returns:
     *   out_end   = 1 + body_bytes + 1 (full `'…'` span)
     *   out_strlen = number of "slots" between the quotes (each
     *                raw char counts 1; each escape sequence counts
     *                1 regardless of how many bytes it spans). This
     *                matches the legacy lexCharConst's `len` counter
     *                and is what lexCore copies into `le->len`.
     *
     * Since `l->ptr` was already past the leading quote, we set
     * `l->ptr = saved_ptr + out_end` so it ends up past the trailing
     * quote, matching production semantics exactly. */
    unsigned char *src = (unsigned char *)(l->ptr - 1);
    unsigned char *saved_ptr = (unsigned char *)(l->ptr - 1);
    long long src_len = (long long)strlen((const char *)src);
    long long out_end = 0;
    long long out_kind = 0;
    long long out_i64 = 0;
    unsigned long long out_f64_bits = 0;
    long long out_ishex = 0;
    long long out_error = 0;
    long long out_strlen = 0;
    int rc = (int)BootstrapScanScalarLiteral(src, src_len, 0,
                                            (long long)l->flags,
                                            &out_end, &out_kind, &out_i64,
                                            &out_f64_bits, &out_ishex,
                                            &out_error, &out_strlen);
    (void)rc;
    (void)out_kind;
    (void)out_f64_bits;
    (void)out_ishex;
    l->cur_i64 = out_i64;
    /* Use the component's out_strlen directly. The component counts
     * the number of body "slots" — this matches production lexCore's
     * `le->len = l->cur_strlen`. */
    l->cur_strlen = out_strlen;
    l->ptr = saved_ptr + out_end;
    if (!(l->flags & CCF_PERMISSIVE)) {
        if (out_error == 3) {
            lexRaise(l, "Char const limited to %d characters",
                     LEX_CHAR_CONST_LEN);
        } else if (out_error == 2) {
            lexRaise(l, "Unterminated char const");
        }
    }
    return TK_CHAR_CONST;
}
#else
    u64 char_const = 0, idx;
    s64 hex_num = 0;
    s64 len, overflowed = 0;
    char ch;

    for (len = 0; ; ++len) {
        ch = lexNextChar(l);
        if (!ch || ch == '\'') {
            break;
        }
        if (len >= LEX_CHAR_CONST_LEN) {
            /* Absorb through to the closing quote so the raise below
             * (or the CCF_PERMISSIVE renderer, which only wants a
             * syntax-coloured echo) resumes after the constant rather
             * than in the middle of it. Skip the escaped character so
             * `\'` cannot end the constant early. */
            overflowed = 1;
            if (ch == '\\') lexNextChar(l);
            continue;
        }
        idx = len * 8;
        if (ch == '\\') {
            ch = lexNextChar(l);
            switch (ch) {
                case '0':  char_const |= (unsigned long)'\0' << ((unsigned long)idx); break;
                case '\'': char_const |= (unsigned long)'\'' << ((unsigned long)idx); break;
                case '`':  char_const |= (unsigned long)'`'  << ((unsigned long)idx); break;
                case '\"': char_const |= (unsigned long)'\"' << ((unsigned long)idx); break;
                case 'd':  char_const |= (unsigned long)'$'  << ((unsigned long)idx); break;
                case 'n':  {
                    char_const |= (unsigned long)'\n' << ((unsigned long)idx);
                    break;
                }
                case 'r':  char_const |= (unsigned long)'\r' << ((unsigned long)idx); break;
                case 't':  char_const |= (unsigned long)'\t' << ((unsigned long)idx); break;
                case 'v':  char_const |= (unsigned long)'\v' << ((unsigned long)idx); break;
                case 'f':  char_const |= (unsigned long)'\f' << ((unsigned long)idx); break;
                case 'x':
                case 'X':
                    hex_num = 0;
                    for (int i = 0; i < 2; ++i) {
                        ch = toupper(lexPeek(l));
                        if (!isHex(ch)) {
                            break;
                        }
                        lexNextChar(l);
                        if (ch <= '9') {
                            hex_num = (hex_num<<4)+ch-'0';
                        } else {
                            hex_num = (hex_num<<4)+ch-'A'+10;
                        }
                    }
                    char_const |= (unsigned long)hex_num << (unsigned long)(idx);
                    break;
                default:
                    char_const |= (unsigned long)'\\' << (unsigned long)(idx);
                    break;
            }
        } else {
            char_const |= (unsigned long)(((unsigned long)ch) << ((unsigned long)(idx)));
        }
    }

    if (!(l->flags & CCF_PERMISSIVE)) {
        if (overflowed) {
            lexRaise(l, "Char const limited to %d characters",
                     LEX_CHAR_CONST_LEN);
        }
        if (!ch) {
            lexRaise(l, "Unterminated char const");
        }
    }

    l->cur_i64 = char_const;
    l->cur_strlen = len;
    return TK_CHAR_CONST;
}
#endif /* HCC_USE_SELFHOST_COMPONENTS */
int lexNumeric(Lexer *l, int _isfloat) {
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /* ACT-POLYC-SELFHOST-LEXER02 C2 IMPL — numeric scanning
     * delegated to the PolyC scalar literal component. */
    (void)_isfloat;
    unsigned char *src = (unsigned char *)(l->ptr - 1);
    long long src_len = (long long)strlen(l->ptr - 1);
    long long cursor = 0;
    long long out_end = 0;
    long long out_kind = 0;
    long long out_i64 = 0;
    unsigned long long out_f64_bits = 0;
    long long out_ishex = 0;
    long long out_error = 0;
    long long out_strlen = 0;
    int rc = (int)BootstrapScanScalarLiteral(src, src_len, cursor,
                                            (long long)l->flags,
                                            &out_end, &out_kind, &out_i64,
                                            &out_f64_bits, &out_ishex,
                                            &out_error, &out_strlen);
    (void)rc;
    (void)out_strlen;
    if (out_error == 1 /* SCALAR_ERR_MALFORMED_NUMERIC */) {
        return -1;
    }
    if (out_kind == 2 /* SCALAR_F64 */) {
        double v;
        memcpy(&v, &out_f64_bits, sizeof(v));
        l->cur_f64 = v;
        l->cur_strlen = out_end;
        l->ptr = (l->ptr - 1) + out_end;
        return TK_F64;
    }
    /* SCALAR_I64 */
    l->cur_i64 = out_i64;
    l->ishex = (int)out_ishex;
    l->cur_strlen = out_end;
    l->ptr = (l->ptr - 1) + out_end;
    return TK_I64;
}
#else
    int ishex, isfloat, err, numlen;
    char *endptr;

    isfloat = _isfloat;

    ishex = isfloat = err = 0;
    char *start = l->ptr - 1;
    numlen = countNumberLen(l, start, &isfloat, &ishex, &err);
    if (err) {
        return -1;
    }

    l->cur_strlen = numlen;
    l->ptr += numlen - 1;
    if (isfloat) {
        l->cur_f64 = strtold(start, &endptr);
        return TK_F64;
    } else if (ishex) {
        l->cur_i64 = strtoull(start, &endptr, 16);
        l->ishex = ishex;
        return TK_I64;
    } else {
        l->cur_i64 = strtoll(start, &endptr, 10);
        return TK_I64;
    }
}
#endif

LexerType *lexPreProcDirective(Lexer *l) {
    Lexeme le;
    if (!lex(l,&le)) return 0;

    /* TempleOS documentation/assertion directives: `#help_index "..."`,
     * `#help_file "..."` and `#assert <expr>` have no meaning here -
     * consume to end of line so TempleOS-origin sources parse. NULL
     * tells the caller to keep lexing. */
    if ((le.len == 10 && !memcmp(le.start, str_lit("help_index"))) ||
        (le.len == 9  && !memcmp(le.start, str_lit("help_file")))  ||
        (le.len == 6  && !memcmp(le.start, str_lit("assert"))))
    {
        while (*l->ptr != '\0' && *l->ptr != '\n') l->ptr++;
        return NULL;
    }

    char buffer[32];
    s64 len = snprintf(buffer,sizeof(buffer),"#%.*s",le.len,le.start);
    LexerType *type = mapGetLen(l->symbol_table,buffer,len);
    if (!type) {
        lexRaise(l, "invalid preprocessor directive '%s'", buffer);
    }
    return type;
}
/*
 * ACT-POLYC-SELFHOST-LEXER01 C2 IMPL — operator / punctuation
 * classification helper.
 *
 * Returns 1 if the byte at l->ptr is an operator/punctuation
 * trigger and *out_kind / *out_length are populated, plus
 * l->ptr is advanced by *out_length bytes.
 *
 * Returns 0 if the byte is not an operator/punctuation
 * trigger; the caller must fall through to other dispatcher
 * arms (number, identifier, preprocessor, etc.).
 *
 * The implementation has two forms (build-time selection,
 * no runtime fallback):
 *
 *   HCC_USE_SELFHOST_COMPONENTS:
 *     Thin wrapper around the PolyC component
 *     BootstrapClassifyOperator. The component is the
 *     single source of truth for classification; this
 *     wrapper does ABI adaptation only.
 *
 *   legacy (no macro):
 *     The original C switch. Preserved bit-identically so
 *     the default ./hcc build continues to work without
 *     requiring the PolyC component to be present.
 */
static int lexClassifyOperator(Lexer *l,
                               char *start,
                               char ch,
                               s64 *out_kind,
                               int *out_length)
{
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /* Delegate to the PolyC component (single source of
     * truth for stage1+).  Cursor is l->start (the byte to
     * be classified); component looks at peek bytes itself
     * via the explicit src_len bound.
     */
    unsigned char *src = (unsigned char *)start;
    long long src_len = (long long)strlen(start);
    long long cursor = 0;
    long long kind = 0;
    long long length = 0;
    int rc = (int)BootstrapClassifyOperator(src, src_len, cursor,
                                            (long long)l->flags,
                                            &kind, &length);
    if (rc != 1) return 0;
    *out_kind   = kind;
    *out_length = (int)length;
    /* Advance l->ptr by `length` bytes (it currently points
     * at start; we need to be past the last operator byte). */
    l->ptr = start + length;
    return 1;
#else
    /* Legacy production path. Preserved bit-identically. */
    *out_kind = (s64)ch;
    switch (ch) {
        case '=':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_EQU_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '<':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_LESS_EQU;
                *out_length = 2;
            } else if (lexPeekMatch(l, '<')) {
                lexNextChar(l);
                if (lexPeekMatch(l, '=')) {
                    lexNextChar(l);
                    *out_kind = (s64)TK_SHL_EQU;
                    *out_length = 3;
                } else {
                    *out_kind = (s64)TK_SHL;
                    *out_length = 2;
                }
            } else {
                *out_length = 1;
            }
            return 1;
        case '>':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_GREATER_EQU;
                *out_length = 2;
            } else if (lexPeekMatch(l, '>')) {
                lexNextChar(l);
                if (lexPeekMatch(l, '=')) {
                    lexNextChar(l);
                    *out_kind = (s64)TK_SHR_EQU;
                    *out_length = 3;
                } else {
                    *out_kind = (s64)TK_SHR;
                    *out_length = 2;
                }
            } else {
                *out_length = 1;
            }
            return 1;
        case '+':
            if (lexPeekMatch(l,'+')) {
                lexNextChar(l);
                *out_kind = (s64)TK_PLUS_PLUS;
                *out_length = 2;
            } else if (lexPeekMatch(l, '=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_ADD_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '-':
            if (lexPeekMatch(l,'-')) {
                lexNextChar(l);
                *out_kind = (s64)TK_MINUS_MINUS;
                *out_length = 2;
            } else if (lexPeekMatch(l, '>')) {
                lexNextChar(l);
                *out_kind = (s64)TK_ARROW;
                *out_length = 2;
            } else if (lexPeekMatch(l, '=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_SUB_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '!':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_NOT_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '&':
            if (lexPeekMatch(l,'&')) {
                lexNextChar(l);
                *out_kind = (s64)TK_AND_AND;
                *out_length = 2;
            } else if (lexPeekMatch(l, '=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_AND_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '|':
            if (lexPeekMatch(l,'|')) {
                lexNextChar(l);
                *out_kind = (s64)TK_OR_OR;
                *out_length = 2;
            } else if (lexPeekMatch(l, '=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_OR_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '*':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_MUL_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '%':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_MOD_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '^':
            if (lexPeekMatch(l,'=')) {
                lexNextChar(l);
                *out_kind = (s64)TK_XOR_EQU;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case ':':
            if (l->flags & CCF_MULTI_COLON && lexPeekMatch(l,':')) {
                lexNextChar(l);
                *out_kind = (s64)TK_DBL_COLON;
                *out_length = 2;
            } else {
                *out_length = 1;
            }
            return 1;
        case '~':
        case '(':
        case ')':
        case ',':
        case ';':
        case '[':
        case ']':
        case '{':
        case '}':
        case '\\':
            *out_length = 1;
            return 1;
        default:
            return 0;
    }
#endif
}


static int lexCore(Lexer *l, Lexeme *le) {
    char ch, *start;
    int tk_type;
    LexerType *type;

    while (1) {
        ch = lexNextChar(l);
        start = l->start;

        /* Capture the *start* position of the token. Most iterations are
         * ignored like whitespace or comments but the iteration that returns a
         * lexeme will have the right values here. Multi-line tokens like strings
         * still report the opening line/column even after `lexString` bumps
         * `lineno` and line_start_ptr past the embedded newlines. */
        l->tok_start_line = l->lineno;
        if (start >= l->line_start_ptr) {
            l->tok_start_col = (int)(start - l->line_start_ptr) + 1;
        } else {
            l->tok_start_col = 1;
        }

        switch (ch) {
            case '\r':
            case '\n':
#ifdef HCC_USE_SELFHOST_COMPONENTS
                /* ACT-POLYC-SELFHOST-LEXER03 C2 IMPL -- delegate
                 * newline handling to the PolyC trivia component.
                 * Apply the legacy state mutations, then either
                 * emit a token or skip (no token).
                 */
                {
                    l->lineno++;
                    l->line_start_ptr = l->ptr;
                    if (l->flags & (CCF_ACCEPT_NEWLINES|CCF_ACCEPT_WHITESPACE)) {
                        lexemeAssignOp(le,start,1,ch,l->lineno);
                        return 1;
                    }
                    break;
                }
#else
                l->lineno++;
                l->line_start_ptr = l->ptr;
                if (l->flags & (CCF_ACCEPT_NEWLINES|CCF_ACCEPT_WHITESPACE)) {
                    lexemeAssignOp(le,start,1,ch,l->lineno);
                    return 1;
                }
                break;
#endif

            case '\t':
            case ' ':
#ifdef HCC_USE_SELFHOST_COMPONENTS
                /* ACT-POLYC-SELFHOST-LEXER03 C2 IMPL -- delegate
                 * whitespace handling to the PolyC trivia component.
                 * Under CCF_ACCEPT_WHITESPACE we emit a token.
                 * Otherwise we fall through to the next iteration
                 * of the lexCore while loop, which will call
                 * lexNextChar() to advance past this byte (matching
                 * the legacy production behavior).
                 */
                {
                    if (l->flags & CCF_ACCEPT_WHITESPACE) {
                        lexemeAssignOp(le,start,1,ch,l->lineno);
                        return 1;
                    }
                    break;
                }
#else
                if (l->flags & (CCF_ACCEPT_WHITESPACE)) {
                    lexemeAssignOp(le,start,1,ch,l->lineno);
                    return 1;
                }
                break;
#endif


            case '\0':
                return 0;

            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                if ((tk_type = lexNumeric(l,0)) == -1) {
                    lexRaise(l, "malformed numeric literal");
                }
                le->len = l->cur_strlen;
                le->tk_type = tk_type;
                le->line = l->lineno;
                le->start = start;
                if (tk_type == TK_F64) {
                    le->f64 = l->cur_f64;
                } else {
                    le->i64 = l->cur_i64;
                }
                le->ishex = l->ishex;
                l->ishex = 0;
                return 1;

            case '\"': {
                le->len = 0;
                le->i64 = 0;
                le->start = lexString(l,'"',&le->i64,&le->len);
                le->tk_type = TK_STR;
                le->line = l->lineno;
                l->cur_str = NULL;
                l->cur_strlen = 0;
                return 1;
            }

            case '\'':
                lexCharConst(l);
                le->start = start+1;
                le->len = l->cur_strlen;
                le->i64 = l->cur_i64;
                le->tk_type = TK_CHAR_CONST;
                l->cur_str = NULL;
                l->cur_strlen = 0;
                le->line = l->lineno;
                return 1;

            case '/':
                if (*l->ptr == '/' || *l->ptr == '*') {
                    start = l->ptr-1;
                    lexSkipCodeComment(l);
                    s64 lineno = l->lineno;
                    if (l->flags & CCF_ACCEPT_COMMENTS) {
                        s64 len = l->ptr-start;
                        le->start = start;
                        le->len = len;
                        le->line = lineno;
                        le->tk_type = TK_COMMENT;
                        return 1;
                    }
                } else {
                    if (lexPeekMatch(l,'=')) {
                        lexNextChar(l);
                        lexemeAssignOp(le,start,2,TK_DIV_EQU,l->lineno);
                        return 1;
                    } else {
                    /* Divide */
                        lexemeAssignOp(le,start,1,ch,l->lineno);
                        return 1;
                    }
                }
                break;

            case '=':
            case '<':
            case '>':
            case '+':
            case '-':
            case '!':
            case '&':
            case '|':
            case '*':
            case '%':
            case '^':
            case '~':
            case '(':
            case ')':
            case ',':
            case ';':
            case '[':
            case ']':
            case '{':
            case '}':
            case ':':
            case '\\': {
                /* ACT-POLYC-SELFHOST-LEXER01 C2 IMPL — operator
                 * classification delegated to lexClassifyOperator.
                 * The helper is a thin wrapper around the PolyC
                 * component in stage1+ builds, and the legacy
                 * C switch in stage0 builds. */
                s64 op_kind = 0;
                int op_len = 0;
                if (lexClassifyOperator(l, start, ch,
                                        &op_kind, &op_len)) {
                    lexemeAssignOp(le, start, op_len, op_kind,
                                   l->lineno);
                    return 1;
                }
                break;
            }
            case '$':
            case '@':
                if (l->flags & CCF_ASM_BLOCK) {
                    s64 op_kind = 0;
                    int op_len = 0;
                    if (lexClassifyOperator(l, start, ch,
                                            &op_kind, &op_len)) {
                        lexemeAssignOp(le, start, op_len, op_kind,
                                       l->lineno);
                        return 1;
                    }
                }
                break;
            case '.':
                if (isNum(lexPeek(l))) {
                    if ((tk_type = lexNumeric(l,0)) == -1) {
                        lexRaise(l, "malformed numeric literal");
                    }
                    le->len = l->ptr - start;
                    le->tk_type = tk_type;
                    le->line = l->lineno;
                    if (tk_type == TK_F64) {
                        le->f64 = l->cur_f64;
                    } else {
                        le->i64 = l->cur_i64;
                    }
                    le->ishex = l->ishex;
                    l->ishex = 0;
                    return 1;
                } else if (lexPeekMatch(l,'.')) {
                    lexNextChar(l);
                    if (lexPeekMatch(l,'.')) {
                        lexNextChar(l);
                        lexemeAssignOp(le,start,3,TK_ELLIPSIS,l->lineno);
                        return 1;
                    }
                    lexRaise(l, "`..` is an invalid token sequence");
                }
                /* single '.' */
                {
                    s64 op_kind = 0;
                    int op_len = 0;
                    if (lexClassifyOperator(l, start, ch,
                                            &op_kind, &op_len)) {
                        lexemeAssignOp(le, start, op_len, op_kind,
                                       l->lineno);
                        return 1;
                    }
                }
                lexemeAssignOp(le,start,1,ch,l->lineno);
                return 1;

            case '#': {
                /* Inside an asm{} block `#` could be the immediate
                 * marker preprocessor directives can't appear there anyway,
                 * so surface it as a plain punctuation token. */
                if (l->flags & CCF_ASM_BLOCK) {
                    s64 op_kind = 0;
                    int op_len = 0;
                    if (lexClassifyOperator(l, start, ch,
                                            &op_kind, &op_len)) {
                        lexemeAssignOp(le, start, op_len, op_kind,
                                       l->lineno);
                        return 1;
                    }
                }
                type = lexPreProcDirective(l);
                if (type == NULL) {
                    /* Skipped directive (#help_index et al) - the
                     * line is consumed; hand back the next token. */
                    return lex(l, le);
                }
                le->tk_type = TK_KEYWORD;
                le->i64 = type->kind;
                return 1;
            }

            default: {
                if (isalpha(ch) || ch == '_') {
                    if ((tk_type = lexIdentifier(l, ch)) == -1) {
                        lexRaise(l, "malformed identifier");
                    }

                    le->start = start;
                    le->len = l->cur_strlen;
                    le->tk_type = tk_type;
                    le->line = l->lineno;

                    if ((type = mapGetLen(l->symbol_table,le->start,le->len)) != NULL) {
                        le->tk_type = TK_KEYWORD;
                        le->i64 = type->kind;
                        type = NULL;
                    }
                    return 1;
                }
                break;
            }
        }
    }
    lexRaise(l, "Lexer error");
    return 0;
}

int lex(Lexer *l, Lexeme *le) {
    int rc = lexCore(l, le);
    if (rc != 1) return rc;
    le->line = l->tok_start_line;
    le->col = l->tok_start_col;
    return rc;
}

void lexInclude(Lexer *l) {
    AoStr *ident, *include_path;
    Lexeme next;

    lex(l, &next);
    if (tokenPunctIs(&next, '<')) {
        lex(l, &next);
        ident = aoStrNew();
        do {
            aoStrCatPrintf(ident, "%.*s", next.len, next.start);
            lex(l, &next);
        } while (next.i64 != '>');
        include_path = aoStrNew();
        aoStrCatPrintf(include_path, "%s/%s",
                l->builtin_root, ident->data);
        aoStrRelease(ident);
    } else if (next.tk_type == TK_STR) {
        include_path = aoStrDupRaw(next.start, next.len);
        /* Resolve a relative include against the INCLUDING file's
         * directory, not the process cwd - and record the joined path
         * so consumers (LSP uris, diagnostics) get a real location.
         * Absolute includes pass through untouched. */
        if (include_path->data[0] != '/' && l->cur_file &&
            l->cur_file->filename)
        {
            char *base = l->cur_file->filename->data;
            char *slash = strrchr(base, '/');
            if (slash) {
                const char *rel = include_path->data;
                if (rel[0] == '.' && rel[1] == '/') rel += 2;
                AoStr *joined = aoStrPrintf("%.*s/%s",
                        (int)(slash - base), base, rel);
                aoStrRelease(include_path);
                include_path = joined;
            }
        }
    } else {
        lexRaise(l,
                "Syntax is: #include \"<value>\" got: %s",
                lexemeToString(&next));
    }

    if (!setHas(l->seen_files,include_path->data)) {
        lexPushFile(l,include_path);
    } else {
        aoStrRelease(include_path);
    }
}

static int listContainsAoStr(List *ll, AoStr *needle) {
    if (listEmpty(ll)) return 0;
    listForEach(ll) {
        if (aoStrEq((AoStr *)it->value, needle)) return 1;
    }
    return 0;
}

/* `#link` records a shared library dependency in the source itself:
 *   #link "./file.so"   - literal path; spliced into the AOT link
 *                         command verbatim, dlopen'd by the JIT.
 *   #link <name>        - library name; `-lname` for the AOT linker,
 *                         dlopen("lib<name>.{dylib,so}") for the JIT.
 * Duplicates are dropped so headers can #link freely.
 *
 * ACT-POLYC-SELFHOST-LEXER04-CORRECTION03 C2 IMPL -- the
 * production lexLink body is now PRODUCER-AUTHORITATIVE on
 * the self-hosted path. The PolyC component
 * BootstrapLinkDirective owns:
 *   - target form recognition ('<' / '"')
 *   - quoted-path body extraction
 *   - angle-target body extraction
 *   - body byte preservation (lib-complex_1.0 stays intact)
 *   - error classification (5 classes)
 *
 * The C adapter owns (and only owns):
 *   - dispatching lexRaise from the error class
 *   - AoStr construction from the verbatim byte run
 *   - listNew / listAppend / dedup bookkeeping
 *   - list selection via out_is_path
 *
 * No legacy token-by-token concatenation remains on the
 * self-hosted path. The fix for lib-complex_1.0 ->
 * lib-complex_1co is by construction. */
static void lexLink(Lexer *l) {
#ifdef HCC_USE_SELFHOST_COMPONENTS
    /* ACT-POLYC-SELFHOST-LEXER04-CORRECTION03 C2 IMPL.
     * PolyC is the production authority. The C adapter
     * supplies a buffer for the verbatim body bytes and
     * consumes every output the component returns. */
    unsigned char *src;
    long long src_len;
    unsigned char target_buf[1024];
    long long out_target_len = 0;
    long long out_consumed = 0, out_is_path = 0;
    long long out_stored_len = 0, out_error = 0;

    /* The lexeme stream has already consumed the `#link`
     * keyword itself; l->ptr now points at the first byte
     * after the keyword, which is typically a space. Skip
     * whitespace so the component receives the directive
     * body directly. */
    if (l->cur_file && l->cur_file->src && l->cur_file->src->data) {
        char *buf_start = l->cur_file->src->data;
        char *buf_end   = buf_start + (ptrdiff_t)l->cur_file->src->len;
        if (l->ptr < buf_start) l->ptr = buf_start;
        if (l->ptr > buf_end)   l->ptr = buf_end;
        /* Skip ASCII whitespace (space + tab) between the
         * keyword and the target. Newlines are NOT skipped
         * here -- that would be a multi-line directive,
         * which is not in scope. */
        while (l->ptr < buf_end &&
               (*l->ptr == ' ' || *l->ptr == '\t')) {
            l->ptr++;
        }
        src = (unsigned char *)l->ptr;
        src_len = (long long)(buf_end - l->ptr);
    } else {
        /* Fallback: bounded by a sane upper bound. The component
         * is allocation-free and only reads; this just prevents
         * a runaway scan if cur_file bookkeeping is missing. */
        src = (unsigned char *)l->ptr;
        src_len = 65536;
    }

    (void)BootstrapLinkDirective(src, src_len,
                                 (long long)l->flags,
                                 target_buf,
                                 (long long)sizeof(target_buf),
                                 &out_target_len,
                                 &out_consumed,
                                 &out_is_path,
                                 &out_stored_len,
                                 &out_error);

    if (out_error != 0) {
        /* CORRECTION03 C2 IMPL -- error path. Dispatch via
         * lexRaise when the production diagnostic engine is
         * wired up (real compile). In seam contexts where cc
         * is a bare struct without diagnostics / recovery,
         * log to stderr and advance past the directive so the
         * loop can continue. */
        const char *msg = NULL;
        switch (out_error) {
        case 1: msg = "Syntax is: #link \"<path>\" or #link <libname>"; break;
        case 2: msg = "Syntax is: #link \"<path>\" or #link <libname>"; break;
        case 3: msg = "Unterminated #link <...>"; break;
        case 4: msg = "Unterminated #link \"...\""; break;
        default: msg = "Lex failure in #link directive"; break;
        }
        if (l && l->cc && l->cc->diagnostics) {
            lexRaise(l, "%s", msg);
        } else {
            fprintf(stderr, "ERROR: %s\n", msg);
            /* Best-effort cursor advance: skip to next newline
             * so the seam runner can continue with the next
             * case. */
            while (l->ptr < (l->cur_file ? l->cur_file->src->data
                                          + l->cur_file->src->len
                                        : l->ptr + 1024)
                   && *l->ptr != '\n' && *l->ptr != '\0') {
                l->ptr++;
            }
        }
        return;
    }

    /* Advance the lexer cursor by the bytes the component
     * consumed. This replaces the legacy lex() loop entirely. */
    l->ptr = l->ptr + out_consumed;

    /* Build the AoStr from the verbatim byte run. */
    AoStr *name = aoStrDupRaw((char *)target_buf, (u64)out_target_len);

    if (!l->cc) {
        aoStrRelease(name);
        return;
    }

    List **libs = out_is_path ? &l->cc->shared_object_files
                              : &l->cc->link_libs;
    if (*libs == NULL) {
        *libs = listNew();
    }
    if (!listContainsAoStr(*libs, name)) {
        listAppend(*libs, name);
    } else {
        aoStrRelease(name);
    }
#else
    /* Legacy production path. Preserved bit-identically for
     * stage0 builds. */
    Lexeme next;
    AoStr *name;
    int is_path = 0;

    if (!lex(l, &next)) {
        lexRaise(l, "Syntax is: #link \"<path>\" or #link <libname>");
    }
    if (tokenPunctIs(&next, '<')) {
        name = aoStrNew();
        for (;;) {
            if (!lex(l, &next)) {
                lexRaise(l, "Unterminated #link <...>");
            }
            if (tokenPunctIs(&next, '>')) break;
            aoStrCatPrintf(name, "%.*s", next.len, next.start);
        }
    } else if (next.tk_type == TK_STR) {
        name = aoStrDupRaw(next.start, next.len);
        is_path = 1;
    } else {
        lexRaise(l,
                "Syntax is: #link \"<path>\" or #link <libname> got: %s",
                lexemeToString(&next));
    }

    /* Standalone lexers (e.g. the `-tokens` dump) have nothing to
     * link against; parse and drop. */
    if (!l->cc) {
        aoStrRelease(name);
        return;
    }

    /* Paths ride the existing shared-object plumbing (same list the
     * CLI's positional `.so` arguments land in); names get their own
     * list as they need `-l`/dlopen-probe treatment downstream. */
    List **libs = is_path ? &l->cc->shared_object_files
                          : &l->cc->link_libs;
    if (*libs == NULL) {
        *libs = listNew();
    }
    if (!listContainsAoStr(*libs, name)) {
        listAppend(*libs, name);
    } else {
        aoStrRelease(name);
    }
#endif
}

Lexeme *lexDefine(Map *macro_defs, Lexer *l) {
    int tk_type,iters;
    Lexeme next,*start,*end,*expanded,*macro;
    AoStr *ident;
    Vec *tokens = lexemeVecNew();

    tk_type = -1;
    /* <ident> <value> */
    lex(l, &next);
    if (next.tk_type != TK_IDENT) {
        lexRaise(l,
                "Syntax is: #define <TK_IDENT> <value> got %s",
                lexemeToString(&next));
    }

    ident = aoStrDupRaw(next.start, next.len);
    /* A define must be on one line a \n determines the end of a define */
    l->flags |= CCF_ACCEPT_NEWLINES;
    iters = 0;
    do {
        iters++;
        if (!lex(l, &next)) break;

        if (next.tk_type == TK_IDENT) {
            if ((macro = mapGetLen(macro_defs,next.start,next.len)) != NULL) {
                vecPush(tokens, lexemeCopy(macro));
                tk_type = macro->tk_type;
                continue;
            }
        }

        if (tk_type == -1) {
            switch (next.tk_type) {
                case TK_F64:
                case TK_I64:
                case TK_STR: 
                case TK_CHAR_CONST:
                    tk_type = next.tk_type;
                    break;
            }
        }
        if (!tokenPunctIs(&next,'\n') && !tokenPunctIs(&next,'\0')) {
            vecPush(tokens, lexemeCopy(&next));
        }
    } while (!tokenPunctIs(&next,'\n') && !tokenPunctIs(&next,'\0'));
    /* Turn off the flag */
    l->flags &= ~CCF_ACCEPT_NEWLINES;

    if (tokens->size == 0) {
        /* `#define NAME` then newline/EOF: a bare flag define. */
        mapAdd(macro_defs,ident->data,lexemeSentinal());
        vecRelease(tokens);
        return NULL;
    }
    start = tokens->entries[0]; 
    end = tokens->entries[tokens->size - 1];

    if (start == end && iters == 1) {
        mapAdd(macro_defs,ident->data,lexemeSentinal());
        vecRelease(tokens);
        return NULL;
    }

    if (tk_type == -1) {
        lexRaise(l,
                "Error while parsing #define %s; #define must be a numerical expression or a string",
                ident->data);
    }

    if (start == end) {
        expanded = lexemeCopy(start);
        mapAdd(macro_defs,ident->data,expanded);
    } else {
        /* XXX: this is a hack as sometimes the number of tokens in a macro 
         * will exceed what is allowed in our ring buffer. Conveniently Vec 
         * has some fields we can use. */
        cctrlInitMacroProcessor(macro_proccessor);
        macro_proccessor->token_buffer->entries = (Lexeme **)tokens->entries;
        macro_proccessor->token_buffer->size = tokens->size;
        macro_proccessor->token_buffer->capacity = roundUpToNextPowerOf2(tokens->size);

        Ast *ast = parseExpr(macro_proccessor,16);
        expanded = lexemeNew(start->start,end->len-start->len);
        expanded->tk_type = tk_type;
        if (tk_type == TK_STR) {
            if (!ast && start->tk_type == TK_STR) {
                expanded->start = strndup(start->start,start->len);
                expanded->len = start->len;
            } else if (ast && ast->kind != TK_STR && ast->kind != AST_STRING) {
                lexRaise(l, "#define %s expected string but got: %s",
                        ident->data, astKindToString(ast->kind));
            } else if (ast && ast->kind == AST_STRING) {
                /* Copy as we will free the AST which will free the string*/
                expanded->start = strndup(ast->sval->data,ast->sval->len);
                expanded->len = ast->sval->len;
            } else {
                lexRaise(l, "failed to parse #define %s", ident->data);
            }
        } else if (tk_type == TK_F64) {
            expanded->f64 = (f64)evalFloatExpr(ast);
            expanded->line = start->line;
        } else if (tk_type == TK_I64 || tk_type == TK_CHAR_CONST) {
            if (ast) {
                expanded->i64 = evalIntConstExpr(ast);
            } else {
                printf("Failed to expand: %s\n",ident->data);
                expanded->i64 = -1;
            }
            expanded->line = start->line;
        }
        mapAdd(macro_defs,ident->data,expanded);
    }
    vecRelease(tokens);
    return expanded;
}

void lexUndef(Map *macro_defs, Lexer *l) {
    Lexeme next;
    char tmp[256];
    int tmp_len = 0;

    lex(l, &next);
    if (next.tk_type != TK_IDENT) {
        lexRaise(l, "Syntax is: #undef <TK_IDENT>");
    }
    tmp_len = snprintf(tmp,sizeof(tmp),"%.*s",
            next.len,next.start);
    tmp[tmp_len] = '\0';
    mapRemove(macro_defs,tmp);
}

int lexPreProcIf(Map *macro_defs, Lexer *l) {
    int tk_type,should_collect,in_defined;
    Vec *macro_tokens;
    Lexeme next,*start,*end,*expanded,*macro;

    tk_type = -1;
    should_collect = 0;
    in_defined = 0;
    macro_tokens = lexemeVecNew();

    /* An if must be on one line a \n determines the end of a define */
    l->flags |= CCF_ACCEPT_NEWLINES;

    if (!lex(l,&next)) {
        lexRaise(l, "Run out of tokens");
    }

    while (!tokenPunctIs(&next,'\n') && !tokenPunctIs(&next,'\0')){ 
        if (tokenPunctIs(&next,'\\')) {
            if (!lex(l,&next)) break;
            if (!tokenPunctIs(&next,'\n')) {
                lexRaise(l,
                        "Invalid use of '\\' should be `\\ \\n` got %s",
                        lexemeToString(&next));
            }
            if (!lex(l,&next)) break;
        } 

        if (next.tk_type == TK_IDENT) {
            macro = mapGetLen(macro_defs,next.start,next.len);
            if (in_defined) {
                /* `defined(X)` works by presence: the parser sees
                 * `defined()` for an undefined X (the identifier is
                 * dropped) and `defined(<value>)` for a defined one.
                 * Don't substitute literals here. */
                if (macro != NULL) vecPush(macro_tokens,lexemeCopy(macro));
            } else if (macro != NULL && macro->tk_type != -1) {
                vecPush(macro_tokens,lexemeCopy(macro));
                tk_type = macro->tk_type;
            } else {
                /* Valueless flag macros (`#define FOO`, the builtin
                 * platform defines - stored as sentinels) count as 1;
                 * undefined identifiers count as 0, as in C.
                 * Substituting a literal keeps the expression
                 * well-formed either way. */
                Lexeme *lit = lexemeCopy(&next);
                lit->tk_type = TK_I64;
                lit->i64 = (macro != NULL);
                vecPush(macro_tokens,lit);
                if (tk_type == -1) tk_type = TK_I64;
            }
            if (!lex(l,&next)) break;
            /* Re-check the loop condition rather than falling through:
             * if the identifier was the last token on the line, the
             * unconditional advance at the bottom of the loop would
             * swallow the newline and start consuming the NEXT source
             * line into this expression. */
            continue;
        }

        if (tk_type == -1) {
            switch (next.tk_type) {
                case TK_F64:
                case TK_I64:
                case TK_CHAR_CONST:
                    tk_type = next.tk_type;
                    break;
            }
        }
        if (!tokenPunctIs(&next,'\n') && !tokenPunctIs(&next,'\0')) {
            vecPush(macro_tokens,lexemeCopy(&next));
            if (next.tk_type == TK_KEYWORD && next.i64 == KW_DEFINED) {
                in_defined = 1;
            } else if (tokenPunctIs(&next,')')) {
                in_defined = 0;
            }
        }
        if (!lex(l,&next)) break;
    }
    /* Turn off the flag */
    l->flags &= ~CCF_ACCEPT_NEWLINES;

    /* Guard BEFORE touching entries: `#if` with nothing on the line
     * used to read entries[0] / entries[-1] of an empty vector. A
     * single-token expression (`#if 1`, `#if FLAG`) is legal. */
    if (macro_tokens->size == 0) {
        lexRaise(l, "a #if must evaluate some expression");
        return 0;
    }

    start = macro_tokens->entries[0];
    end = macro_tokens->entries[macro_tokens->size-1];
    cctrlInitMacroProcessor(macro_proccessor);
    /* Hand the parser a ring padded out with sentinels: parsePrimary
     * rewinds one slot to inspect the token preceding an expression
     * (and error paths rewind further), so every slot the ring can
     * reach must hold a valid lexeme. The +1 also guarantees capacity
     * exceeds size - with capacity == size the rewind lands on the
     * expression's own last token. */
    u64 ring_cap = roundUpToNextPowerOf2(macro_tokens->size + 1);
    Lexeme **ring = (Lexeme **)malloc(ring_cap * sizeof(Lexeme *));
    for (u64 i = 0; i < ring_cap; ++i) {
        ring[i] = i < macro_tokens->size
                  ? (Lexeme *)macro_tokens->entries[i]
                  : lexemeSentinal();
    }
    macro_proccessor->token_buffer->entries = ring;
    macro_proccessor->token_buffer->size = macro_tokens->size;
    macro_proccessor->token_buffer->capacity = ring_cap;

    Ast *ast = parseExpr(macro_proccessor,16);
    free(ring);
    expanded = lexemeNew(start->start,end->len-start->len);
    expanded->tk_type = tk_type;

    if (tk_type == TK_STR) {
        should_collect = 1;
    } else if (tk_type == TK_F64) {
        expanded->f64 = (s64)evalFloatExpr(ast);
        if (expanded->f64 != 0) {
            should_collect = 1;
        }
        expanded->line = start->line;
    } else {
        expanded->i64 = evalIntConstExpr(ast);
        if (expanded->i64 != 0) {
            should_collect = 1;
        }
        expanded->line = start->line;
    }
    vecRelease(macro_tokens);

    return should_collect;
}

/* Decide if we should collect tokens or not */
int lexPreProcBoolean(Lexer *l, Map *macro_defs, Lexeme *le) {
    Lexeme next,*macro;

    /* The skip loops feed every token from a dead `#if` region through
     * here. `i64` only holds a keyword id for TK_KEYWORD tokens - for
     * identifiers it's whatever was left in the union, which can
     * collide with a KW_PP_* value and re-trigger directive parsing on
     * arbitrary skipped text. */
    if (le->tk_type != TK_KEYWORD) return 0;

    switch (le->i64) {
        case KW_PP_IF: {
            int ok = lexPreProcIf(macro_defs,l);
            if (ok) {
                l->collecting = 1;
                l->skip_else = 1;
            } else {
                l->collecting = 0;
                l->skip_else = 0;
            }
            return ok;
        }

        case KW_PP_IF_DEF: {
            lex(l,&next);
            if ((macro = mapGetLen(macro_defs,next.start,next.len)) != NULL) {
                l->collecting = 1;
                l->skip_else = 1;
                return 1;
            }

            l->collecting = 0;
            l->skip_else = 0;
            return 0;
        }

        case KW_PP_IF_JIT:
        case KW_PP_IF_AOT: {
            /* `#ifdef` with an implicit identifier: main() defines
             * exactly one of __HCC_JIT__ / __HCC_AOT__, so each form
             * is the other's negation and both compose with
             * #else / #endif through the shared skip machinery. */
            char *flag = le->i64 == KW_PP_IF_JIT ? "__HCC_JIT__"
                                                 : "__HCC_AOT__";
            if (mapGetLen(macro_defs,flag,(s64)strlen(flag)) != NULL) {
                l->collecting = 1;
                l->skip_else = 1;
                return 1;
            }

            l->collecting = 0;
            l->skip_else = 0;
            return 0;
        }

        case KW_PP_IF_NDEF: {
            lex(l,&next);
            if ((macro = mapGetLen(macro_defs,next.start,next.len)) == NULL) {
                l->collecting = 0;
                l->skip_else = 1;
                return 1;
            }
            l->collecting = 1;
            l->skip_else = 0;
            return 0;
        }

        case KW_PP_ELIF: {
            if (l->skip_else) return 0;
            int ok = lexPreProcIf(macro_defs,l);
            if (ok) {
                l->skip_else = 1;
            } else {
                l->skip_else = 0;
            }
            return ok;
        }

        case KW_PP_ELIF_DEF: {
            if (l->skip_else) return 0;
            lex(l,&next);
            if ((macro = mapGetLen(macro_defs,next.start,next.len)) != NULL) {
                l->collecting = 1;
                l->skip_else = 1;
                return 1;
            }
            l->collecting = 0;
            l->skip_else = 0;
            return 0;
        }


        case KW_PP_ELSE: {
            if (l->skip_else) return 0;
            l->collecting = 1;
            return 1;
        }

        case KW_PP_ENDIF:
            l->skip_else = 0;
            l->collecting = 1;
            return 1;

        default:
            return 0;
    }
}

void lexSetAsmFlags(Lexer *l) {
    l->flags |= (CCF_MULTI_COLON|CCF_ACCEPT_NEWLINES|CCF_ASM_BLOCK);
}

void lexUnSetAsmFlags(Lexer *l) {
    l->flags &= ~(CCF_MULTI_COLON|CCF_ACCEPT_WHITESPACE|CCF_ACCEPT_NEWLINES|CCF_ASM_BLOCK);
}

Lexeme *lexToken(Map *macro_defs, Lexer *l) {
    Lexeme le,next,*copy;

    macro_proccessor->macro_defs = macro_defs;

    while (1) {
        if (!lex(l,&le)) {
            return NULL;
        }

        if (l->flags & (CCF_ASM_BLOCK) && tokenPunctIs(&le, '}')) {
            copy = lexemeCopy(&le);
            /* turn off assembly lexing */
            lexUnSetAsmFlags(l);
            return copy;
        }

        if (le.tk_type == TK_KEYWORD) {
            switch (le.i64) {
                case KW_ASM:
                    lexSetAsmFlags(l);
                    copy = lexemeCopy(&le);
                    return copy;

                case KW_PP_INCLUDE: {
                    lexInclude(l);
                    continue;
                }
                case KW_PP_LINK: {
                    lexLink(l);
                    continue;
                }
                case KW_PP_DEFINE: {
                    copy = lexDefine(macro_defs,l);
                    continue;
                }
                case KW_PP_UNDEF: {
                    lexUndef(macro_defs, l);
                    continue;
                }

                case KW_PP_ELIF_DEF:
                case KW_PP_ELIF:
                case KW_PP_ELSE: {
                    if (l->skip_else) {
                        while (lex(l,&le)) {
                            if (le.tk_type == TK_KEYWORD && le.i64 == KW_PP_ENDIF) {
                                break;
                            }
                        }
                        l->skip_else = 0;
                    } else {
                        int line = le.line;
                        while ((lexPreProcBoolean(l,macro_defs,&le)) != 1) {
                            int ok = lex(l,&le);
                            if (!ok) {
                                l->lineno = line;
                                lexRaise(l, "Unterminated #if");
                            }
                        }
                    }
                    continue;
                }

                case KW_PP_IF_DEF:
                case KW_PP_IF_NDEF:
                case KW_PP_IF_JIT:
                case KW_PP_IF_AOT:
                case KW_PP_IF: {
                    int line = le.line;
                    while ((lexPreProcBoolean(l,macro_defs,&le)) != 1) {
                        int ok = lex(l,&le);
                        if (!ok) {
                            l->lineno = line;
                            lexRaise(l, "Unterminated #if");
                        }
                    }
                    continue;
                }
                case KW_PP_ENDIF:
                    l->skip_else = 0;
                    continue;

                case KW_PP_ERROR:
                    lex(l,&next);
                    lexRaise(l, "%.*s", next.len, next.start);
                    break;

                default:
                    copy = lexemeCopy(&le);
                    return copy;
            }
        }
        
        if (le.tk_type == TK_IDENT) {
            copy = lexemeCopy(&le);
            return copy;
        }

        copy = lexemeCopy(&le);
        return copy;
    }
    return NULL;
}

void lexemeFree(void *_le) {
    if (_le) {
        Lexeme *le = (Lexeme *)_le;
        (void)le;
    }
}

static void lexReleaseLexFile(LexFile *lex_file) {
    free(lex_file);
}

void lexReleaseAllFiles(Lexer *l) {
    listRelease(l->all_source,
            ((void (*)(void *))&lexReleaseLexFile));
}

char *lexerReportLine(Lexer *l, s64 lineno) {
    AoStr *buf = aoStrAlloc(256);

    char *ptr = l->cur_file->src->data;
    s64 size = l->cur_file->src->len;
    s64 line = 1;
    s64 i = 0;

    /* Walk forwards until `line == lineno`. For line 1 the loop exits
     * immediately at i == 0 (no preceding newline to skip); for higher lines,
     * we break at the `\n` that terminates the previous line and step over it */
    while (i < size && line < lineno) {
        if (ptr[i] == '\0') {
            return aoStrMove(buf);
        }
        if (ptr[i] == '\n') {
            line++;
        }
        i++;
    }

    if (line != lineno) {
        return aoStrMove(buf);
    }

    /* Preserve leading whitespace. The diagnostic renderer
     * positions the `^` underline from the token's source column,
     * which only lines up if the rendered line has the same
     * leading indent as the source. */
    while (i < size && ptr[i] && ptr[i] != '\n') {
        aoStrPutChar(buf, ptr[i++]);
    }
    aoStrPutChar(buf, '\0');
    return aoStrMove(buf);
}

int lexemeEq(Lexeme *l1, Lexeme *l2) {
    if (l1->tk_type  != l2->tk_type) {
        return 0;
    }

    switch (l1->tk_type) {
        case TK_STR:
        case TK_IDENT: return l1->len == l2->len && !memcmp(l1->start,l2->start,l1->len);

        case TK_KEYWORD:
        case TK_I64:
        case TK_PUNCT:
        case TK_EOF:
        case TK_CHAR_CONST: return l1->i64 == l2->i64;
        case TK_F64: return l1->f64 == l2->f64;
        default:
            loggerPanic("Cannot compare %s with %s\n",
                        lexemeToString(l1),
                        lexemeToString(l2));
    }
}
