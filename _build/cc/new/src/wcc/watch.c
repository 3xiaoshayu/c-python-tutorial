// A program that goes wrong says where and why.
//
//   -fguard   Pointers and indices are checked before they are used.
//   -fwatch   The program notes which line it is at, variables without a value hold something odd, loops that never
//             end are noticed, and so are arrays that were written past their end.
//
// The first kilobyte of the memory is nobody's: an address in there is a null pointer, and there is room for a note.
#include "../config.h"
#include "wcc.h"

#include <assert.h>
#include <string.h>

#include "ast.h"
#include "expr.h"
#include "fe_misc.h"
#include "initializer.h"
#include "lexer.h"
#include "table.h"
#include "type.h"
#include "util.h"
#include "var.h"
#include "wasm.h"

enum {
  NOBODYS = 1024,
  LIMIT = 0x40000000,  // There is no memory up there either.

  // Where the note is.
  LINE_AT = 4,
  REASON_AT = 8,
  VALUE_AT = 12,
  LIMIT_AT = 16,
  LITERALS_AT = 24,       // The string constants of the program: where they are,
  LITERALS_SIZE_AT = 28,  // and how many bytes.

  // Reasons.
  BAD_ADDRESS = 1,
  BAD_INDEX = 2,          // VALUE is not below LIMIT.
  BAD_INDEX_ADDRESS = 3,  // &a[i]: VALUE is not up to LIMIT.
  STACK_USED_UP = 4,
  PAST_THE_END = 5,       // Of the array declared in line VALUE.
  READ_ONLY = 6,          // char *s = "abc"; s[0] = 'x';

  ODD_BYTE = 0xcc,        // The same as in the debug mode of Visual Studio, people know these numbers.
  FENCE = 0x5ca1ab1e,
  ROUNDS = 0x3fffff,      // A loop looks at the clock now and then.
};

const char *main_source;
static Expr *watch_call;

static bool in_program(const Token *token) {
  return cc_flags.watch && token != NULL && token->line != NULL && token->line->filename != NULL && main_source != NULL &&
         strcmp(token->line->filename, main_source) == 0;
}

static uint32_t index_of(const Name *name) {
  assert(curfunc != NULL && name != NULL);
  const VarInfo *varinfo = scope_find(curfunc->scopes->data[0], name, NULL);
  assert(varinfo != NULL && varinfo->local.vreg != NULL);
  return varinfo->local.vreg->prim.local_index;
}

static FuncInfo *info(void) {
  FuncInfo *finfo = table_get(&func_info_table, curfunc->ident->ident);
  assert(finfo != NULL);
  return finfo;
}

static void i32_const(int32_t value) {
  ADD_CODE(OP_I32_CONST);
  ADD_LEB128(value);
}

static void get_local(uint32_t index) {
  ADD_CODE(OP_LOCAL_GET);
  ADD_ULEB128(index);
}

static void tee_local(uint32_t index) {
  ADD_CODE(OP_LOCAL_TEE);
  ADD_ULEB128(index);
}

static void put_constant(int at, int32_t value) {
  i32_const(0);
  i32_const(value);
  ADD_CODE(OP_I32_STORE, 2, at);
}

static void put_local(int at, uint32_t index) {
  i32_const(0);
  get_local(index);
  ADD_CODE(OP_I32_STORE, 2, at);
}

// Two more variables for each function.
int watch_variables(Function *func, FuncInfo *finfo) {
  if (!cc_flags.guard && !cc_flags.watch)
    return 0;
  for (int i = 0; i < 2; ++i) {
    const Token *ident = alloc_dummy_ident();
    if (i == 0)
      finfo->tmpname = ident->ident;
    else
      finfo->countname = ident->ident;
    scope_add(func->scopes->data[0], ident, &tyAddr, 0);
  }
  return 2;
}

// ---------------------------------------------------------------- the line

void watch_line(const Token *token) {
  if (in_program(token))
    put_constant(LINE_AT, token->line->lineno);
}

void watch_prepare(void) {
  if (!cc_flags.watch)
    return;
  // void __tick(void);   of the library
  const Name *name = alloc_cname("__tick");
  const Token *ident = alloc_ident(name, NULL, name->chars, name->chars + name->bytes);
  Type *type = new_func_type(&tyVoid, new_vector(), false);
  Function *func = define_func(type, ident, new_vector(), VS_EXTERN | VS_USED, NULL);
  VarInfo *varinfo = scope_find(global_scope, name, NULL);
  assert(varinfo != NULL);
  varinfo->global.funcdecl = new_decl_defun(func);
  watch_call = new_expr_funcall(NULL, type, new_expr_variable(name, type, NULL, global_scope), new_vector());
}

Expr **watch_expr(void) {
  return watch_call != NULL ? &watch_call : NULL;
}

void watch_loop(const Token *token) {
  if (!in_program(token))
    return;
  watch_line(token);
  uint32_t count = index_of(info()->countname);
  get_local(count);
  i32_const(1);
  ADD_CODE(OP_I32_ADD);
  tee_local(count);
  i32_const(ROUNDS);
  ADD_CODE(OP_I32_AND, OP_I32_EQZ, OP_IF, WT_VOID);
  gen_expr(watch_call, false);
  ADD_CODE(OP_END);
}

// ---------------------------------------------------------------- pointers and indices

static void fail(int reason) {
  put_constant(REASON_AT, reason);
  ADD_CODE(OP_UNREACHABLE);
}

// The address is on the stack, and stays there.
void guard_address(void) {
  if (!cc_flags.guard)
    return;
  uint32_t tmp = index_of(info()->tmpname);
  tee_local(tmp);
  i32_const(NOBODYS);
  ADD_CODE(OP_I32_SUB);
  i32_const(LIMIT - NOBODYS);
  ADD_CODE(OP_I32_GE_U, OP_IF, WT_VOID);
  put_local(VALUE_AT, tmp);
  fail(BAD_ADDRESS);
  ADD_CODE(OP_END);
  get_local(tmp);
}

// The same for a place where something will be stored.
static void guard_store(void) {
  guard_address();
  uint32_t tmp = index_of(info()->tmpname);
  get_local(tmp);
  i32_const(0);
  ADD_CODE(OP_I32_LOAD, 2, LITERALS_AT, OP_I32_SUB);
  i32_const(0);
  ADD_CODE(OP_I32_LOAD, 2, LITERALS_SIZE_AT, OP_I32_LT_U, OP_IF, WT_VOID);
  fail(READ_ONLY);
  ADD_CODE(OP_END);
}

// Does the place belong to a variable? Then the address is good.
static bool is_in_variable(const Expr *expr);

static bool points_to_variable(const Expr *pointer) {
  for (;;) {
    switch (pointer->kind) {
    case EX_ADD: case EX_SUB:
      pointer = ptr_or_array(pointer->bop.lhs->type) || !ptr_or_array(pointer->bop.rhs->type) ? pointer->bop.lhs : pointer->bop.rhs;
      break;
    case EX_CAST:
      pointer = pointer->unary.sub;
      break;
    case EX_REF:
      return is_in_variable(pointer->unary.sub);
    case EX_VAR: case EX_MEMBER: case EX_DEREF:
      return pointer->type->kind == TY_ARRAY && is_in_variable(pointer);
    case EX_STR: case EX_COMPLIT:
      return true;
    default:
      return false;
    }
  }
}

static bool is_in_variable(const Expr *expr) {
  for (;;) {
    switch (expr->kind) {
    case EX_MEMBER:
      expr = expr->member.target;
      if (ptr_or_array(expr->type))
        return points_to_variable(expr);  // p->x
      break;
    case EX_DEREF:
      return points_to_variable(expr->unary.sub);
    default:
      return true;
    }
  }
}

void guard_place(const Expr *expr) {
  if (cc_flags.guard && !is_in_variable(expr))
    guard_address();
}

void guard_target(const Expr *expr) {
  if (cc_flags.guard && !is_in_variable(expr))
    guard_store();
}

static struct {
  GVarInfo *first;
  uint32_t size;
} literals;

// 0: data, 1: string constants, side by side, 2: data without a value (bss)
int data_order(const VarInfo *varinfo) {
  const Initializer *init = varinfo->global.init;
  if (init == NULL)
    return 2;
  return cc_flags.watch && varinfo->ident != NULL && varinfo->ident->line == NULL && varinfo->type->kind == TY_ARRAY &&
         init->kind == IK_SINGLE && init->single->kind == EX_STR;
}

void watch_literal(GVarInfo *gvinfo) {
  if (literals.first == NULL)
    literals.first = gvinfo;
  literals.size = gvinfo->non_prim.address + type_size(gvinfo->varinfo->type) - literals.first->non_prim.address;
}

void watch_literals(const Function *func) {
  const Name *name = func->ident->ident;
  if (literals.first == NULL || name->bytes < 6 || memcmp(name->chars, "__main", 6) != 0)
    return;
  i32_const(0);
  gen_data_address(literals.first);
  ADD_CODE(OP_I32_STORE, 2, LITERALS_AT);
  put_constant(LITERALS_SIZE_AT, literals.size);
}

// __builtin_bound(index, limit, reason)
void gen_builtin_bound(Expr *expr, enum BuiltinFunctionPhase phase) {
  if (phase != BFP_GEN)
    return;
  Vector *args = expr->funcall.args;
  Expr *limit = args->data[1], *reason = args->data[2];
  uint32_t tmp = index_of(info()->tmpname);
  gen_expr(args->data[0], true);
  tee_local(tmp);
  gen_expr(limit, true);
  ADD_CODE(reason->fixnum == BAD_INDEX ? OP_I32_GE_U : OP_I32_GT_U, OP_IF, WT_VOID);
  put_local(VALUE_AT, tmp);
  i32_const(0);
  gen_expr(limit, true);
  ADD_CODE(OP_I32_STORE, 2, LIMIT_AT);
  fail(reason->fixnum);
  ADD_CODE(OP_END);
  get_local(tmp);
}

// ---------------------------------------------------------------- the frame of a function

void watch_stack(Expr *gspvar) {
  if (!cc_flags.guard && !cc_flags.watch)
    return;
  gen_expr(gspvar, true);
  i32_const(NOBODYS);
  ADD_CODE(OP_I32_LT_S, OP_IF, WT_VOID);
  fail(STACK_USED_UP);
  ADD_CODE(OP_END);
}

// int a[5];   A fence behind the last element.
size_t watch_size(const VarInfo *varinfo, size_t size) {
  return is_fenced(varinfo) ? ALIGN(size, 4) + 4 : size;
}

bool is_fenced(const VarInfo *varinfo) {
  return varinfo->type->kind == TY_ARRAY && varinfo->ident != NULL && in_program(varinfo->ident);
}

void watch_fences(const Function *func, bool check) {
  if (!cc_flags.watch)
    return;
  for (int i = 0; i < func->scopes->len; ++i) {
    const Scope *scope = func->scopes->data[i];
    for (int j = 0; j < scope->vars->len; ++j) {
      const VarInfo *varinfo = scope->vars->data[j];
      if (!is_local_storage(varinfo) || varinfo->storage & VS_PARAM || !is_fenced(varinfo))
        continue;
      size_t at = ALIGN(type_size(varinfo->type), 4);
      gen_bpofs(varinfo->local.vreg->non_prim.offset + at);
      if (check) {
        ADD_CODE(OP_I32_LOAD, 2, 0);
        i32_const(FENCE);
        ADD_CODE(OP_I32_NE, OP_IF, WT_VOID);
        put_constant(VALUE_AT, varinfo->ident->line->lineno);
        fail(PAST_THE_END);
        ADD_CODE(OP_END);
      } else {
        i32_const(FENCE);
        ADD_CODE(OP_I32_STORE, 2, 0);
      }
    }
  }
}

// A variable that is declared without a value.
void watch_fill(const VarInfo *varinfo) {
  const Type *type = varinfo->type;
  size_t size = type_size(type);
  if (size == 0)
    return;
  if (is_prim_type(type) && !(varinfo->storage & VS_REF_TAKEN)) {
    switch (to_wtype(type)) {
    case WT_I32:
      i32_const(wrap_value(0xccccccccccccccccLL, size, type->kind == TY_FIXNUM && type->fixnum.is_unsigned));
      break;
    case WT_I64:
      ADD_CODE(OP_I64_CONST);
      ADD_LEB128((int64_t)0xccccccccccccccccLL);
      break;
    case WT_F32:
      ADD_CODE(OP_F32_CONST, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE);
      break;
    default:
      ADD_CODE(OP_F64_CONST, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE, ODD_BYTE);
      break;
    }
    ADD_CODE(OP_LOCAL_SET);
    ADD_ULEB128(varinfo->local.vreg->prim.local_index);
    return;
  }
  gen_bpofs(varinfo->local.vreg->non_prim.offset);
  i32_const(ODD_BYTE);
  i32_const(size);
  ADD_CODE(OP_0xFC, OPFC_MEMORY_FILL, 0);
}
