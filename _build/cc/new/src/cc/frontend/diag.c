// Messages, worded the way gcc words them: what people have read or looked up about its errors helps here, too.
#include "../../config.h"
#include "diag.h"

#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expr.h"
#include "fe_misc.h"
#include "initializer.h"
#include "lexer.h"
#include "table.h"
#include "type.h"
#include "util.h"
#include "var.h"

#define MAX_ERROR_COUNT    (20)
#define MAX_WARNING_COUNT  (40)

bool panic;

static Vector told;  // <const char*>: the same thing is not said twice.
static int odd_line;  // #define N 100;   This is where the mistake is, not where N is used.
bool (*odd_macro)(int lineno, const Name **pname, int *pdefined);

// The mark in the middle of a type becomes 'size_t' {aka 'long unsigned int'} here, between the quotes.
#define AKA  '\001'

static void tell(const Token *token, bool behind, const char *kind, const char *fmt, va_list ap) {
  if (token == NULL || token->line == NULL) {
    token = previous_token();
    behind = true;
  }
  char text[1024];
  size_t n = 0;
  if (token != NULL && token->line != NULL) {
    const Line *line = token->line;
    const char *p = behind ? token->end : token->begin;
    if (!behind && token->kind == TK_STR && token->str.places != NULL) {  // "first" "last"
      line = token->str.places->first.line;
      p = token->str.places->first.p;
    }
    int column = 1;
    if (line->buf != NULL && p >= line->buf && p <= line->buf + strlen(line->buf)) {
      for (const char *q = line->buf; q < p; ++q) {
        if (!isutf8follow(*(unsigned char*)q))
          ++column;
      }
    }
    int lineno = line->lineno;
    if (true_position != NULL)
      (*true_position)(p, behind, line->filename, &lineno, &column);
    n = odd_line > 0 ? snprintf(text, sizeof(text), "%s:%d:1: ", line->filename, odd_line)
                     : snprintf(text, sizeof(text), "%s:%d:%d: ", line->filename, lineno, column);
  }
  n += snprintf(text + n, sizeof(text) - n, "%s: ", kind);
  char raw[800];
  vsnprintf(raw, sizeof(raw), fmt, ap);
  bool aka = false;
  for (const char *q = raw; *q != '\0' && n < sizeof(text) - 16; ++q) {
    if (*q == AKA) {
      n += snprintf(text + n, sizeof(text) - n, "' {aka '");
      aka = true;
      continue;
    }
    text[n++] = *q;
    if (*q == '\'' && aka) {
      text[n++] = '}';
      aka = false;
    }
  }
  text[n] = '\0';

  for (int i = 0; i < told.len; ++i) {
    if (strcmp(told.data[i], text) == 0)
      return;
  }
  vec_push(&told, strdup(text));
  fprintf(stderr, "%s\n", text);
}

static void vreport(enum ParseErrorLevel level, const Token *token, bool behind, const char *fmt,
                    va_list ap) {
  if (level == PE_WARNING && !cc_flags.warn_as_error) {
    if (++compile_warning_count <= MAX_WARNING_COUNT)
      tell(token, behind, "warning", fmt, ap);
    return;
  }
  tell(token, behind, "error", fmt, ap);
  if (level == PE_WARNING)
    ++compile_warning_count;
  else if (++compile_error_count >= MAX_ERROR_COUNT)
    exit(1);
}

void parse_error(enum ParseErrorLevel level, const Token *token, const char *fmt, ...) {
  if (panic)
    return;
  va_list ap;
  va_start(ap, fmt);
  vreport(level, token != NULL ? token : fetch_token(), false, fmt, ap);
  va_end(ap);
}

void note(const Token *token, const char *fmt, ...) {
  if (panic)
    return;
  va_list ap;
  va_start(ap, fmt);
  tell(token, false, "note", fmt, ap);
  va_end(ap);
}

// ---------------------------------------------------------------- syntax

static void expected_before(bool behind, const char *expected, ...) {
  const Token *token = behind ? previous_token() : fetch_token();
  const Name *name = NULL;
  if (token != NULL && token->line != NULL && odd_macro != NULL && !odd_macro(token->line->lineno, &name, &odd_line))
    odd_line = 0;
  va_list ap;
  va_start(ap, expected);
  vreport(PE_NOFATAL, token, behind, expected, ap);
  va_end(ap);
  odd_line = 0;
  if (name != NULL)
    note(token, "in expansion of macro '%.*s'", NAMES(name));
}

static void syntax_error_at(bool behind, const char *expected) {
  if (panic)
    return;
  const Token *next = fetch_token();
  int len = next->end - next->begin;
  switch (next->kind) {
  case TK_EOF:
    expected_before(behind, "%s at end of input", expected);
    break;
  case TK_STR:
    expected_before(behind, "%s before string constant", expected);
    break;
  case TK_INTLIT:
    if (next->fixnum.flag & TKF_CHAR) {
      expected_before(behind, "%s before %.*s", expected, len, next->begin);
      break;
    }
    // Fallthrough
  case TK_FLOATLIT:
    expected_before(behind, "%s before numeric constant", expected);
    break;
  default:
    expected_before(behind, isalnum_(*(unsigned char*)next->begin) || isutf8first(*(unsigned char*)next->begin)
                                ? "%s before '%.*s'" : "%s before '%.*s' token",
                    expected, len, next->begin);
    break;
  }
  panic = true;
}

void syntax_error(const char *expected) {
  syntax_error_at(false, expected);
}

// What is missing belongs to the word before it. Like gcc, some messages point at the next one all the same,
// but not if that is on another line.
void syntax_error_behind(const char *expected) {
  const Token *previous = previous_token(), *next = fetch_token();
  static const char *const kBehind[] = {"expected ';'", "expected ')'", "expected ']'", "expected ','", "expected ':'"};
  bool behind = previous != NULL;
  if (behind && previous->line != NULL && next->line != NULL && next->line->lineno == previous->line->lineno) {
    behind = false;
    for (size_t i = 0; i < ARRAY_SIZE(kBehind); ++i)
      behind |= strcmp(expected, kBehind[i]) == 0;
  }
  syntax_error_at(behind, expected);
}

void no_name(const Token *bracket) {
  if (bracket == NULL) {
    syntax_error("expected identifier or '('");
  } else if (!panic) {
    parse_error(PE_NOFATAL, bracket, "expected identifier or '(' before '[' token");
    panic = true;
  }
}

Token *skip_to(enum TokenKind kind) {
  for (int depth = 0;;) {
    const Token *tok = fetch_token();
    if (depth == 0) {
      if (tok->kind == kind) {
        panic = false;
        return match(-1);
      }
      if ((tok->kind == TK_LBRACE && kind == TK_RPAR) || (tok->kind == TK_SEMICOL)) {
        panic = false;  // if (a > b {   or   printf("a" ;   Only this one token is missing.
        if (tok->kind == TK_SEMICOL && kind == TK_RBRACKET) {
          Token *semicol = match(-1);
          Token *rbracket = match(TK_RBRACKET);
          if (rbracket != NULL)
            return rbracket;  // int a[100;];
          unget_token(semicol);
        }
        return NULL;
      }
    }
    switch (tok->kind) {
    case TK_EOF:
      return NULL;
    case TK_LPAR: case TK_LBRACE: case TK_LBRACKET:
      ++depth;
      break;
    case TK_RPAR: case TK_RBRACE: case TK_RBRACKET:
      if (depth-- == 0) {
        if (tok->kind != TK_RBRACE && kind != TK_SEMICOL)
          panic = false;  // a[i)
        return NULL;
      }
      break;
    default: break;
    }
    match(-1);
  }
}

// To the `;`, or to the end of the block that begins here, or up to the end of the one around.
void skip_statement(void) {
  for (int depth = 0;;) {
    const Token *tok = fetch_token();
    switch (tok->kind) {
    case TK_EOF:
      panic = false;
      return;
    case TK_LBRACE:
      ++depth;
      break;
    case TK_RBRACE:
      if (depth <= 1) {
        if (depth == 1)
          match(-1);
        panic = false;
        return;
      }
      --depth;
      break;
    case TK_SEMICOL:
      if (depth == 0) {
        match(-1);
        panic = false;
        return;
      }
      break;
    default: break;
    }
    match(-1);
  }
}

bool starts_declaration(const Token *tok) {
  switch (tok->kind) {
  case TK_VOID: case TK_CHAR: case TK_SHORT: case TK_INT: case TK_LONG: case TK_FLOAT: case TK_DOUBLE:
  case TK_UNSIGNED: case TK_SIGNED: case TK_CONST: case TK_STATIC: case TK_INLINE: case TK_EXTERN:
  case TK_VOLATILE: case TK_AUTO: case TK_REGISTER: case TK_STRUCT: case TK_UNION: case TK_ENUM:
  case TK_BOOL: case TK_TYPEDEF: case TK_TYPEOF: case TK_NORETURN: case TK_ALIGNAS:
    return true;
  case TK_IDENT:
    return find_typedef(curscope, tok->ident, NULL) != NULL;
  default:
    return false;
  }
}

// ---------------------------------------------------------------- types

static char *format(const char *fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  return strdup(buf);
}

static const char *qualifiers(int q) {
  return q & TQ_CONST ? q & TQ_VOLATILE ? "const volatile " : "const " : q & TQ_VOLATILE ? "volatile " : "";
}

static const char *base_name(const Type *type) {
  switch (type->kind) {
  case TY_VOID:
    return "void";
  case TY_FIXNUM:
    switch (type->fixnum.kind) {
    case FX_CHAR:   return type->fixnum.is_unsigned ? "unsigned char" : "char";
    case FX_SHORT:  return type->fixnum.is_unsigned ? "short unsigned int" : "short int";
    case FX_INT:    return type->fixnum.is_unsigned ? "unsigned int" : "int";
    case FX_LONG:   return type->fixnum.is_unsigned ? "long unsigned int" : "long int";
    case FX_LLONG:  return type->fixnum.is_unsigned ? "long long unsigned int" : "long long int";
    case FX_BOOL:   return "_Bool";
    case FX_ENUM:
      if (type->fixnum.enum_.tagname == NULL) {
        const EnumInfo *info = type->fixnum.enum_.info;
        return info != NULL && info->typedef_name != NULL ? format("%.*s", NAMES(info->typedef_name)) : "enum <anonymous>";
      }
      return format("enum %.*s", NAMES(type->fixnum.enum_.tagname));
    }
    break;
  case TY_FLONUM:
    return type->flonum.kind == FL_FLOAT ? "float" : type->flonum.kind == FL_DOUBLE ? "double" : "long double";
  case TY_STRUCT:
    {
      const char *what = type->struct_.info != NULL && type->struct_.info->flag & SIF_UNION ? "union" : "struct";
      if (type->struct_.name == NULL) {
        const StructInfo *info = type->struct_.info;
        return info != NULL && info->typedef_name != NULL ? format("%.*s", NAMES(info->typedef_name)) : format("%s <anonymous>", what);
      }
      return format("%s %.*s", what, NAMES(type->struct_.name));
    }
  default: break;
  }
  return "?";
}

// typedef struct Node {...} Node;   Node is as good as struct Node.
static bool is_own_name(const Type *type) {
  const Name *tag = type->kind == TY_STRUCT ? type->struct_.name
                    : type->kind == TY_FIXNUM && type->fixnum.kind == FX_ENUM ? type->fixnum.enum_.tagname : NULL;
  return tag != NULL && equal_name(tag, type->alias);
}

// A type is written from the inside to the outside: int (*)[3]
static const char *declare(const Type *type, const char *inner, bool named) {
  if (type->alias != NULL && (named || is_own_name(type)))
    return format("%s%.*s%s%s", qualifiers(type->qualifier & ~type->alias_qualifier), NAMES(type->alias),
                  inner[0] == '*' || (inner[0] == '(' && inner[1] == '*') ? " " : "", inner);
  switch (type->kind) {
  case TY_PTR:
    {
      const Type *to = type->pa.ptrof;
      const char *q = qualifiers(type->qualifier);
      const char *s = q[0] == '\0' ? format("*%s", inner)
                    : inner[0] == '\0' ? format("* %.*s", (int)strlen(q) - 1, q) : format("* %s%s", q, inner);
      const bool group = (to->kind == TY_ARRAY || to->kind == TY_FUNC) && !(named && to->alias != NULL);
      return declare(to, group ? format("(%s)", s) : s, named);
    }
  case TY_ARRAY:
    return declare(type->pa.ptrof, type->pa.length > 0 ? format("%s[%zd]", inner, type->pa.length)
                                                      : format("%s[]", inner), named);
  case TY_FUNC:
    {
      const char *params = "";
      if (type->func.params != NULL) {
        for (int i = 0; i < type->func.params->len; ++i)
          params = format("%s%s%s", params, i > 0 ? ",  " : "",  // Two blanks: gcc does it, too.
                          declare(type->func.params->data[i], "", named));
        if (type->func.vaargs)
          params = format("%s, ...", params);
        else if (type->func.params->len == 0)
          params = "void";
      }
      return declare(type->func.ret, format("%s(%s)", inner, params), named);
    }
  default:
    return format("%s%s%s%s", qualifiers(type->qualifier), base_name(type),
                  inner[0] == '*' || (inner[0] == '(' && inner[1] == '*') ? " " : "", inner);
  }
}

const char *type_str(const Type *type) {
  const char *name = declare(type, "", true), *plain = declare(type, "", false);
  return strcmp(name, plain) == 0 ? name : format("%s%c%s", name, AKA, plain);
}

// The type an operand has in an expression.
const char *value_type_str(const Type *type) {
  if (type->kind == TY_ARRAY || type->kind == TY_FUNC)
    return type_str(type->kind == TY_ARRAY ? array_to_ptr((Type*)type) : ptrof((Type*)type));
  Type value = *type;  // It is a copy: nothing is const.
  if (value.alias_qualifier != 0)
    value.alias = NULL;
  value.qualifier = value.alias_qualifier = 0;
  return type_str(&value);
}

// The type an argument arrives with, if the function does not say what it wants.
static const Type *promoted(const Type *type) {
  if (type->kind == TY_FIXNUM && (type->fixnum.kind < FX_INT || type->fixnum.kind >= FX_ENUM))
    return type->fixnum.kind == FX_ENUM && type->fixnum.is_unsigned ? get_fixnum_type(FX_INT, true, 0) : &tyInt;
  return type->kind == TY_FLONUM && type->flonum.kind == FL_FLOAT ? &tyDouble : type;
}

Type tyBroken = {.kind = TY_FIXNUM, .fixnum = {.kind = FX_INT}};

Expr *broken(const Token *token) {
  return new_expr_fixlit(&tyBroken, token, 1);
}

// ---------------------------------------------------------------- names

// How many letters have to be changed: twice that number, and only one for upper and lower case.
static int distance(const Name *a, const Name *b) {
  enum { MAX = 64 };
  int la = a->bytes, lb = b->bytes;
  if (la >= MAX || lb >= MAX)
    return 1000;
  int row[3][MAX + 1];
  int *two = row[0], *one = row[1], *now = row[2];
  for (int j = 0; j <= la; ++j)
    one[j] = two[j] = j * 2;
  for (int i = 1; i <= lb; ++i) {
    now[0] = i * 2;
    unsigned char d = b->chars[i - 1];
    for (int j = 1; j <= la; ++j) {
      unsigned char c = a->chars[j - 1];
      int best = one[j - 1] + (c == d ? 0 : tolower(c) == tolower(d) ? 1 : 2);
      if (now[j - 1] + 2 < best)
        best = now[j - 1] + 2;
      if (one[j] + 2 < best)
        best = one[j] + 2;
      if (i > 1 && j > 1 && c == (unsigned char)b->chars[i - 2] && (unsigned char)a->chars[j - 2] == d &&
          two[j - 2] + 2 < best)
        best = two[j - 2] + 2;
      now[j] = best;
    }
    int *t = two;
    two = one;
    one = now;
    now = t;
  }
  return one[la];
}

static struct {
  const Name *name, *best;
  int distance;
} near;

static void consider(const Name *name) {
  if (name->bytes > 1 && name->chars[0] == '_' && (name->chars[1] == '_' || isupper((unsigned char)name->chars[1])))
    return;  // Reserved
  int long_ = MAX((int)name->bytes, (int)near.name->bytes);
  int short_ = MIN((int)name->bytes, (int)near.name->bytes);
  int limit = long_ <= 1 ? 0 : long_ - short_ <= 1 ? 2 * MAX(long_ / 3, 1) : 2 * (long_ + 2) / 3;
  if ((long_ - short_) * 2 > limit)
    return;
  int d = distance(near.name, name);
  if (d > 0 && d <= limit && d < near.distance) {
    near.distance = d;
    near.best = name;
  }
}

void (*macro_names)(bool function_like, void (*f)(const Name *name));

static const char *suggestion(void) {
  return near.best != NULL ? format("; did you mean '%.*s'?", NAMES(near.best)) : "";
}

const char *did_you_mean(const Name *name, enum Sought sought) {
  near.name = name;
  near.best = NULL;
  near.distance = 1000;
  for (Scope *scope = curscope; scope != NULL; scope = scope->parent) {
    if (scope->vars != NULL && sought != TYPE_NAME) {
      for (int i = 0; i < scope->vars->len; ++i) {
        const VarInfo *varinfo = scope->vars->data[i];
        if (varinfo->ident == NULL || varinfo->ident->ident == NULL || is_broken(varinfo->type))
          continue;
        const Type *type = varinfo->type;
        if (type->kind == TY_PTR)
          type = type->pa.ptrof;
        if (type->kind == TY_FUNC ? !is_broken(type->func.ret) : sought == ANY_NAME)
          consider(varinfo->ident->ident);
      }
    }
    if (scope->typedef_table != NULL && sought != FUNCTION_NAME) {
      const Name *key;
      for (int it = 0; (it = table_iterate(scope->typedef_table, it, &key, NULL)) != -1;)
        consider(key);
    }
  }
  if (sought != TYPE_NAME && macro_names != NULL)
    macro_names(sought == FUNCTION_NAME, consider);
  if (sought == TYPE_NAME) {
    static const char *const kTypes[] = {
      "int", "char", "float", "double", "void", "short", "long", "unsigned", "signed", "struct", "union",
      "enum", "const", "volatile",
    };
    for (size_t i = 0; i < ARRAY_SIZE(kTypes); ++i)
      consider(alloc_cname(kTypes[i]));
  }
  return suggestion();
}

const char *member_you_mean(const Name *name, const Type *type) {
  near.name = name;
  near.best = NULL;
  near.distance = 1000;
  const StructInfo *sinfo = type->struct_.info;
  for (int i = 0; sinfo != NULL && i < sinfo->member_count; ++i) {
    if (sinfo->members[i].name != NULL)
      consider(sinfo->members[i].name);
  }
  return suggestion();
}

const char *nearest_directive(const Name *name) {
  static const char *const kDirectives[] = {
    "include", "define", "undef", "if", "ifdef", "ifndef", "else", "elif", "endif", "error", "line", "pragma", "warning",
  };
  near.name = name;
  near.best = NULL;
  near.distance = 1000;
  for (size_t i = 0; i < ARRAY_SIZE(kDirectives); ++i)
    consider(alloc_cname(kDirectives[i]));
  return near.best != NULL ? format("; did you mean #%.*s?", NAMES(near.best)) : "";
}

static bool listed(const char *list, const Name *name) {
  for (const char *p = list; *p != '\0';) {
    const char *q = p;
    while (*q != '\0' && *q != ' ')
      ++q;
    if ((size_t)(q - p) == (size_t)name->bytes && memcmp(p, name->chars, name->bytes) == 0)
      return true;
    p = *q == ' ' ? q + 1 : q;
  }
  return false;
}

static const char *header_of(const Name *name) {
  static const char *const kHeaders[][2] = {
    {"stdio.h", "printf scanf puts getchar putchar sprintf snprintf sscanf fprintf fscanf fopen fclose fgets"
                " fputs fgetc fputc getc putc fread fwrite fseek ftell rewind feof ferror perror remove rename"
                " fflush vprintf vsprintf vsnprintf vfprintf vscanf ungetc getline freopen tmpfile setbuf setvbuf"
                " clearerr fgetpos fsetpos EOF FILE stdin stdout stderr SEEK_SET SEEK_CUR SEEK_END BUFSIZ"},
    {"stdlib.h", "malloc calloc realloc free rand srand abs labs llabs exit atoi atof atol atoll system qsort"
                 " bsearch strtol strtoll strtoul strtoull strtod strtof div ldiv lldiv abort atexit getenv setenv"
                 " random srandom drand48 srand48 aligned_alloc mbstowcs wcstombs mbtowc wctomb RAND_MAX"
                 " EXIT_SUCCESS EXIT_FAILURE"},
    {"string.h", "strlen strcpy strncpy strcat strncat strcmp strncmp strchr strrchr strstr strtok memset memcpy"
                 " memmove memcmp memchr strdup strndup strnlen strcspn strspn strpbrk strerror strcoll strcasecmp"
                 " strncasecmp strtok_r strsep"},
    {"math.h", "sqrt pow fabs ceil floor round trunc sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh"
               " atanh exp exp2 expm1 log log10 log2 log1p fmod remainder cbrt hypot modf frexp ldexp rint"
               " nearbyint lround llround lrint llrint erf erfc tgamma lgamma fma fdim copysign isnan isinf"
               " isfinite signbit sqrtf fabsf powf sinf cosf tanf expf logf floorf ceilf roundf fmax fmin sqrtl"
               " fabsl powl M_PI M_E NAN INFINITY HUGE_VAL"},
    {"ctype.h", "isdigit isalpha isalnum isspace isblank isupper islower ispunct toupper tolower isxdigit isprint"
                " isgraph iscntrl"},
    {"time.h", "time clock localtime gmtime strftime difftime mktime ctime asctime nanosleep clock_gettime"
               " time_t clock_t CLOCKS_PER_SEC"},
    {"stdbool.h", "bool true false"},
    {"limits.h", "INT_MAX INT_MIN UINT_MAX CHAR_BIT LONG_MAX LONG_MIN ULONG_MAX LLONG_MAX LLONG_MIN ULLONG_MAX"
                 " SHRT_MAX SHRT_MIN USHRT_MAX CHAR_MAX CHAR_MIN SCHAR_MAX SCHAR_MIN UCHAR_MAX"},
    {"stddef.h", "NULL size_t ptrdiff_t offsetof"},
    {"stdint.h", "int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t intptr_t uintptr_t INT32_MAX"
                 " INT32_MIN INT64_MAX INT64_MIN UINT32_MAX UINT64_MAX SIZE_MAX"},
    {"inttypes.h", "PRId64 PRIu64 PRIx64 PRId32 PRIu32 SCNd64 imaxabs"},
    {"float.h", "DBL_MAX DBL_MIN DBL_EPSILON DBL_DIG FLT_MAX FLT_MIN FLT_EPSILON FLT_DIG LDBL_MAX"},
    {"errno.h", "errno ERANGE EDOM ENOENT EINVAL ENOMEM"},
    {"assert.h", "assert"},
    {"stdarg.h", "va_list va_start va_arg va_end va_copy"},
    {"setjmp.h", "setjmp longjmp jmp_buf"},
    {"signal.h", "signal raise SIGINT SIGTERM SIGABRT SIGSEGV SIGFPE"},
    {"locale.h", "setlocale localeconv LC_ALL LC_CTYPE"},
    {"wchar.h", "wprintf fwprintf swprintf wscanf wcslen wcscpy wcscat wcscmp wcschr wcsstr wcstok putwchar"
                " getwchar fgetws fputws wchar_t"},
    {"wctype.h", "iswalpha iswdigit iswspace iswupper iswlower towupper towlower"},
    {"unistd.h", "sleep usleep getpid isatty"},
    {"sys/time.h", "gettimeofday"},
  };
  for (size_t i = 0; i < ARRAY_SIZE(kHeaders); ++i) {
    if (listed(kHeaders[i][1], name))
      return kHeaders[i][0];
  }
  return NULL;
}

static void note_header(const Token *ident) {
  const char *header = header_of(ident->ident);
  if (header != NULL)
    note(ident, "'%.*s' is defined in header '<%s>'; this is probably fixable by adding '#include <%s>'",
         NAMES(ident->ident), header, header);
}

void undeclared(const Token *ident) {
  parse_error(PE_NOFATAL, ident, "'%.*s' undeclared %s%s", NAMES(ident->ident),
              curfunc != NULL ? "(first use in this function)" : "here (not in a function)",
              header_of(ident->ident) != NULL ? "" : did_you_mean(ident->ident, ANY_NAME));
  note_header(ident);
  if (curfunc == NULL)
    return;
  static bool known;
  if (!known)
    note(ident, "each undeclared identifier is reported only once for each function it appears in");
  known |= !panic;
}

void undeclared_function(const Token *ident) {
  const char *header = header_of(ident->ident);
  parse_error(PE_NOFATAL, ident, "implicit declaration of function '%.*s'%s [-Wimplicit-function-declaration]",
              NAMES(ident->ident), header != NULL ? "" : did_you_mean(ident->ident, FUNCTION_NAME));
  if (header != NULL)
    note(ident, "include '<%s>' or provide a declaration of '%.*s'", header, NAMES(ident->ident));
}

void unknown_type(const Token *ident) {
  const char *hint = "";
  if (find_struct(curscope, ident->ident, NULL) != NULL)
    hint = "; use 'struct' keyword to refer to the type";
  else if (find_enum(curscope, ident->ident, NULL) != NULL)
    hint = "; use 'enum' keyword to refer to the type";
  else if (header_of(ident->ident) == NULL)
    hint = did_you_mean(ident->ident, TYPE_NAME);
  parse_error(PE_NOFATAL, ident, "unknown type name '%.*s'%s", NAMES(ident->ident), hint);
  note_header(ident);
}

// ---------------------------------------------------------------- conversions

CastUse cast_use;

Type *written_type(const Expr *expr) {
  if (!is_bool(expr->type) || expr->op == TK_BOOL)
    return expr->type;
  switch (expr->kind) {
  case EX_VAR: case EX_MEMBER: case EX_DEREF: case EX_CAST: case EX_FUNCALL: case EX_ASSIGN:
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    return expr->type;
  default:
    return &tyInt;
  }
}

Expr *cast_for(int use, Type *type, const Token *token, Expr *sub) {
  if (!is_number(type) && written_type(sub) != sub->type)
    sub = make_cast(&tyInt, sub->token, sub, false);
  cast_use.use = use;
  Expr *result = make_cast(type, token, sub, false);
  cast_use.use = FOR_NOTHING;
  return result;
}

void bad_cast(const Type *dst, const Type *src, const Token *token) {
  if (is_broken(src) || is_broken(dst))
    return;
  parse_error(PE_NOFATAL, token,
              src->kind == TY_VOID ? "invalid use of void expression"
              : dst->kind == TY_ARRAY ? "cast specifies array type"
              : dst->kind == TY_STRUCT ? "conversion to non-scalar type requested"
              : dst->kind == TY_PTR ? "cannot convert to a pointer type"
              : src->kind == TY_STRUCT ? (dst->kind == TY_FIXNUM ? "aggregate value used where an integer was expected"
                                                                : "aggregate value used where a floating-point was expected")
                                       : "pointer value used where a floating-point was expected");
}

void bad_conversion(const Type *dst, const Type *src, const Token *token) {
  if (is_broken(src) || is_broken(dst))
    return;
  const Token *value = cast_use.use == FOR_ASSIGN && cast_use.value != NULL ? cast_use.value : token;
  const Token *parameter = cast_use.parameter != NULL ? cast_use.parameter : token;
  if (src->kind == TY_VOID) {
    parse_error(PE_NOFATAL, token, cast_use.use == FOR_ARG || cast_use.use == FOR_NOTHING
                                       ? "invalid use of void expression"
                                       : "void value not ignored as it ought to be");
    return;
  }
  if (dst->kind == TY_ARRAY) {
    parse_error(PE_NOFATAL, token, cast_use.use == FOR_INIT ? "invalid initializer"
                                                            : "assignment to expression with array type");
    return;
  }

  const char *d = type_str(dst), *s = value_type_str(src);
  bool dp = dst->kind == TY_PTR, sp = ptr_or_array(src) || src->kind == TY_FUNC;
  bool di = dst->kind == TY_FIXNUM && dst->fixnum.kind != FX_ENUM, si = src->kind == TY_FIXNUM && src->fixnum.kind != FX_ENUM;

  if (dp && sp) {
    const Type *to = dst->pa.ptrof, *from = src->kind == TY_FUNC ? src : src->pa.ptrof;
    if (from->qualifier & TQ_CONST && !(to->qualifier & TQ_CONST) &&
        (to->kind == TY_VOID || from->kind == TY_VOID || same_type_without_qualifier(to, from, true))) {
      static const char DISCARDS[] = "discards 'const' qualifier from pointer target type [-Wdiscarded-qualifiers]";
      switch (cast_use.use) {
      case FOR_ARG:
        parse_error(PE_WARNING, token, "passing argument %d of '%.*s' %s", cast_use.index, NAMES(cast_use.func), DISCARDS);
        break;
      case FOR_INIT:
        parse_error(PE_WARNING, token, "initialization %s", DISCARDS);
        note_place(token);
        break;
      case FOR_RETURN:  parse_error(PE_WARNING, token, "return %s", DISCARDS); break;
      default:          parse_error(PE_WARNING, token, "assignment %s", DISCARDS); break;
      }
      return;
    }
    if (to->kind == TY_FIXNUM && from->kind == TY_FIXNUM &&
        (to->fixnum.kind == from->fixnum.kind || (to->fixnum.kind == FX_ENUM && from->fixnum.kind == FX_INT) ||
         (to->fixnum.kind == FX_INT && from->fixnum.kind == FX_ENUM)) &&
        !(to->fixnum.kind == FX_ENUM && from->fixnum.kind == FX_ENUM)) {
      if (to->fixnum.kind != from->fixnum.kind && (to->fixnum.kind == FX_ENUM ? from : to)->fixnum.is_unsigned)
        return;  // An enum is unsigned.
      static const char SIGN[] = "differ in signedness [-Wpointer-sign]";
      switch (cast_use.use) {
      case FOR_ARG:
        parse_error(PE_WARNING, token, "pointer targets in passing argument %d of '%.*s' %s", cast_use.index,
                    NAMES(cast_use.func), SIGN);
        break;
      default:
        parse_error(PE_WARNING, token, "pointer targets in %s '%s' from '%s' %s",
                    cast_use.use == FOR_INIT ? "initialization of" : "assignment to", d, s, SIGN);
        break;
      }
      return;
    }
    static const char FLAG[] = "[-Wincompatible-pointer-types]";
    switch (cast_use.use) {
    case FOR_ARG:
      parse_error(PE_NOFATAL, token, "passing argument %d of '%.*s' from incompatible pointer type %s",
                  cast_use.index, NAMES(cast_use.func), FLAG);
      note(parameter, "expected '%s' but argument is of type '%s'", d, s);
      break;
    case FOR_INIT:
      parse_error(PE_NOFATAL, token, "initialization of '%s' from incompatible pointer type '%s' %s", d, s, FLAG);
      note_place(token);
      break;
    case FOR_RETURN:
      parse_error(PE_NOFATAL, token, "returning '%s' from a function with incompatible return type '%s' %s", s, d, FLAG);
      break;
    default:
      parse_error(PE_NOFATAL, token, "assignment to '%s' from incompatible pointer type '%s' %s", d, s, FLAG);
      break;
    }
    return;
  }

  if ((dp && si) || (di && sp)) {
    const char *makes = dp ? "makes pointer from integer without a cast [-Wint-conversion]"
                           : "makes integer from pointer without a cast [-Wint-conversion]";
    switch (cast_use.use) {
    case FOR_ARG:
      parse_error(PE_NOFATAL, token, "passing argument %d of '%.*s' %s", cast_use.index, NAMES(cast_use.func), makes);
      note(parameter, "expected '%s' but argument is of type '%s'", d, s);
      break;
    case FOR_INIT:
      parse_error(PE_NOFATAL, token, "initialization of '%s' from '%s' %s", d, s, makes);
      note_place(token);
      break;
    case FOR_RETURN:
      parse_error(PE_NOFATAL, token, "returning '%s' from a function with return type '%s' %s", s, d, makes);
      break;
    default:
      parse_error(PE_NOFATAL, token, "assignment to '%s' from '%s' %s", d, s, makes);
      break;
    }
    return;
  }

  switch (cast_use.use) {
  case FOR_ARG:
    parse_error(PE_NOFATAL, token, "incompatible type for argument %d of '%.*s'", cast_use.index, NAMES(cast_use.func));
    note(parameter, "expected '%s' but argument is of type '%s'", d, s);
    break;
  case FOR_INIT:
    if (dst->kind == TY_STRUCT)
      parse_error(PE_NOFATAL, token, "invalid initializer");
    else
      parse_error(PE_NOFATAL, token, "incompatible types when initializing type '%s' using type '%s'", d, s);
    break;
  case FOR_RETURN:
    parse_error(PE_NOFATAL, token, "incompatible types when returning type '%s' but '%s' was expected", s, d);
    break;
  case FOR_ASSIGN:
    parse_error(PE_NOFATAL, value, "incompatible types when assigning to type '%s' from type '%s'", d, s);
    break;
  default:
    if (dst->kind == TY_STRUCT)
      parse_error(PE_NOFATAL, token, "conversion to non-scalar type requested");
    else
      parse_error(PE_NOFATAL, token, "cannot convert '%s' to '%s'", s, d);
    break;
  }
}

// char c = 300;
void check_overflow(const Type *dst, const Expr *sub, const Token *token) {
  if (cast_use.use == FOR_NOTHING || dst->kind != TY_FIXNUM || dst->fixnum.kind >= FX_ENUM || is_broken(sub->type))
    return;
  int bits = type_size(dst) * TARGET_CHAR_BIT;
  const char *kind = dst->fixnum.is_unsigned ? "unsigned conversion" : "overflow in conversion";
  if (sub->kind == EX_FIXNUM && sub->type->kind == TY_FIXNUM) {
    Fixnum value = sub->fixnum;
    if (bits >= 64 || (sub->type->fixnum.is_unsigned && value < 0))
      return;
    Fixnum half = (Fixnum)1 << (bits - 1);
    // `char c = 255' and `int a = 0xffffffff' are what somebody wanted, `int a = 3000000000' is not.
    bool decimal = !sub->type->fixnum.is_unsigned && sub->token != NULL && sub->token->kind == TK_INTLIT &&
                   (sub->token->fixnum.flag & (TKF_KIND_MASK | TKF_CHAR)) == TKF_KIND_PLANE;
    if (value >= -half && value < (dst->fixnum.kind == FX_INT && !dst->fixnum.is_unsigned && decimal ? half : half * 2))
      return;
    parse_error(PE_WARNING, token, "%s from '%s' to '%s' changes value from '%" PRId64 "' to '%" PRId64 "' [-Woverflow]",
                kind, type_str(sub->type), type_str(dst), value,
                wrap_value(value, type_size(dst), dst->fixnum.is_unsigned));
#ifndef __NO_FLONUM
  } else if (sub->kind == EX_FLONUM) {
    double limit = (double)((UFixnum)1 << (bits - 1));
    double low = dst->fixnum.is_unsigned ? -1.0 : -limit - 1.0, high = dst->fixnum.is_unsigned ? limit * 2.0 : limit;
    if (sub->flonum > low && sub->flonum < high)
      return;
    parse_error(PE_WARNING, token, "%s from '%s' to '%s' changes value from '%g' to '%" PRId64 "' [-Woverflow]", kind,
                type_str(sub->type), type_str(dst), (double)sub->flonum,
                sub->flonum <= low ? (dst->fixnum.is_unsigned ? 0 : -((Fixnum)1 << (bits - 1)))
                                   : (Fixnum)(((UFixnum)1 << (bits - (dst->fixnum.is_unsigned ? 0 : 1))) - 1));
#endif
  }
}

// ---------------------------------------------------------------- printf and scanf

typedef struct {
  const Token *token, *at;
  const char *spec;  // Of "%-8.2lf", "lf"
  int len;
} Spec;

// The place of a character of the format, `offset' behind the %.
static const Token *format_place(const Token *str, int percent, int offset) {
  const StrPlaces *places = str->kind == TK_STR ? str->str.places : NULL;
  if (places == NULL || places->percents == NULL || percent >= places->percents->len)
    return str;
  const Place *place = places->percents->data[percent];
  Token *token = calloc_or_die(sizeof(*token));
  token->kind = TK_MOD;
  token->line = place->line;
  token->begin = place->p + offset;
  token->end = token->begin + 1;
  return token;
}

static void format_warning(const Token *str, const Token *at, const char *fmt, ...) {
  if (panic)
    return;
  const bool one = str->kind != TK_STR || str->str.places == NULL || str->str.places->pieces == 1;
  va_list ap;
  va_start(ap, fmt);
  vreport(PE_WARNING, one ? at : str, false, fmt, ap);
  va_end(ap);
  if (!one && at != str)
    note(at, "format string is defined here");
}

static void wrong_value(const Spec *spec, const char *expected, int no, const Type *type) {
  format_warning(spec->token, spec->at, "format '%%%.*s' expects argument of type '%s', but argument %d has type '%s' [-Wformat=]",
                 spec->len, spec->spec, expected, no, value_type_str(type));
}

enum Size { SZ_CHAR, SZ_SHORT, SZ_INT, SZ_LONG, SZ_LLONG, SZ_LDOUBLE, SZ_SIZE };

static bool fits(const Type *type, char conv, enum Size size, bool scan) {
  switch (conv) {
  case 'd': case 'i': case 'u': case 'o': case 'x': case 'X':
    {
      if (type->kind != TY_FIXNUM)
        return false;
      enum FixnumKind kind = type->fixnum.kind;
      if (kind == FX_ENUM)
        kind = FX_INT;
      static const enum FixnumKind kKinds[] = {FX_CHAR, FX_SHORT, FX_INT, FX_LONG, FX_LLONG, FX_LLONG, FX_LONG};
      return kind == (!scan && size < SZ_INT ? FX_INT : kKinds[size]);
    }
  case 'c':
    return type->kind == TY_FIXNUM && (scan ? type->fixnum.kind == (size == SZ_LONG ? FX_INT : FX_CHAR) : type->fixnum.kind <= FX_INT || type->fixnum.kind >= FX_ENUM);
  case 's': case '[':
    return type->kind == TY_FIXNUM && type->fixnum.kind == (size == SZ_LONG ? FX_INT : FX_CHAR);  // of what the pointer points to
  case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
    return type->kind == TY_FLONUM &&
           type->flonum.kind == (size == SZ_LDOUBLE ? FL_LDOUBLE : scan && size != SZ_LONG ? FL_FLOAT : FL_DOUBLE);
  default:
    return true;
  }
}

static const char *wanted(char conv, enum Size size, bool scan) {
  static const char *const kSigned[] = {"signed char", "short int", "int", "long int", "long long int", "long long int", "ssize_t"};
  static const char *const kUnsigned[] = {"unsigned char", "short unsigned int", "unsigned int", "long unsigned int",
                                          "long long unsigned int", "long long unsigned int", "size_t"};
  switch (conv) {
  case 'd': case 'i':
    return kSigned[!scan && size < SZ_INT ? SZ_INT : size];
  case 'u': case 'o': case 'x': case 'X':
    return !scan && size < SZ_INT ? "int" : kUnsigned[size];
  case 'c':
    return size == SZ_LONG ? (scan ? "wchar_t" : "wint_t") : scan ? "char" : "int";
  case 's': case '[':
    return size == SZ_LONG ? (scan ? "wchar_t" : "wchar_t *") : scan ? "char" : "char *";
  case 'p':
    return "void *";
  case 'n':
    return "int";
  default:
    return size == SZ_LDOUBLE ? "long double" : scan && size != SZ_LONG ? "float" : "double";
  }
}

// scanf("%d", &a[i]) stores something: the place behind the last element is no good here.
static void strict_index(Expr *expr) {
  for (;;) {
    switch (expr->kind) {
    case EX_ADD: case EX_MUL:
      strict_index(expr->bop.lhs);
      expr = expr->bop.rhs;
      break;
    case EX_CAST: case EX_REF: case EX_DEREF:
      expr = expr->unary.sub;
      break;
    case EX_FUNCALL:
      if (bounded_index(expr) != NULL)
        ((Expr*)expr->funcall.args->data[2])->fixnum = 2;
      return;
    default:
      return;
    }
  }
}

void check_format(const Expr *func, const Vector *args) {
  if (panic || func->kind != EX_VAR || !is_global_scope(func->var.scope))
    return;
#ifndef __NO_FLONUM
  if (equal_name(func->var.name, alloc_cname("abs")) && args->len == 1) {
    const Expr *arg = args->data[0];
    if (is_flonum(arg->type))
      parse_error(PE_WARNING, func->token, "using integer absolute value function 'abs' when argument is of floating-point type '%s' [-Wabsolute-value]",
                  type_str(arg->type));
  }
#endif
  static const struct {
    const char *name;
    int fmt;
    bool scan;
  } kFuncs[] = {
    {"printf", 0, false}, {"fprintf", 1, false}, {"sprintf", 1, false}, {"snprintf", 2, false},
    {"scanf", 0, true}, {"fscanf", 1, true}, {"sscanf", 1, true},
  };
  int at = -1;
  bool scan = false;
  for (size_t i = 0; i < ARRAY_SIZE(kFuncs); ++i) {
    const Name *name = func->var.name;
    if ((size_t)name->bytes == strlen(kFuncs[i].name) && memcmp(name->chars, kFuncs[i].name, name->bytes) == 0) {
      at = kFuncs[i].fmt;
      scan = kFuncs[i].scan;
    }
  }
  const VarInfo *varinfo = scope_find(func->var.scope, func->var.name, NULL);
  if (at < 0 || at >= args->len || varinfo == NULL || varinfo->type->kind != TY_FUNC || !varinfo->type->func.vaargs ||
      varinfo->type->func.params == NULL || varinfo->global.func != NULL)
    return;
  const Expr *fmt = args->data[at];
  const Token *token = fmt->token;
  if (fmt->kind != EX_STR || fmt->str.kind != STR_CHAR)
    return;

  int next = at + 1, percent = -1;
  const char *p = fmt->str.buf, *end = p + fmt->str.len - 1;
  while (p < end) {
    if (*p != '%') {
      ++p;
      continue;
    }
    ++percent;
    const char *const start = p;
    if (++p >= end) {
      format_warning(token, format_place(token, percent, 0), "spurious trailing '%%' in format [-Wformat=]");
      break;
    }
    if (*p == '%') {
      ++p;
      ++percent;
      continue;
    }

    bool skip = false;
    if (scan) {
      if (*p == '*') {
        skip = true;
        ++p;
      }
      while (p < end && isdigit((unsigned char)*p))
        ++p;
    } else {
      while (p < end && strchr("-+ #0", *p) != NULL)
        ++p;
      for (int part = 0; part < 2; ++part) {
        if (part == 1) {
          if (p >= end || *p != '.')
            break;
          ++p;
        }
        if (p < end && *p == '*') {
          ++p;
          if (next < args->len) {
            const Type *type = ((Expr*)args->data[next])->type;
            if (!is_broken(type) && !fits(promoted(type), 'd', SZ_INT, false))
              format_warning(token, format_place(token, percent, p - 1 - start),
                             "field %s specifier '%s' expects argument of type 'int', but argument %d has type '%s' [-Wformat=]",
                             part == 0 ? "width" : "precision", part == 0 ? "*" : ".*", next + 1, value_type_str(promoted(type)));
          }
          ++next;
        } else {
          while (p < end && isdigit((unsigned char)*p))
            ++p;
        }
      }
    }

    Spec spec = {token, token, p, 0};
    enum Size size = SZ_INT;
    if (p < end) {
      switch (*p) {
      case 'h':
        size = SZ_SHORT;
        if (*++p == 'h') {
          size = SZ_CHAR;
          ++p;
        }
        break;
      case 'l':
        size = SZ_LONG;
        if (*++p == 'l') {
          size = SZ_LLONG;
          ++p;
        }
        break;
      case 'L':  size = SZ_LDOUBLE; ++p; break;
      case 'q':  size = SZ_LLONG; ++p; break;
      case 'j':  size = SZ_SIZE; ++p; break;  // intmax_t is a long
      case 'z': case 't':  size = SZ_SIZE; ++p; break;
      default: break;
      }
    }
    if (p >= end) {
      format_warning(token, format_place(token, percent, p - 1 - start), "conversion lacks type at end of format [-Wformat=]");
      break;
    }

    char conv = *p++;
    if (strchr(scan ? "diouxXcs[feEgGaApn" : "diouxXcsfFeEgGaApnm", conv) == NULL) {
      const Token *place = format_place(token, percent, p - 1 - start);
      if (isprint((unsigned char)conv))
        format_warning(token, place, "unknown conversion type character '%c' in format [-Wformat=]", conv);
      else
        format_warning(token, place, "unknown conversion type character '\\x%02x' in format [-Wformat=]", (unsigned char)conv);
      continue;
    }
    if (scan && conv == '[') {
      if (p < end && *p == '^')
        ++p;
      if (p < end && *p == ']')
        ++p;
      while (p < end && *p != ']')
        ++p;
      if (p < end)
        ++p;
      else
        format_warning(token, format_place(token, percent, p - 1 - start), "no closing ']' for '%%[' format [-Wformat=]");
    }
    spec.len = p - spec.spec;
    spec.at = format_place(token, percent, p - 1 - start);
    if (skip || conv == 'm')
      continue;

    const char *want = wanted(conv, size, scan);
    if (scan)
      want = format("%s *", want);
    if (next >= args->len) {
      format_warning(token, spec.at, "format '%%%.*s' expects a matching '%s' argument [-Wformat=]", spec.len, spec.spec, want);
      ++next;
      continue;
    }
    if (scan)
      strict_index(args->data[next]);
    const Type *type = ((Expr*)args->data[next++])->type;
    if (is_broken(type) || type->kind == TY_VOID)
      continue;
    type = promoted(type);
    if (scan || conv == 's' || conv == 'p' || conv == 'n') {
      if (!ptr_or_array(type) || (conv != 'p' && !fits(type->pa.ptrof, conv, size, scan)))
        wrong_value(&spec, want, next, type);
    } else if (!fits(type, conv, size, scan)) {
      wrong_value(&spec, want, next, type);
    }
  }
  if (next < args->len)
    parse_error(PE_WARNING, token, "too many arguments for format [-Wformat-extra-args]");
}

// ---------------------------------------------------------------- operators

static bool is_relation(int op) {
  return op == TK_LT || op == TK_LE || op == TK_GE || op == TK_GT;
}

static bool is_comparison(int op) {
  return is_relation(op) || op == TK_EQ || op == TK_NE;
}

static const char *op_str(int op) {
  switch (op) {
  case TK_ADD:  return "+";
  case TK_SUB:  return "-";
  case TK_MUL:  return "*";
  case TK_DIV:  return "/";
  case TK_MOD:  return "%";
  case TK_AND:  return "&";
  case TK_OR:   return "|";
  case TK_HAT:  return "^";
  case TK_LSHIFT:  return "<<";
  case TK_RSHIFT:  return ">>";
  case TK_EQ:   return "==";
  case TK_NE:   return "!=";
  default:      return "?";
  }
}

// `op` of an expression is the operator as written, 0 in brackets.
void check_parentheses(const Token *tok, const Expr *lhs, const Expr *rhs) {
  int op = tok->kind, l = lhs->op, r = rhs->op;
  switch (op) {
  case TK_LT: case TK_LE: case TK_GE: case TK_GT:
    if (is_relation(l) || is_relation(r))
      parse_error(PE_WARNING, tok, "comparisons like 'X<=Y<=Z' do not have their mathematical meaning [-Wparentheses]");
    break;
  case TK_EQ: case TK_NE:
    if (l == TK_NOT && !is_comparison(r) && r != TK_NOT && r != TK_LOGAND && r != TK_LOGIOR && !is_zero((Expr*)rhs) &&
        !(rhs->type->kind == TY_FIXNUM && rhs->type->fixnum.kind == FX_BOOL))
      parse_error(PE_WARNING, tok, "logical not is only applied to the left hand side of comparison [-Wlogical-not-parentheses]");
    if (is_comparison(l) || is_comparison(r))
      parse_error(PE_WARNING, tok, "suggest parentheses around comparison in operand of '%s' [-Wparentheses]", op_str(op));
    break;
  case TK_AND: case TK_OR: case TK_HAT:
    if (is_comparison(l) || is_comparison(r))
      parse_error(PE_WARNING, tok, "suggest parentheses around comparison in operand of '%s' [-Wparentheses]", op_str(op));
    else if (l == TK_ADD || l == TK_SUB || r == TK_ADD || r == TK_SUB)
      parse_error(PE_WARNING, tok, op == TK_AND ? "suggest parentheses around '%s' in operand of '%s' [-Wparentheses]"
                                                : "suggest parentheses around arithmetic in operand of '%.0s%s' [-Wparentheses]",
                  op_str(l == TK_ADD || l == TK_SUB ? l : r), op_str(op));
    break;
  case TK_LSHIFT: case TK_RSHIFT:
    if (l == TK_ADD || l == TK_SUB || r == TK_ADD || r == TK_SUB)
      parse_error(PE_WARNING, tok, "suggest parentheses around '%s' inside '%s' [-Wparentheses]",
                  op_str(l == TK_ADD || l == TK_SUB ? l : r), op_str(op));
    break;
  case TK_LOGIOR:
    if (l == TK_LOGAND || r == TK_LOGAND)
      parse_error(PE_WARNING, tok, "suggest parentheses around '&&' within '||' [-Wparentheses]");
    break;
  default: break;
  }
}

// if (a = 5)
Expr *check_truth(Expr *cond, const Token *start) {
  if (cond->op == TK_ASSIGN)
    parse_error(PE_WARNING, start, "suggest parentheses around assignment used as truth value [-Wparentheses]");
  if (cond->kind == EX_VAR && (cond->type->kind == TY_FUNC || cond->type->kind == TY_ARRAY))  // if (f)
    parse_error(PE_WARNING, start, "the address of '%.*s' will always evaluate as 'true' [-Waddress]", NAMES(cond->var.name));
  if (cond->type->kind != TY_STRUCT && cond->type->kind != TY_VOID)
    return cond;
  parse_error(PE_NOFATAL, start, cond->type->kind == TY_STRUCT ? "used struct type value where scalar is required"
                                                               : "void value not ignored as it ought to be");
  return broken(cond->token);
}

// a[i] has become a[__builtin_bound(i, 5, 2)]
const Expr *bounded_index(const Expr *expr) {
  if (expr->kind != EX_FUNCALL || expr->funcall.func->kind != EX_VAR)
    return NULL;
  static const char BOUND[] = "__builtin_bound";
  const Name *name = expr->funcall.func->var.name;
  return name->bytes == sizeof(BOUND) - 1 && memcmp(name->chars, BOUND, sizeof(BOUND) - 1) == 0 ? expr->funcall.args->data[0]
                                                                                              : NULL;
}

bool has_effect(const Expr *expr) {
  if (expr == NULL)
    return false;
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR: case EX_VAR:
    return false;
  case EX_ADD: case EX_SUB: case EX_MUL: case EX_DIV: case EX_MOD:
  case EX_BITAND: case EX_BITOR: case EX_BITXOR: case EX_LSHIFT: case EX_RSHIFT:
  case EX_EQ: case EX_NE: case EX_LT: case EX_LE: case EX_GE: case EX_GT:
  case EX_LOGAND: case EX_LOGIOR: case EX_COMMA:
    return has_effect(expr->bop.lhs) || has_effect(expr->bop.rhs);
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST: case EX_REF: case EX_DEREF:
    return has_effect(expr->unary.sub);
  case EX_TERNARY:
    return has_effect(expr->ternary.cond) || has_effect(expr->ternary.tval) || has_effect(expr->ternary.fval);
  case EX_MEMBER:
    return has_effect(expr->member.target);
  case EX_FUNCALL:
    {
      const Expr *index = bounded_index(expr);
      return index == NULL || has_effect(index);
    }
  default:
    return true;
  }
}

// a == 5;
void check_unused_value(const Expr *expr) {
  if (expr == NULL || expr->type->kind == TY_VOID || is_broken(expr->type))
    return;
  if (!has_effect(expr)) {
    parse_error(PE_WARNING, expr->token, "statement with no effect [-Wunused-value]");
    return;
  }
  const Expr *e = expr;
  while (e->kind == EX_COMMA)
    e = e->bop.rhs;
  if (e != expr) {
    if (!has_effect(e) && e->type->kind != TY_VOID && expr->op == TK_COMMA)
      parse_error(PE_WARNING, e->token, "right-hand operand of comma expression has no effect [-Wunused-value]");
    return;
  }
  switch (e->kind) {
  case EX_ADD: case EX_SUB: case EX_MUL: case EX_DIV: case EX_MOD:
  case EX_BITAND: case EX_BITOR: case EX_BITXOR: case EX_LSHIFT: case EX_RSHIFT:
  case EX_EQ: case EX_NE: case EX_LT: case EX_LE: case EX_GE: case EX_GT:
  case EX_NEG: case EX_POS: case EX_BITNOT: case EX_DEREF:
    parse_error(PE_WARNING, e->token, "value computed is not used [-Wunused-value]");
    break;
  default: break;
  }
}

// for (i = 0; i < 3, j < 5; i++)
void check_comma(const Token *tok, const Expr *lhs) {
  if (is_broken(lhs->type))
    return;
  if (!has_effect(lhs)) {
    if (lhs->type->kind != TY_VOID)
      parse_error(PE_WARNING, tok, "left-hand operand of comma expression has no effect [-Wunused-value]");
  } else if (lhs->kind == EX_COMMA && lhs->op == TK_COMMA) {
    const Expr *r = lhs;
    while (r->kind == EX_COMMA && r->op == TK_COMMA) {
      tok = r->token;
      r = r->bop.rhs;
    }
    if (!has_effect(r) && r->type->kind != TY_VOID && r->kind != EX_CAST)
      parse_error(PE_WARNING, tok, "right-hand operand of comma expression has no effect [-Wunused-value]");
  }
}

// if (a > b)
//   if (b > c) printf("a");
// else printf("b");        belongs to the inner one.
void check_else(const Token *tok, const Stmt *body) {
  for (;;) {
    if (body == NULL)
      return;
    switch (body->kind) {
    case ST_IF:
      if (body->if_.fblock != NULL)
        parse_error(PE_WARNING, tok, "suggest explicit braces to avoid ambiguous 'else' [-Wdangling-else]");
      return;
    case ST_WHILE:  body = body->while_.body; break;
    case ST_FOR:    body = body->for_.body; break;
    default: return;
    }
  }
}

void check_index(const Expr *array, const Expr *index, bool address) {
  if (array->type->kind != TY_ARRAY || index->kind != EX_FIXNUM || array->type->pa.length <= 0)
    return;
  Fixnum i = index->fixnum;
  if (i < 0)
    parse_error(PE_WARNING, index->token, "array subscript %" PRId64 " is below array bounds of '%s' [-Warray-bounds=]", i,
                type_str(array->type));
  else if (i > (Fixnum)array->type->pa.length || (i == (Fixnum)array->type->pa.length && !address))
    parse_error(PE_WARNING, index->token, "array subscript %" PRId64 " is above array bounds of '%s' [-Warray-bounds=]", i,
                type_str(array->type));
}

// ---------------------------------------------------------------- indentation

static int column_of(const Token *tok, bool first) {
  int column = 0;
  for (const char *p = tok->line->buf; first ? (*p == ' ' || *p == '\t') : p < tok->begin; ++p) {
    if (*p == '\t')
      column += 8 - column % 8;
    else if (!isutf8follow(*(unsigned char*)p))
      ++column;
  }
  return column;
}

// if (a > b);        for (i = 0; i < n; i++);        if (a > b)
//   printf("a");     {                                 t = a;
//                                                      a = b;     The line looks as if it belonged to it.
void check_indentation(const Token *guard, const Token *body, const Token *next) {
  if (panic || guard == NULL || body == NULL || guard->line == NULL || body->line == NULL || next->line == NULL ||
      next->kind == TK_RBRACE || next->kind == TK_ELSE || next->kind == TK_SEMICOL || body->kind == TK_LBRACE ||
      next->line->filename != body->line->filename || guard->line->filename != body->line->filename)
    return;
  int guard_line = guard->line->lineno, body_line = body->line->lineno, next_line = next->line->lineno;
  int guard_col = column_of(guard, false), body_col = column_of(body, false), next_col = column_of(next, false);
  int guard_first = column_of(guard, true);

  bool misleading = false;
  if (next_line == body_line) {
    misleading = guard_line < body_line || guard_col == guard_first;
  } else if (next_line > body_line) {
    if (column_of(next, true) < next_col)
      return;
    if (body->kind != TK_SEMICOL) {
      misleading = next_col == body_col && body_col > guard_first &&
                   (guard->kind == TK_ELSE ? guard_first : guard_col) != body_col;
    } else if (body_line == guard_line) {
      misleading = next_col > guard_first || (next->kind == TK_LBRACE && next_col == guard_first);
    }
  }
  if (misleading) {
    parse_error(PE_WARNING, guard, "this '%.*s' clause does not guard... [-Wmisleading-indentation]",
                (int)(guard->end - guard->begin), guard->begin);
    note(next, "...this statement, but the latter is misleadingly indented as if it were guarded by the '%.*s'",
         (int)(guard->end - guard->begin), guard->begin);
  }
}

// ---------------------------------------------------------------- i = i++;   printf("%d %d", i, i++);

// What an expression reads and changes, with nothing said about the order (the way gcc looks at it).
typedef struct {
  const Expr *var;     // EX_VAR
  const Expr *writer;  // The operator that changes it, NULL if it is only read.
} Access;

typedef struct {
  Vector list;  // <Access*>
} Accesses;

static Vector complained;  // <const Expr*>

static bool same_var(const Expr *a, const Expr *b) {
  return a->var.scope == b->var.scope && equal_name(a->var.name, b->var.name);
}

static void add_access(Accesses *to, const Expr *var, const Expr *writer) {
  Access *access = calloc_or_die(sizeof(*access));
  access->var = var;
  access->writer = writer;
  vec_push(&to->list, access);
}

static void add_all(Accesses *to, const Accesses *from, const Expr *except) {
  for (int i = 0; i < from->list.len; ++i) {
    const Access *a = from->list.data[i];
    if (except == NULL || a->writer != except)
      add_access(to, a->var, a->writer);
  }
}

static void collides(const Expr *var, const Expr *writer, const Accesses *list, bool only_writes) {
  for (int i = 0; i < list->list.len; ++i) {
    const Access *a = list->list.data[i];
    if (a->writer == writer || (only_writes && a->writer == NULL) || !same_var(a->var, var))
      continue;
    for (int j = 0; j < complained.len; ++j) {
      if (same_var(complained.data[j], var))
        return;
    }
    vec_push(&complained, var);
    parse_error(PE_WARNING, writer->token, "operation on '%.*s' may be undefined [-Wsequence-point]", NAMES(var->var.name));
    return;
  }
}

static void check_collisions(const Accesses *list) {
  for (int i = 0; i < list->list.len; ++i) {
    const Access *a = list->list.data[i];
    if (a->writer != NULL)
      collides(a->var, a->writer, list, false);
  }
}

// What has been seen in both lists counts once.
static void merge_all(Accesses *to, const Accesses *from) {
  for (int i = 0, old = to->list.len; i < from->list.len; ++i) {
    const Access *a = from->list.data[i];
    bool found = false;
    for (int j = 0; j < old; ++j) {
      Access *b = to->list.data[j];
      if (same_var(a->var, b->var)) {
        found = true;
        if (b->writer == NULL)
          b->writer = a->writer;
      }
    }
    if (!found)
      add_access(to, a->var, a->writer);
  }
}

static void accesses(const Expr *expr, Accesses *before, Accesses *open, const Expr *writer);

static void operand(const Expr *expr, Accesses *open) {
  Accesses before = {0}, part = {0};
  accesses(expr, &before, &part, NULL);
  merge_all(&part, &before);
  add_all(open, &part, NULL);
}

// `before`: over and done with at a sequence point inside of the expression; `open`: may happen at any time.
static void accesses(const Expr *expr, Accesses *before, Accesses *open, const Expr *writer) {
  if (expr == NULL)
    return;
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR: case EX_COMPLIT: case EX_BLOCK:
    break;
  case EX_VAR:
    if (expr->type->kind != TY_ARRAY && expr->type->kind != TY_FUNC && !(expr->token == NULL || expr->token->line == NULL))
      add_access(open, expr, writer);
    break;
  case EX_COMMA:
    if (expr->op >= TK_ADD_ASSIGN && expr->op <= TK_RSHIFT_ASSIGN) {  // a[i] += 1
      operand(expr->bop.lhs, open);
      operand(expr->bop.rhs, open);
      break;
    }
    if (expr->op != TK_COMMA)
      break;  // Not in the program text: va_arg(ap, int)
    // Fallthrough
  case EX_LOGAND: case EX_LOGIOR:
    {
      Accesses first_before = {0}, first = {0}, second_before = {0};
      accesses(expr->bop.lhs, &first_before, &first, NULL);
      check_collisions(&first);
      merge_all(before, &first_before);
      merge_all(before, &first);
      accesses(expr->bop.rhs, &second_before, open, NULL);
      merge_all(before, &second_before);
    }
    break;
  case EX_TERNARY:
    for (int i = 0; i < 3; ++i) {
      Accesses part_before = {0}, part = {0};
      accesses(i == 0 ? expr->ternary.cond : i == 1 ? expr->ternary.tval : expr->ternary.fval, &part_before, &part, NULL);
      check_collisions(&part);
      merge_all(before, &part_before);
      if (i == 0)
        merge_all(before, &part);
    }
    break;
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    accesses(expr->unary.sub, open, open, expr);
    break;
  case EX_ASSIGN:
    {
      Accesses value_before = {0}, value = {0}, place = {0};
      const Expr *lhs = expr->bop.lhs;
      accesses(expr->bop.rhs, &value_before, &value, NULL);
      accesses(lhs, &place, &place, expr);
      add_all(&value_before, &place, expr);
      check_collisions(&value_before);
      add_all(open, &place, expr);
      if (lhs->kind == EX_VAR)
        collides(lhs, expr, &value, true);
      merge_all(before, &value_before);
      if (lhs->kind == EX_VAR) {
        Accesses written = {0};
        add_access(&written, lhs, expr);
        merge_all(&value, &written);
      }
      add_all(open, &value, NULL);
    }
    break;
  case EX_FUNCALL: case EX_INLINED:
    {
      const Vector *args = expr->kind == EX_FUNCALL ? expr->funcall.args : expr->inlined.args;
      const Expr *index = bounded_index(expr);
      if (index != NULL) {
        accesses(index, before, open, NULL);
        break;
      }
      Accesses all = {0};
      if (expr->kind == EX_FUNCALL)
        operand(expr->funcall.func, &all);
      for (int i = 0; i < args->len; ++i)
        operand(args->data[i], &all);
      check_collisions(&all);
      add_all(before, &all, NULL);
    }
    break;
  case EX_REF:
    if (expr->unary.sub->kind != EX_VAR)
      accesses(expr->unary.sub, before, open, NULL);
    break;
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST: case EX_DEREF:
    accesses(expr->unary.sub, before, open, NULL);
    break;
  case EX_MEMBER:
    accesses(expr->member.target, before, open, NULL);
    break;
  default:
    operand(expr->bop.lhs, open);
    operand(expr->bop.rhs, open);
    break;
  }
}

static void check_order(const Expr *expr) {
  if (expr == NULL || is_broken(expr->type))
    return;
  Accesses before = {0}, open = {0};
  vec_clear(&complained);
  accesses(expr, &before, &open, NULL);
  check_collisions(&open);
}

// ---------------------------------------------------------------- case 1: a = 2;   case 2: a = 3; break;

static const Stmt *behind_labels(const Stmt *stmt) {
  while (stmt != NULL && (stmt->kind == ST_CASE || stmt->kind == ST_LABEL))
    stmt = stmt->kind == ST_CASE ? stmt->case_.stmt : stmt->label.stmt;
  return stmt;
}

static bool is_jump(const Stmt *stmt) {
  return stmt->kind == ST_BREAK || stmt->kind == ST_CONTINUE || stmt->kind == ST_GOTO || stmt->kind == ST_RETURN;
}

static void check_cases(const Vector *stmts) {
  const Stmt *previous = NULL;
  for (int i = 0; i < stmts->len; ++i) {
    const Stmt *stmt = stmts->data[i], *s = behind_labels(stmt);
    if (stmt->kind == ST_CASE && previous != NULL && !(previous->reach & REACH_STOP) && !is_jump(previous)) {
      const Stmt *next = s;
      for (int j = i + 1; next != NULL && next->kind == ST_EMPTY && j < stmts->len; ++j)
        next = behind_labels(stmts->data[j]);
      const Token *tok = previous->kind == ST_EXPR ? previous->expr->token : previous->token;
      if (next != NULL && tok != NULL &&
          next->kind != ST_EMPTY && !is_jump(next)) {
        parse_error(PE_WARNING, tok, "this statement may fall through [-Wimplicit-fallthrough=]");
        note(stmt->token, "here");
      }
    }
    if (s != NULL && s->kind != ST_EMPTY)
      previous = s->kind == ST_VARDECL ? NULL : s;
  }
}

// ---------------------------------------------------------------- variables nothing was stored in

// The program text is read once from top to bottom, and loops are gone through once: what is read before anything
// was stored, on the first way through, has no value. Reads that depend on a condition count only if the variable is
// never set at all. An inner loop may be skipped at first, so it does not count if the outer one sets the variable.
static struct {
  int condition;
  bool collect;  // First pass: which variables are set, and in which loops?
  int loop, loops;
  Vector parents;  // <int>: the loop around each loop.
  Vector sets;     // <VarInfo*, int>
} flow;

static VarInfo *local_var(const Expr *expr) {
  if (expr == NULL || expr->kind != EX_VAR)
    return NULL;
  Scope *scope = NULL;
  VarInfo *varinfo = scope_find(expr->var.scope, expr->var.name, &scope);
  if (varinfo == NULL || is_global_scope(scope) || !is_local_storage(varinfo) || varinfo->storage & VS_PARAM ||
      varinfo->ident == NULL || varinfo->ident->line == NULL)
    return NULL;
  return varinfo;
}

static void now_set(VarInfo *varinfo) {
  if (varinfo == NULL)
    return;
  varinfo->storage |= flow.collect ? VS_EVER_SET : VS_SET;
  if (flow.collect) {
    vec_push(&flow.sets, varinfo);
    vec_push(&flow.sets, INT2VOIDP(flow.loop));
  }
}

static int parent_loop(int loop) {
  return loop == 0 ? 0 : VOIDP2INT(flow.parents.data[loop - 1]);
}

static bool may_be_set_by_outer_loop(const VarInfo *varinfo) {
  for (int i = 0; i < flow.sets.len; i += 2) {
    if (flow.sets.data[i] != varinfo)
      continue;
    // The innermost loop around both.
    for (int a = flow.loop; a != 0; a = parent_loop(a)) {
      int b = VOIDP2INT(flow.sets.data[i + 1]);
      while (b != 0 && b != a)
        b = parent_loop(b);
      if (b == a) {
        if (a != flow.loop)
          return true;
        break;
      }
    }
  }
  return false;
}

static int enter_loop(void) {
  int outer = flow.loop;
  flow.loop = ++flow.loops;
  if (flow.collect)
    vec_push(&flow.parents, INT2VOIDP(outer));
  return outer;
}

static void read_var(const Expr *expr) {
  VarInfo *varinfo = local_var(expr);
  if (varinfo == NULL || flow.collect || varinfo->storage & VS_SET)
    return;
  if (varinfo->type->kind == TY_FUNC || is_broken(varinfo->type) || (flow.condition > 0 && varinfo->storage & VS_EVER_SET) ||
      may_be_set_by_outer_loop(varinfo))
    return;
  parse_error(PE_WARNING, expr->token, "'%.*s' is used uninitialized [-Wuninitialized]", NAMES(varinfo->ident->ident));
  varinfo->storage |= VS_SET;
}

static void flow_stmt(const Stmt *stmt);
static void flow_expr(const Expr *expr);
static const Expr *flow_place(const Expr *expr);

// a[i] += 1 has become (p = &a[i], *p = *p + 1): the array it is about.
static const Expr *flow_address(const Expr *expr) {
  while (expr->kind == EX_ADD || expr->kind == EX_SUB || expr->kind == EX_CAST) {
    if (expr->kind == EX_CAST) {
      expr = expr->unary.sub;
    } else {
      flow_expr(expr->bop.rhs);
      expr = expr->bop.lhs;
    }
  }
  if (expr->kind == EX_REF)
    return flow_place(expr->unary.sub);
  if (expr->type->kind == TY_ARRAY)
    return flow_place(expr);
  flow_expr(expr);
  return NULL;
}

// The variable a place belongs to: a[i], s.x, s.a[i]
static const Expr *flow_place(const Expr *expr) {
  for (;;) {
    switch (expr->kind) {
    case EX_VAR:
      return expr;
    case EX_MEMBER:
      expr = expr->member.target;
      break;
    case EX_CAST:
      expr = expr->unary.sub;
      break;
    case EX_DEREF:
      {
        const Expr *p = expr->unary.sub;
        while (p->kind == EX_ADD || p->kind == EX_SUB || p->kind == EX_CAST) {
          if (p->kind == EX_CAST) {
            p = p->unary.sub;
          } else {
            flow_expr(p->bop.rhs);
            p = p->bop.lhs;
          }
        }
        if (p->type->kind == TY_ARRAY) {
          expr = p;
          break;
        }
        flow_expr(p);
        return NULL;
      }
    default:
      flow_expr(expr);
      return NULL;
    }
  }
}

static void flow_expr(const Expr *expr) {
  if (expr == NULL)
    return;
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR:
    break;
  case EX_VAR:
    if (expr->type->kind == TY_ARRAY)
      now_set(local_var(expr));  // Handed on as a pointer: may be filled there.
    else
      read_var(expr);
    break;
  case EX_ADD: case EX_SUB: case EX_MUL: case EX_DIV: case EX_MOD:
  case EX_BITAND: case EX_BITOR: case EX_BITXOR: case EX_LSHIFT: case EX_RSHIFT:
  case EX_EQ: case EX_NE: case EX_LT: case EX_LE: case EX_GE: case EX_GT:
  case EX_EXPECT:
    flow_expr(expr->bop.lhs);
    flow_expr(expr->bop.rhs);
    break;
  case EX_COMMA:
    {
      const Expr *l = expr->bop.lhs, *r = expr->bop.rhs;
      if (expr->op >= TK_ADD_ASSIGN && expr->op <= TK_RSHIFT_ASSIGN && l->kind == EX_ASSIGN && l->bop.lhs->kind == EX_VAR &&
          r->kind == EX_ASSIGN && r->bop.lhs->kind == EX_DEREF && r->bop.lhs->unary.sub == l->bop.lhs) {
        const Expr *var = flow_address(l->bop.rhs);
        if (var != NULL)
          read_var(var);
        flow_expr(r->bop.rhs);
        now_set(local_var(var));
      } else {
        flow_expr(l);
        flow_expr(r);
      }
    }
    break;
  case EX_LOGAND: case EX_LOGIOR:
    flow_expr(expr->bop.lhs);
    ++flow.condition;
    flow_expr(expr->bop.rhs);
    --flow.condition;
    break;
  case EX_ASSIGN:
    flow_expr(expr->bop.rhs);
    now_set(local_var(flow_place(expr->bop.lhs)));
    break;
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    {
      const Expr *var = flow_place(expr->unary.sub);
      if (var != NULL)
        read_var(var);
      now_set(local_var(var));
    }
    break;
  case EX_REF:
    now_set(local_var(flow_place(expr->unary.sub)));
    break;
  case EX_DEREF: case EX_MEMBER:
    {
      const Expr *var = flow_place(expr);
      if (var == NULL)
        break;
      if (expr->type->kind == TY_ARRAY)
        now_set(local_var(var));
      else
        read_var(var);
    }
    break;
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST:
    if (expr->type->kind != TY_VOID || expr->unary.sub->kind != EX_VAR)  // (void)x;  is only said so that nobody complains.
      flow_expr(expr->unary.sub);
    break;
  case EX_TERNARY:
    flow_expr(expr->ternary.cond);
    ++flow.condition;
    flow_expr(expr->ternary.tval);
    flow_expr(expr->ternary.fval);
    --flow.condition;
    break;
  case EX_FUNCALL:
    if (expr->funcall.func->kind != EX_VAR)
      flow_expr(expr->funcall.func);
    for (int i = 0; i < expr->funcall.args->len; ++i)
      flow_expr(expr->funcall.args->data[i]);
    break;
  case EX_INLINED:
    for (int i = 0; i < expr->inlined.args->len; ++i)
      flow_expr(expr->inlined.args->data[i]);
    break;
  case EX_COMPLIT:
    if (expr->complit.inits != NULL) {
      for (int i = 0; i < expr->complit.inits->len; ++i)
        flow_stmt(expr->complit.inits->data[i]);
    }
    break;
  case EX_BLOCK:
    flow_stmt(expr->block);
    break;
  }
}

static void flow_branch(const Stmt *stmt) {
  ++flow.condition;
  flow_stmt(stmt);
  --flow.condition;
}

static void flow_stmt(const Stmt *stmt) {
  if (stmt == NULL)
    return;
  if (flow.collect) {
    switch (stmt->kind) {
    case ST_EXPR:      check_order(stmt->expr); break;
    case ST_IF:        check_order(stmt->if_.cond); break;
    case ST_WHILE: case ST_DO_WHILE:  check_order(stmt->while_.cond); break;
    case ST_RETURN:    check_order(stmt->return_.val); break;
    case ST_SWITCH:
      check_order(stmt->switch_.value);
      if (cc_flags.warn.implicit_fallthrough && stmt->switch_.body != NULL && stmt->switch_.body->kind == ST_BLOCK)
        check_cases(stmt->switch_.body->block.stmts);
      break;
    case ST_FOR:
      check_order(stmt->for_.pre);
      check_order(stmt->for_.cond);
      check_order(stmt->for_.post);
      break;
    default: break;
    }
  }

  switch (stmt->kind) {
  case ST_EXPR:
    flow_expr(stmt->expr);
    break;
  case ST_BLOCK:
    {
      bool dead = false;  // Behind a jump.
      for (int i = 0; i < stmt->block.stmts->len; ++i) {
        const Stmt *s = stmt->block.stmts->data[i];
        if (s->kind == ST_LABEL || s->kind == ST_CASE)
          dead = false;
        if (!dead)
          flow_stmt(s);
        if (s->kind == ST_GOTO || s->kind == ST_RETURN || s->kind == ST_BREAK || s->kind == ST_CONTINUE)
          dead = true;
      }
    }
    break;
  case ST_IF:
    flow_expr(stmt->if_.cond);
    flow_branch(stmt->if_.tblock);
    flow_branch(stmt->if_.fblock);
    break;
  case ST_SWITCH:
    flow_expr(stmt->switch_.value);
    flow_branch(stmt->switch_.body);
    break;
  case ST_WHILE:
    {
      flow_expr(stmt->while_.cond);
      int outer = enter_loop();
      flow_stmt(stmt->while_.body);
      flow.loop = outer;
    }
    break;
  case ST_DO_WHILE:
    {
      int outer = enter_loop();
      flow_stmt(stmt->while_.body);
      flow_expr(stmt->while_.cond);
      flow.loop = outer;
    }
    break;
  case ST_FOR:
    {
      flow_expr(stmt->for_.pre);
      flow_expr(stmt->for_.cond);
      int outer = enter_loop();
      flow_stmt(stmt->for_.body);
      flow_expr(stmt->for_.post);
      flow.loop = outer;
    }
    break;
  case ST_RETURN:
    flow_expr(stmt->return_.val);
    break;
  case ST_CASE:
    flow_stmt(stmt->case_.stmt);
    break;
  case ST_LABEL:
    flow.condition += 1000;  // Who knows where it is jumped from.
    flow_stmt(stmt->label.stmt);
    break;
  case ST_VARDECL:
    flow_stmt(stmt->vardecl->init_stmt);
    break;
  default: break;
  }
}

void check_flow(Function *func) {
  if (compile_error_count > 0 || func->body_block == NULL)
    return;
  vec_clear(&flow.parents);
  vec_clear(&flow.sets);
  for (int pass = 0; pass < 2; ++pass) {
    flow.collect = pass == 0;
    flow.condition = flow.loop = flow.loops = 0;
    flow_stmt(func->body_block);
  }
}
