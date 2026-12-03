#include <stdlib.h>
#include <string.h>
#include "symtab.h"

/* ---------- functions ---------- */
static Func *funcs = NULL;

static char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *r = malloc(n);
    if (!r) { abort(); }
    memcpy(r, s, n);
    return r;
}

static Func *func_alloc(const char *name, Type ret) {
    Func *f = calloc(1, sizeof *f);
    if (!f) { abort(); }
    f->name = xstrdup(name);
    f->ret = ret;
    return f;
}

void symtab_init(void) {
    funcs = NULL;
}

Func *func_lookup(const char *name) {
    for (Func *f = funcs; f; f = f->next)
        if (strcmp(f->name, name) == 0) return f;
    return NULL;
}

Func *func_declare(const char *name, Type ret) {
    if (func_lookup(name)) return NULL;
    Func *f = func_alloc(name, ret);
    f->next = funcs;
    funcs = f;
    return f;
}

Func *func_dummy(const char *name, Type ret) {
    return func_alloc(name, ret);
}

/* ---------- variables ---------- */
typedef struct Var {
    char *name;
    Type  type;
    struct Var *next;
} Var;

static Var *vars = NULL;

void scope_enter(void) {
    scope_leave();            /* functions are never nested: clear the old one */
}

void scope_leave(void) {
    while (vars) {
        Var *n = vars->next;
        free(vars->name);
        free(vars);
        vars = n;
    }
}

int var_lookup(const char *name, Type *t) {
    for (Var *v = vars; v; v = v->next)
        if (strcmp(v->name, name) == 0) {
            if (t) *t = v->type;
            return 1;
        }
    return 0;
}

int var_declare(const char *name, Type t) {
    if (var_lookup(name, NULL)) return 0;
    Var *v = malloc(sizeof *v);
    if (!v) { abort(); }
    v->name = xstrdup(name);
    v->type = t;
    v->next = vars;
    vars = v;
    return 1;
}
