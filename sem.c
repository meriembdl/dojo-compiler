#include <stdio.h>
#include <stdlib.h>
#include "sem.h"
#include "symtab.h"
#include "errors.h"

/* ---------- state ---------- */
static Func *cur_func = NULL;     /* NULL while inside hajime */
static int   loop_depth = 0;

#define MAX_CALL_DEPTH 64
typedef struct { Func *f; const char *name; int argn; } CallFrame;
static CallFrame calls[MAX_CALL_DEPTH];
static int ncalls = 0;

/* ---------- helpers ---------- */
const char *type_name(Type t) {
    switch (t) {
        case TY_INT:    return "Soto";
        case TY_FLOAT:  return "Uchi";
        case TY_STRING: return "Kochi";
        case TY_CHAR:   return "Chi";
        case TY_VOID:   return "Void";
        default:        return "<error>";
    }
}

static int is_num(Type t) { return t == TY_INT || t == TY_FLOAT; }

/* can a value of type `from` be stored in something of type `to`? */
static int assignable(Type to, Type from) {
    return to == from || (to == TY_FLOAT && from == TY_INT);
}

static const char *op_str(BinOp op) {
    static const char *s[] = { "+", "-", "*", "/", "%", "<", ">", "<=", ">=",
                               "==", "!=", "AND", "OR" };
    return s[op];
}

/* ---------- program ---------- */
void sem_init(void) {
    symtab_init();
    cur_func = NULL;
    loop_depth = 0;
    ncalls = 0;
}

int sem_finish(void) {
    return error_count() > 0 ? 1 : 0;
}

/* ---------- functions ---------- */
void sem_func_begin(Type ret, const char *name, int line) {
    loop_depth = 0;
    Func *f = func_declare(name, ret);
    if (!f) {
        report_error(line, "duplicate function '%s'", name);
        f = func_dummy(name, ret);
    }
    cur_func = f;
    scope_enter();
}

void sem_param(Type t, const char *name, int line) {
    if (!cur_func) return;
    if (t == TY_VOID) {
        report_error(line, "parameter '%s' cannot be Void", name);
        t = TY_ERROR;
    }
    if (!var_declare(name, t))
        report_error(line, "duplicate parameter '%s'", name);
    if (cur_func->nparams < MAX_PARAMS)
        cur_func->ptypes[cur_func->nparams++] = t;
    else
        report_error(line, "too many parameters (max %d)", MAX_PARAMS);
}

void sem_func_end(int line) {
    if (cur_func && cur_func->ret != TY_VOID && !cur_func->has_return)
        report_error(line, "function '%s' must return a %s value",
                     cur_func->name, type_name(cur_func->ret));
    scope_leave();
    cur_func = NULL;
}

void sem_main_begin(void) {
    cur_func = NULL;
    loop_depth = 0;
    scope_enter();
}

void sem_main_end(void) {
    scope_leave();
}

/* ---------- statements ---------- */
void sem_declare(Type t, const char *name, Type init, int line) {
    if (t == TY_VOID) {
        report_error(line, "variable '%s' cannot be Void", name);
        t = TY_ERROR;
    }
    if (!var_declare(name, t))
        report_error(line, "duplicate variable '%s'", name);
    else if (t != TY_ERROR && init != TY_ERROR && !assignable(t, init))
        report_error(line, "cannot initialize '%s' (%s) with a %s value",
                     name, type_name(t), type_name(init));
}

void sem_assign(const char *name, Type value, int line) {
    Type t;
    if (!var_lookup(name, &t)) {
        report_error(line, "undeclared variable '%s'", name);
        return;
    }
    if (t != TY_ERROR && value != TY_ERROR && !assignable(t, value))
        report_error(line, "cannot assign a %s value to '%s' (%s)",
                     type_name(value), name, type_name(t));
}

void sem_incdec(const char *name, int is_inc, int line) {
    Type t;
    if (!var_lookup(name, &t)) {
        report_error(line, "undeclared variable '%s'", name);
        return;
    }
    if (t != TY_ERROR && !is_num(t))
        report_error(line, "operator '%s' requires a numeric variable, '%s' is %s",
                     is_inc ? "/+" : "/-", name, type_name(t));
}

void sem_print(Type value, int line) {
    if (value == TY_VOID)
        report_error(line, "cannot print a Void value");
}

void sem_read(const char *name, int line) {
    if (!var_lookup(name, NULL))
        report_error(line, "undeclared variable '%s'", name);
}

void sem_condition(Type cond, int line) {
    if (cond != TY_ERROR && cond != TY_INT)
        report_error(line, "condition must be Soto, got %s", type_name(cond));
}

void sem_loop_enter(void) { loop_depth++; }
void sem_loop_leave(void) { if (loop_depth > 0) loop_depth--; }

void sem_break(int line) {
    if (loop_depth == 0)
        report_error(line, "'Kuzushi' used outside a loop");
}

void sem_return(Type value, int has_value, int line) {
    if (!cur_func) {
        report_error(line, "'Seoi-nage' used outside a function");
        return;
    }
    if (cur_func->ret == TY_VOID) {
        if (has_value)
            report_error(line, "Void function '%s' cannot return a value",
                         cur_func->name);
        return;
    }
    cur_func->has_return = 1;
    if (!has_value)
        report_error(line, "function '%s' must return a %s value",
                     cur_func->name, type_name(cur_func->ret));
    else if (value != TY_ERROR && !assignable(cur_func->ret, value))
        report_error(line, "return type mismatch in '%s': expected %s, got %s",
                     cur_func->name, type_name(cur_func->ret), type_name(value));
}

/* ---------- calls ---------- */
void sem_call_begin(const char *name, int line) {
    if (ncalls >= MAX_CALL_DEPTH) {
        report_error(line, "calls nested too deeply");
        return;
    }
    Func *f = func_lookup(name);
    if (!f)
        report_error(line, "undeclared function '%s'", name);
    else if (f == cur_func)
        report_error(line, "recursion is not allowed: '%s' calls itself", name);
    calls[ncalls].f = f;
    calls[ncalls].name = name;
    calls[ncalls].argn = 0;
    ncalls++;
}

void sem_call_arg(Type t, int line) {
    if (ncalls == 0) return;
    CallFrame *c = &calls[ncalls - 1];
    c->argn++;
    if (!c->f || t == TY_ERROR) return;
    if (c->argn <= c->f->nparams) {
        Type want = c->f->ptypes[c->argn - 1];
        if (want != TY_ERROR && !assignable(want, t))
            report_error(line, "argument %d of '%s': expected %s, got %s",
                         c->argn, c->f->name, type_name(want), type_name(t));
    }
}

Type sem_call_end(int line) {
    if (ncalls == 0) return TY_ERROR;
    CallFrame c = calls[--ncalls];
    if (!c.f) return TY_ERROR;
    if (c.argn != c.f->nparams)
        report_error(line, "function '%s' expects %d argument(s), got %d",
                     c.f->name, c.f->nparams, c.argn);
    return c.f->ret;
}

/* ---------- expressions ---------- */
Type sem_ident(const char *name, int line) {
    Type t;
    if (!var_lookup(name, &t)) {
        report_error(line, "undeclared variable '%s'", name);
        return TY_ERROR;
    }
    return t;
}

Type sem_binop(BinOp op, Type l, Type r, int line) {
    if (l == TY_ERROR || r == TY_ERROR) return TY_ERROR;

    switch (op) {
    case OP_ADD:
        if (l == TY_STRING && r == TY_STRING) return TY_STRING;
        /* fall through */
    case OP_SUB: case OP_MUL: case OP_DIV:
        if (is_num(l) && is_num(r))
            return (l == TY_FLOAT || r == TY_FLOAT) ? TY_FLOAT : TY_INT;
        break;
    case OP_MOD:
        if (l == TY_INT && r == TY_INT) return TY_INT;
        break;
    case OP_LT: case OP_GT: case OP_LE: case OP_GE: case OP_EQ: case OP_NE:
        if ((is_num(l) && is_num(r)) || (l == r && l != TY_VOID)) return TY_INT;
        break;
    case OP_AND: case OP_OR:
        if (l == TY_INT && r == TY_INT) return TY_INT;
        break;
    }
    report_error(line, "operator '%s' cannot be applied to %s and %s",
                 op_str(op), type_name(l), type_name(r));
    return TY_ERROR;
}

Type sem_not(Type t, int line) {
    if (t == TY_ERROR) return TY_ERROR;
    if (t != TY_INT) {
        report_error(line, "operator 'NOT' requires Soto, got %s", type_name(t));
        return TY_ERROR;
    }
    return TY_INT;
}

Type sem_cast(Type from, Type to, int line) {
    if (from == TY_ERROR) return TY_ERROR;
    int ok = 0;
    if (to == TY_STRING && from != TY_VOID)                         ok = 1;
    else if (from == TY_INT   && (to == TY_FLOAT || to == TY_CHAR)) ok = 1;
    else if (from == TY_FLOAT && to == TY_INT)                      ok = 1;
    else if (from == TY_CHAR  && to == TY_INT)                      ok = 1;
    if (!ok) {
        report_error(line, "cannot cast %s to %s", type_name(from), type_name(to));
        return TY_ERROR;
    }
    return to;
}
