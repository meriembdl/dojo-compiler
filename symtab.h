#ifndef SYMTAB_H
#define SYMTAB_H

#include "sem.h"

#define MAX_PARAMS 16

/* ---- function table ---- */
typedef struct Func {
    char *name;
    Type  ret;
    int   nparams;
    Type  ptypes[MAX_PARAMS];
    int   has_return;        /* a Seoi-nage with a valid value was seen */
    struct Func *next;
} Func;

void  symtab_init(void);

/* Registers a function. Returns NULL if the name already exists. */
Func *func_declare(const char *name, Type ret);
Func *func_lookup(const char *name);
/* A function that is NOT in the table: lets us keep checking the body of a
   duplicate function without polluting the table. */
Func *func_dummy(const char *name, Type ret);

/* ---- variable scope (one scope per function, one for hajime) ---- */
void scope_enter(void);                       /* start a fresh, empty scope */
void scope_leave(void);                       /* drop the current scope     */
int  var_declare(const char *name, Type t);   /* 1 = ok, 0 = already exists */
int  var_lookup(const char *name, Type *t);   /* 1 = found, 0 = undeclared  */

#endif
