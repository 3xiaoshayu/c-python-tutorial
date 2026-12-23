// char *malloc();   int strlen(char *);
//
// Old books declare functions of the library by hand, and not always the way the library has them. On most machines
// that works all the same; in WebAssembly a call has to fit exactly. So the types of these functions are known here,
// unless the program has a function of its own by that name.
#include "../../config.h"
#include "known.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "diag.h"  // type_str
#include "fe_misc.h"  // parse_error
#include "lexer.h"
#include "parser.h"
#include "table.h"
#include "type.h"
#include "util.h"

static const char kKnown[] =
    "double acos(double),asin(double),atan(double),atan2(double,double),atof(const char*),cbrt(double),ceil(double),"
    "cos(double),cosh(double),exp(double),fabs(double),floor(double),fmax(double,double),fmin(double,double),"
    "fmod(double,double),log(double),log10(double),log2(double),pow(double,double),round(double),sin(double),"
    "sinh(double),sqrt(double),tan(double),tanh(double),trunc(double);"
    "int abs(int),atoi(const char*),getchar(void),isalnum(int),isalpha(int),isdigit(int),islower(int),ispunct(int),"
    "isspace(int),isupper(int),memcmp(const void*,const void*,unsigned long),printf(const char*,...),putchar(int),"
    "puts(const char*),rand(void),scanf(const char*,...),sprintf(char*,const char*,...),sscanf(const char*,const char*,...),"
    "strcmp(const char*,const char*),strncmp(const char*,const char*,unsigned long),system(const char*),tolower(int),"
    "toupper(int);"
    "long atol(const char*),clock(void),labs(long),strtol(const char*,char**,int),time(long*);"
    "unsigned long strlen(const char*);"
    "char *strcat(char*,const char*),*strchr(const char*,int),*strcpy(char*,const char*),*strdup(const char*),"
    "*strncat(char*,const char*,unsigned long),*strncpy(char*,const char*,unsigned long),*strrchr(const char*,int),"
    "*strstr(const char*,const char*),*strtok(char*,const char*);"
    "void free(void*),*malloc(unsigned long),*calloc(unsigned long,unsigned long),*realloc(void*,unsigned long),"
    "*memcpy(void*,const void*,unsigned long),*memmove(void*,const void*,unsigned long),*memset(void*,int,unsigned long),"
    "qsort(void*,unsigned long,unsigned long,int(*)(const void*,const void*)),srand(unsigned int);";

static Table known;  // <Name, Type*>

void learn_known_functions(void) {
  table_init(&known);
  set_source_string(kKnown, "<built-in>", 1);
  Table types;
  table_init(&types);
  while (!match(TK_EOF)) {
    ParsedTypeInfo tinfo;
    Type *type = parse_var_def(NULL, &tinfo);
    for (;;) {
      table_put(&types, tinfo.ident->ident, type);
      if (!match(TK_COMMA))
        break;
      type = parse_declarator(tinfo.rawType, &tinfo);
    }
    match(TK_SEMICOL);
  }
  known = types;
}

static const char *behind_string(const char *p) {
  for (char quote = *p++; *p != '\0' && *p != quote; ++p) {
    if (*p == '\\' && p[1] != '\0')
      ++p;
  }
  return *p != '\0' ? p + 1 : p;
}

// int strlen(char *s) { ... }   The program has its own.
static bool is_definition(const char *p) {
  p = skip_whitespaces(p);
  if (*p != '(')
    return false;
  for (int depth = 0; *p != '\0'; ) {
    if (*p == '"' || *p == '\'') {
      p = behind_string(p);
      continue;
    }
    depth += (*p == '(') - (*p == ')');
    ++p;
    if (depth == 0)
      break;
  }
  return *skip_whitespaces(p) == '{';
}

void forget_own_functions(FILE *fp) {
  DataStorage text;
  data_init(&text);
  for (;;) {
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf), fp);
    if (n == 0)
      break;
    data_append(&text, buf, n);
  }
  data_push(&text, '\0');
  for (const char *p = (char*)text.buf; *p != '\0'; ) {
    if (*p == '"' || *p == '\'') {
      p = behind_string(p);
      continue;
    }
    if (*p == '#') {  // # 1 "main.c"
      while (*p != '\0' && *p != '\n')
        ++p;
      continue;
    }
    if (!isalnum_(*(unsigned char*)p)) {
      ++p;
      continue;
    }
    const char *begin = p;
    while (isalnum_(*(unsigned char*)p))
      ++p;
    const Name *name = alloc_name(begin, p, false);
    if (table_get(&known, name) != NULL && is_definition(p))
      table_delete(&known, name);
  }
}

Type *known_function(Type *type, const Token *ident) {
  Type *t = known.count > 0 ? table_get(&known, ident->ident) : NULL;
  if (t == NULL || same_type(t, type))
    return type;
  if (!same_type(t->func.ret, type->func.ret) || type->func.params != NULL)
    parse_error(PE_WARNING, ident, "conflicting types for built-in function '%.*s'; expected '%s' [-Wbuiltin-declaration-mismatch]",
                NAMES(ident->ident), type_str(t));
  return t;
}
