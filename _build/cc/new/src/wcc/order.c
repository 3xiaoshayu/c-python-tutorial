// The order in which the parts of an expression are worked out.
//
// C leaves it open whether the left or the right side of `a + f()` comes first, and programs that
// depend on it are wrong.  But beginners write them, and compare what they see here with what gcc
// prints:
//
//   printf("%d %d\n", next(), count);   arguments go from right to left
//   stack[top++] = pop() + pop();       the right side comes before the place it goes to
//   sum += visit(p);                    sum is read after the call
//   total = total + visit(p);           and here as well, but not in `total - visit(p)`
//   (++i) + (++i)                       a variable that lives in a register is read last of all
//
// So the order of gcc is taken over wherever it can make a difference; everything else stays as it is.

#include "../config.h"
#include "wcc.h"

#include <stdlib.h>  // free

#include "ast.h"
#include "diag.h"
#include "expr.h"
#include "fe_misc.h"  // curscope
#include "table.h"
#include "type.h"
#include "util.h"
#include "var.h"

typedef struct {
  bool reads, writes;  // Memory: everything but the variables in registers.
  bool all;            // There are statements in it, which could change any variable.
  bool area;           // A call that puts its arguments into the work area.
  Vector set;          // <VarInfo*> Variables in registers that get a new value.
} Effects;

static void order(Expr **pexpr);
static void look(const Expr *expr, Effects *e);

static VarInfo *find_var(const Expr *expr) {
  return expr->kind == EX_VAR ? scope_find(expr->var.scope, expr->var.name, NULL) : NULL;
}

// gcc keeps a local variable whose address is never taken in a "register", and copies it as late as possible.
static VarInfo *in_register(const Expr *expr) {
  VarInfo *varinfo = find_var(expr);
  if (varinfo == NULL || is_global_scope(expr->var.scope) || !is_local_storage(varinfo) ||
      (varinfo->storage & VS_REF_TAKEN) || !is_prim_type(varinfo->type) || (varinfo->type->qualifier & TQ_VOLATILE))
    return NULL;
  return varinfo;
}

static bool is_place(const Expr *expr) {
  return expr->kind == EX_VAR || expr->kind == EX_DEREF || expr->kind == EX_MEMBER;
}

static bool is_builtin(const Expr *expr) {
  const Expr *func = expr->funcall.func;
  return func->kind == EX_VAR && is_global_scope(func->var.scope) &&
         table_try_get(&builtin_function_table, func->var.name, NULL);
}

static void add_set(Effects *e, VarInfo *varinfo) {
  if (!vec_contains(&e->set, varinfo))
    vec_push(&e->set, varinfo);
}

static void unknown(Effects *e) {
  e->reads = e->writes = e->all = e->area = true;
}

// What it takes to find the place, not to read it.
static void look_place(const Expr *expr, Effects *e) {
  switch (expr->kind) {
  case EX_VAR:
    break;
  case EX_DEREF:
    look(expr->unary.sub, e);
    break;
  case EX_MEMBER:
    look_place(expr->member.target, e);
    break;
  default:
    look(expr, e);
    break;
  }
}

static void look_write(const Expr *place, Effects *e) {
  VarInfo *varinfo = in_register(place);
  if (varinfo != NULL)
    add_set(e, varinfo);
  else
    e->writes = true;
}

static void look_args(const Vector *args, Effects *e) {
  for (int i = 0; i < args->len; ++i)
    look(args->data[i], e);
}

static void look(const Expr *expr, Effects *e) {
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR:
    break;
  case EX_VAR: case EX_DEREF: case EX_MEMBER:
    look_place(expr, e);
    if (expr->type->kind != TY_ARRAY && expr->type->kind != TY_FUNC && in_register(expr) == NULL)
      e->reads = true;
    break;
  case EX_REF:
    look_place(expr->unary.sub, e);
    break;
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST:
    look(expr->unary.sub, e);
    break;
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    look(expr->unary.sub, e);
    look_write(expr->unary.sub, e);
    break;
  case EX_ASSIGN:
    look_place(expr->bop.lhs, e);
    look(expr->bop.rhs, e);
    look_write(expr->bop.lhs, e);
    break;
  case EX_TERNARY:
    look(expr->ternary.cond, e);
    look(expr->ternary.tval, e);
    look(expr->ternary.fval, e);
    break;
  case EX_FUNCALL:
    if (bounded_index(expr) != NULL) {
      look(bounded_index(expr), e);
      break;
    }
    look(expr->funcall.func, e);
    look_args(expr->funcall.args, e);
    e->reads = e->writes = true;
    if (is_builtin(expr) || calc_funcall_work_size((Expr*)expr) > 0)
      e->area = true;
    break;
  case EX_INLINED: case EX_COMPLIT: case EX_BLOCK:
    unknown(e);
    break;
  default:
    look(expr->bop.lhs, e);
    look(expr->bop.rhs, e);
    break;
  }
}

static Effects effects_of(const Expr *expr) {
  Effects e = {0};
  look(expr, &e);
  return e;
}

static Effects effects_of_place(const Expr *expr) {
  Effects e = {0};
  look_place(expr, &e);
  return e;
}

static bool has_effects(const Effects *e) {
  return e->writes || e->all || e->set.len > 0;
}

// Does one of the variables appear?
static bool uses(const Expr *expr, const Vector *set) {
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR:
    return false;
  case EX_VAR:
    return vec_contains((Vector*)set, find_var(expr));
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST: case EX_REF: case EX_DEREF:
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    return uses(expr->unary.sub, set);
  case EX_MEMBER:
    return uses(expr->member.target, set);
  case EX_TERNARY:
    return uses(expr->ternary.cond, set) || uses(expr->ternary.tval, set) || uses(expr->ternary.fval, set);
  case EX_FUNCALL:
    if (uses(expr->funcall.func, set))
      return true;
    for (int i = 0; i < expr->funcall.args->len; ++i) {
      if (uses(expr->funcall.args->data[i], set))
        return true;
    }
    return false;
  case EX_INLINED: case EX_COMPLIT: case EX_BLOCK:
    return true;
  default:
    return uses(expr->bop.lhs, set) || uses(expr->bop.rhs, set);
  }
}

// Could it be seen which of the two comes first?
static bool clash(const Expr *x, const Effects *ex, const Expr *y, const Effects *ey) {
  return (ex->writes && (ey->reads || ey->writes)) || (ey->writes && ex->reads) || ex->all || ey->all ||
         (ex->set.len > 0 && uses(y, &ex->set)) || (ey->set.len > 0 && uses(x, &ey->set));
}

static Expr *then(Expr *before, Expr *expr) {
  return before == NULL ? expr : new_expr_bop(EX_COMMA, expr->type, expr->token, before, expr);
}

// Works the expression out now, and puts a temporary variable into its place.
static void hoist(Expr **pexpr, Expr **pbefore) {
  Expr *expr = *pexpr;
  Type *type = expr->type;
  if (expr->kind == EX_COMPLIT) {
    *pbefore = then(*pbefore, expr);
    *pexpr = expr->complit.var;
    return;
  }
  if (type->kind == TY_ARRAY)
    type = array_to_ptr(type);
  else if (type->kind == TY_FUNC)
    type = ptrof(type);
  Expr *tmp = alloc_tmp_var(curscope, type);
  *pbefore = then(*pbefore, new_expr_bop(EX_ASSIGN, type, expr->token, tmp, expr));
  *pexpr = tmp;
}

// Something that changes a variable in a register, or just reads it: from then on its value is the variable itself.
// With `any`, for every variable: this is how a[i] = ++count works.
static bool split_any(Expr *expr, Expr **pbefore, Expr **pvalue, bool any) {
  *pbefore = expr;
  switch (expr->kind) {
  case EX_VAR:
    *pbefore = NULL;
    *pvalue = expr;
    return any || in_register(expr) != NULL;
  case EX_PREINC: case EX_PREDEC:
    *pvalue = expr->unary.sub;
    return in_register(expr->unary.sub) != NULL || (any && expr->unary.sub->kind == EX_VAR);
  case EX_ASSIGN:
    *pvalue = expr->bop.lhs;
    return in_register(expr->bop.lhs) != NULL || (any && expr->bop.lhs->kind == EX_VAR);
  case EX_COMMA:
    if (split_any(expr->bop.rhs, pbefore, pvalue, any)) {
      *pbefore = *pbefore == NULL ? expr->bop.lhs : then(expr->bop.lhs, *pbefore);
      return true;
    }
    return false;
  default:
    return false;
  }
}

static bool split(Expr *expr, Expr **pbefore, Expr **pvalue) {
  return split_any(expr, pbefore, pvalue, false);
}

static bool is_constant(const Expr *expr) {
  return expr->kind == EX_FIXNUM || expr->kind == EX_FLONUM || expr->kind == EX_STR ||
         (expr->kind == EX_VAR && (expr->type->kind == TY_ARRAY || expr->type->kind == TY_FUNC));
}

// Works out what an operand needs; variables in registers are left where they are.
static void settle(Expr **pexpr, Expr **pbefore) {
  Expr *before, *value;
  if (is_constant(*pexpr))
    return;
  if (split(*pexpr, &before, &value)) {
    if (before != NULL)
      *pbefore = then(*pbefore, before);
    *pexpr = value;
  } else {
    hoist(pexpr, pbefore);
  }
}

static int int_size(const Type *type) {
  return is_fixnum(type) || type->kind == TY_PTR ? (int)type_size(type) : 0;
}

// g, (unsigned)g; or (int)c if only that much of the result is wanted; or u + 1, the 1 is added at the end.
static bool is_plain_var(const Expr *expr, int narrow) {
  for (;;) {
    if (expr->kind == EX_CAST && int_size(expr->type) > 0) {
      int size = int_size(expr->unary.sub->type);
      if (size != int_size(expr->type) && size != narrow)
        return false;
      expr = expr->unary.sub;
    } else if ((expr->kind == EX_ADD || expr->kind == EX_SUB) && is_fixnum(expr->type) && is_unsigned(expr->type) &&
               expr->bop.rhs->kind == EX_FIXNUM) {
      expr = expr->bop.lhs;
    } else {
      return expr->kind == EX_VAR && is_prim_type(expr->type);
    }
  }
}

// gcc puts a plain variable last if the sides can be swapped: g + f() becomes f() + g, g < f() becomes f() > g.
static bool can_swap(const Expr *expr) {
  switch (expr->kind) {
  case EX_ADD:
    return expr->type->kind != TY_PTR;
  case EX_MUL: case EX_BITAND: case EX_BITOR: case EX_BITXOR:
  case EX_EQ: case EX_NE: case EX_LT: case EX_LE: case EX_GE: case EX_GT:
    return true;
  default:
    return false;
  }
}

static bool is_operator(enum ExprKind kind) {
  return kind >= EX_ADD && kind <= EX_GT;
}

// x += f() has become x = x + f(), with one and the same x.
static Expr *compound(Expr *assign) {
  if (assign->kind != EX_ASSIGN)
    return NULL;
  Expr *value = assign->bop.rhs;
  while (value->kind == EX_CAST || (value->kind == EX_NE && is_bool(assign->bop.lhs->type) && is_constant(value->bop.rhs)))
    value = value->kind == EX_CAST ? value->unary.sub : value->bop.lhs;
  if (!is_operator(value->kind))
    return NULL;
  const Expr *x = value->bop.lhs;
  while (x->kind == EX_CAST)
    x = x->unary.sub;
  return x == assign->bop.lhs ? value : NULL;
}

// And a[i] += f() has become (p = &a[i], *p = *p + f()), or (p = &a[i], (*p = *p + f()) != 0) in an `if`.
static Expr *compound_place(Expr *expr) {
  if (expr->kind != EX_COMMA || expr->bop.lhs->kind != EX_ASSIGN)
    return NULL;
  Expr *assign = expr->bop.rhs;
  while (assign->kind == EX_CAST || (assign->kind == EX_NE && is_constant(assign->bop.rhs)))
    assign = assign->kind == EX_CAST ? assign->unary.sub : assign->bop.lhs;
  Expr *value = compound(assign);
  return value != NULL && assign->bop.lhs->kind == EX_DEREF && assign->bop.lhs->unary.sub == expr->bop.lhs->bop.lhs ? value : NULL;
}

// gcc turns `a + (x, y)` into `x, a + y`; and there is a comma in `a + (s += f())` as well: t = f(), a + (s += t).
static bool pull(Expr **pexpr, Expr **pbefore) {
  Expr *expr = *pexpr, *value = expr->kind == EX_COMMA ? compound_place(expr) : compound(expr);
  if (value != NULL) {
    Effects r = effects_of(value->bop.rhs);
    if (!has_effects(&r))
      return false;
    if (pbefore != NULL) {
      order(&value->bop.rhs);
      hoist(&value->bop.rhs, pbefore);
    }
    return true;
  }
  switch (expr->kind) {
  case EX_POS: case EX_NEG: case EX_BITNOT: case EX_CAST:
    return pull(&expr->unary.sub, pbefore);
  case EX_COMMA:
    if (expr->op != OP_COMMA)
      return false;
    if (pbefore != NULL) {
      order(&expr->bop.lhs);
      *pbefore = then(*pbefore, expr->bop.lhs);
      *pexpr = expr->bop.rhs;
      pull(pexpr, pbefore);
    }
    return true;
  default:
    if (!is_operator(expr->kind))
      return false;
    bool l = pull(&expr->bop.lhs, pbefore), r = pull(&expr->bop.rhs, pbefore);
    return l || r;
  }
}

static void order_operator(Expr **pexpr, int narrow) {
  Expr *expr = *pexpr, *before = NULL;
  if (pull(&expr->bop.lhs, NULL) || pull(&expr->bop.rhs, NULL)) {
    pull(&expr->bop.lhs, &before);
    pull(&expr->bop.rhs, &before);
  }
  order(&expr->bop.lhs);
  order(&expr->bop.rhs);
  Expr **plhs = &expr->bop.lhs, *rhs = expr->bop.rhs, *first, *value;
  Effects r = effects_of(rhs);
  if (expr->kind == EX_ADD && (*plhs)->kind == EX_NEG) {  // -f() + g() is g() - f()
    Effects l = effects_of(*plhs);
    if ((has_effects(&l) || has_effects(&r)) && clash(*plhs, &l, rhs, &r))
      hoist(&expr->bop.rhs, &before);
  } else if (has_effects(&r)) {
    if (expr->kind >= EX_EQ && (*plhs)->kind == EX_CAST && rhs->kind == EX_CAST) {
      // Two numbers of type short: they are compared as they are.
      const Type *type = (*plhs)->unary.sub->type;
      if (is_fixnum(type) && type_size(type) < type_size((*plhs)->type) &&
          same_type_without_qualifier(type, rhs->unary.sub->type, true))
        plhs = &(*plhs)->unary.sub;
    } else if ((expr->kind == EX_BITAND || expr->kind == EX_BITOR || expr->kind == EX_BITXOR) && (*plhs)->kind == EX_CAST &&
               narrow > 0 && int_size((*plhs)->unary.sub->type) == narrow) {
      plhs = &(*plhs)->unary.sub;
    }
    bool late = split(*plhs, &first, &value);
    if (!late && can_swap(expr) && is_plain_var(*plhs, narrow)) {
      late = true;
      first = NULL;
      value = *plhs;
    }
    if (late) {
      Effects l = effects_of(value);
      if (clash(value, &l, rhs, &r)) {
        *plhs = value;
        if (first != NULL)
          before = then(before, first);
        hoist(&expr->bop.rhs, &before);
      }
    }
  }
  *pexpr = then(before, expr);
}

static bool order_args(Vector *args, Expr **pbefore, bool force) {
  int n = args->len;
  Effects *effects = n > 0 ? calloc_or_die(sizeof(*effects) * n) : NULL;
  for (int i = 0; i < n; ++i) {
    effects[i] = effects_of(args->data[i]);
    for (int j = 0; j < i && !force; ++j)
      force = clash(args->data[j], &effects[j], args->data[i], &effects[i]);
  }
  if (force) {
    for (int i = n; --i >= 0; ) {
      Expr **parg = (Expr**)&args->data[i];
      bool now = has_effects(&effects[i]);
      if (!now && (*parg)->type->kind == TY_STRUCT)
        continue;  // Copied when everything else is done.
      for (int j = 0; j < i && !now; ++j)
        now = has_effects(&effects[j]) && clash(args->data[j], &effects[j], *parg, &effects[i]);
      if (now)
        settle(parg, pbefore);
    }
  }
  free(effects);
  return force;
}

static void order_call(Expr **pexpr) {
  Expr *expr = *pexpr;
  Vector *args = expr->funcall.args;
  if (bounded_index(expr) != NULL) {
    order((Expr**)&args->data[0]);
    return;
  }
  order(&expr->funcall.func);
  for (int i = 0; i < args->len; ++i)
    order((Expr**)&args->data[i]);
  if (is_builtin(expr))
    return;

  Expr *before = NULL;
  if (!is_constant(expr->funcall.func)) {
    Effects f = effects_of(expr->funcall.func), a = {0};
    look_args(args, &a);
    bool late = false;
    for (int i = 0; i < args->len; ++i) {
      Effects e = effects_of(args->data[i]);
      late = late || clash(expr->funcall.func, &f, args->data[i], &e);
    }
    if (late && in_register(expr->funcall.func) == NULL)
      hoist(&expr->funcall.func, &before);
  }

  // Both this call and one inside of it put their arguments into the work area.
  bool force = false;
  if (calc_funcall_work_size(expr) > 0) {
    Effects a = {0};
    look_args(args, &a);
    force = a.area;
  }
  order_args(args, &before, force);
  *pexpr = then(before, expr);
}

// First of all the right side, with everything it does.
static void order_compound(Expr **pexpr, Expr **pplace, Expr *value) {
  if (pplace != NULL)
    order(pplace);
  order(&value->bop.rhs);
  const Expr *place = pplace != NULL ? *pplace : value->bop.lhs;
  Effects r = effects_of(value->bop.rhs), l = effects_of(place);
  l.reads = l.reads || pplace != NULL;
  Expr *before = NULL;
  if (has_effects(&r) && clash(value->bop.rhs, &r, place, &l))
    hoist(&value->bop.rhs, &before);
  *pexpr = then(before, *pexpr);
}

static void order_place(Expr **pexpr) {
  Expr *expr = *pexpr;
  switch (expr->kind) {
  case EX_VAR:     break;
  case EX_DEREF:   order(&expr->unary.sub); break;
  case EX_MEMBER:  order_place(&expr->member.target); break;
  default:         order(pexpr); break;
  }
}

static void order_assign(Expr **pexpr) {
  Expr *expr = *pexpr;
  Expr *value = compound(expr);
  if (value != NULL) {
    order_compound(pexpr, NULL, value);
    return;
  }

  order_place(&expr->bop.lhs);
  order(&expr->bop.rhs);
  Expr *lhs = expr->bop.lhs;
  if (lhs->kind == EX_VAR)
    return;

  // a[i] = ...: does it matter whether the place or the value comes first?
  Effects l = effects_of_place(lhs), r = effects_of(expr->bop.rhs);
  if ((!has_effects(&l) && !has_effects(&r)) || !clash(lhs, &l, expr->bop.rhs, &r))
    return;

  Expr **prhs = &expr->bop.rhs;
  while ((*prhs)->kind == EX_CAST && (*prhs)->type->kind == TY_PTR && (*prhs)->unary.sub->type->kind == TY_PTR)
    prhs = &(*prhs)->unary.sub;
  Expr *rhs = *prhs, *before = NULL, *late, *var;
  if (rhs->kind == EX_COMMA) {
    before = rhs->bop.lhs;
    *prhs = rhs = rhs->bop.rhs;
  }
  if (rhs->kind == EX_FUNCALL && !is_builtin(rhs)) {
    // a[i] = f(i++): arguments, place, call
    Vector *args = rhs->funcall.args;
    bool matters = false;
    for (int i = 0; i < args->len && !matters; ++i) {
      Effects a = effects_of(args->data[i]);
      matters = (has_effects(&a) || has_effects(&l)) && clash(lhs, &l, args->data[i], &a);
    }
    for (int i = args->len; matters && --i >= 0; ) {
      if (((Expr*)args->data[i])->type->kind != TY_STRUCT)
        settle((Expr**)&args->data[i], &before);
    }
  } else if (is_place(rhs)) {
    // *p++ = *q++: both places, then the value goes over
    Effects a = effects_of_place(rhs);
    if (has_effects(&a) && clash(lhs, &l, rhs, &a)) {
      Expr *ref = new_expr_unary(EX_REF, ptrof(rhs->type), rhs->token, rhs);
      hoist(&ref, &before);
      *prhs = new_expr_unary(EX_DEREF, rhs->type, rhs->token, ref);
    }
  } else if (split_any(rhs, &late, &var, true)) {
    *prhs = var;
    if (late != NULL)
      before = before == NULL ? late : then(before, late);
  } else if (is_operator(rhs->kind)) {
    // a[i++] = i + 1: operands, place, addition
    settle(&rhs->bop.lhs, &before);
    settle(&rhs->bop.rhs, &before);
  } else if (rhs->kind == EX_CAST || rhs->kind == EX_NEG || rhs->kind == EX_BITNOT) {
    settle(&rhs->unary.sub, &before);
  } else if (!is_constant(rhs)) {
    hoist(prhs, &before);
  }
  *pexpr = then(before, expr);
}

static void order(Expr **pexpr) {
  Expr *expr = *pexpr;
  switch (expr->kind) {
  case EX_FIXNUM: case EX_FLONUM: case EX_STR: case EX_VAR:
    break;
  case EX_REF:
    order_place(&expr->unary.sub);
    break;
  case EX_DEREF: case EX_POS: case EX_BITNOT:
    order(&expr->unary.sub);
    break;
  case EX_NEG:
    order(&expr->unary.sub);
    if (expr->unary.sub->kind == EX_SUB && is_fixnum(expr->type)) {  // -(f() - g()) is g() - f()
      Expr *sub = expr->unary.sub, *before = NULL;
      Effects l = effects_of(sub->bop.lhs), r = effects_of(sub->bop.rhs);
      if ((has_effects(&l) || has_effects(&r)) && clash(sub->bop.lhs, &l, sub->bop.rhs, &r))
        hoist(&sub->bop.rhs, &before);
      *pexpr = then(before, expr);
    }
    break;
  case EX_PREINC: case EX_PREDEC: case EX_POSTINC: case EX_POSTDEC:
    order_place(&expr->unary.sub);
    break;
  case EX_CAST:
    if (same_type_without_qualifier(expr->type, expr->unary.sub->type, true)) {
      *pexpr = expr->unary.sub;  // (int)i
      order(pexpr);
      break;
    }
    if (is_operator(expr->unary.sub->kind) && int_size(expr->type) > 0 &&
        int_size(expr->type) < int_size(expr->unary.sub->type))
      order_operator(&expr->unary.sub, int_size(expr->type));
    else
      order(&expr->unary.sub);
    break;
  case EX_MEMBER:
    order(&expr->member.target);
    break;
  case EX_ASSIGN:
    order_assign(pexpr);
    break;
  case EX_COMMA:
    {
      Expr *value = compound_place(expr);
      if (value != NULL) {
        order_compound(pexpr, &expr->bop.lhs->bop.rhs, value);
        break;
      }
      order(&expr->bop.lhs);
      order(&expr->bop.rhs);
    }
    break;
  case EX_LOGAND: case EX_LOGIOR:
    order(&expr->bop.lhs);
    order(&expr->bop.rhs);
    break;
  case EX_EXPECT:
    order(&expr->bop.lhs);
    break;
  case EX_TERNARY:
    order(&expr->ternary.cond);
    order(&expr->ternary.tval);
    order(&expr->ternary.fval);
    break;
  case EX_FUNCALL:
    order_call(pexpr);
    break;
  case EX_INLINED:
    {
      Vector *args = expr->inlined.args;
      for (int i = 0; i < args->len; ++i)
        order((Expr**)&args->data[i]);
      Expr *before = NULL;
      order_args(args, &before, false);
      *pexpr = then(before, expr);
    }
    break;
  case EX_COMPLIT: case EX_BLOCK:  // The statements inside have their turn later.
    break;
  default:
    order_operator(pexpr, 0);
    break;
  }
}

void order_expr(Expr **pexpr) {
  Effects e = effects_of(*pexpr);
  if (has_effects(&e))
    order(pexpr);
}
