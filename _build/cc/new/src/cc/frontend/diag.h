// Messages, worded the way gcc words them: what people have read or looked up about its errors helps here, too.
#pragma once

#include <stdbool.h>

#include "ast.h"  // Token, TokenKind, Expr


extern bool panic;  // A syntax error has been reported: be quiet until the statement is over.

void note(const Token *token, const char *fmt, ...);

// expected ... before 'x'
void syntax_error(const char *expected);         // Shown at the token that does not fit,
void syntax_error_behind(const char *expected);  // or right behind the token before it.
void no_name(const Token *bracket);  // int[5] a;   or just   int;
Token *skip_to(enum TokenKind kind);  // Pass over what makes no sense, up to and with `kind`.
void skip_statement(void);
bool starts_declaration(const Token *tok);

const char *type_str(const Type *type);        // int *, struct stu, char[10]
const char *value_type_str(const Type *type);  // The same as an operand: char *

// An expression that has been complained about: nothing more is said about it.
extern Type tyBroken;
Expr *broken(const Token *token);
static inline bool is_broken(const Type *type)  { return type == &tyBroken; }

// The nearest name there is: did you mean 'printf'?
const char *nearest_directive(const Name *name);
extern bool (*odd_macro)(int lineno, const Name **pname, int *pdefined);         // Both are set by the driver.
extern void (*macro_names)(bool function_like, void (*f)(const Name *name));
enum Sought { ANY_NAME, FUNCTION_NAME, TYPE_NAME };
const char *did_you_mean(const Name *name, enum Sought sought);  // "" if there is none.
const char *member_you_mean(const Name *name, const Type *type);
void undeclared(const Token *ident);
void undeclared_function(const Token *ident);
void unknown_type(const Token *ident);

// What a value is converted for.
typedef struct {
  enum { FOR_NOTHING, FOR_INIT, FOR_ASSIGN, FOR_RETURN, FOR_ARG } use;
  int index;  // Argument number.
  const Name *func;
  const Token *value;  // FOR_ASSIGN: where the right side begins
  const Token *parameter;  // FOR_ARG: where it is declared, if that is known
} CastUse;
extern CastUse cast_use;
Type *written_type(const Expr *expr);  // a < b and !a are _Bool here, for the program they are int.
Expr *cast_for(int use, Type *type, const Token *token, Expr *sub);
void bad_cast(const Type *dst, const Type *src, const Token *token);
void bad_conversion(const Type *dst, const Type *src, const Token *token);
void check_overflow(const Type *dst, const Expr *sub, const Token *token);

void check_format(const Expr *func, const Vector *args);
void check_parentheses(const Token *tok, const Expr *lhs, const Expr *rhs);
Expr *check_truth(Expr *cond, const Token *start);
bool has_effect(const Expr *expr);  // Does working it out change anything?
const Expr *bounded_index(const Expr *expr);  // i of the __builtin_bound(i, n, 1) that a[i] has got.
void check_unused_value(const Expr *expr);
void check_comma(const Token *tok, const Expr *lhs);
void check_else(const Token *tok, const Stmt *body);
void check_indentation(const Token *guard, const Token *body, const Token *next);
void check_index(const Expr *array, const Expr *index, bool address);
void check_flow(Function *func);  // Variables without a value, changed twice in one expression; cases without a break
