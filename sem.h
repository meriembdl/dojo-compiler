#ifndef SEM_H
#define SEM_H

typedef enum {
    TY_ERROR = 0,
    TY_INT,       /* Soto  */
    TY_FLOAT,     /* Uchi  */
    TY_STRING,    /* Kochi */
    TY_CHAR,      /* Chi   */
    TY_VOID       /* Void  */
} Type;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE,
    OP_AND, OP_OR
} BinOp;

const char *type_name(Type t);

/* ---- program ---- */
void sem_init(void);                    /* call once, before yyparse()      */
int  sem_finish(void);                  /* after yyparse(): 0 ok, 1 errors  */

/* ---- functions ----
 *  function: type IDENT '^_' {sem_func_begin($1,$2,@2.first_line);}
 *            params '_^' stmts END {sem_func_end(@5.first_line);}
 *  params:   type IDENT {sem_param($1,$2,@2.first_line);} ( '|' ... )
 *  hajime:   HAJIME {sem_main_begin();} stmts MATTE {sem_main_end();}      */
void sem_func_begin(Type ret, const char *name, int line);
void sem_param(Type t, const char *name, int line);
void sem_func_end(int line);
void sem_main_begin(void);
void sem_main_end(void);

/* ---- statements ---- */
void sem_declare(Type t, const char *name, Type init, int line);  /* Soto x : e */
void sem_assign(const char *name, Type value, int line);          /* x ~ e      */
void sem_incdec(const char *name, int is_inc, int line);          /* x /+  x /- */
void sem_print(Type value, int line);                             /* Kiai e     */
void sem_read(const char *name, int line);                        /* Ukemi x    */
void sem_condition(Type cond, int line);        /* after Renrakuwaza/Tomoe-nage cond */
void sem_loop_enter(void);                      /* Tomoe-nage ... Osaekomi    */
void sem_loop_leave(void);
void sem_break(int line);                       /* Kuzushi                    */
void sem_return(Type value, int has_value, int line);  /* Seoi-nage [expr]   */

/* ---- calls (nesting works: f ^_ g ^_ 1 _^ | 2 _^) ----
 *  call: IDENT '^_' {sem_call_begin($1,@1.first_line);}
 *        args '_^'  {$$ = sem_call_end(@1.first_line);}
 *  each argument:  expr {sem_call_arg($1,@1.first_line);}
 *  As a statement, ignore the returned type.                               */
void sem_call_begin(const char *name, int line);
void sem_call_arg(Type t, int line);
Type sem_call_end(int line);

/* ---- expressions (each returns the resulting Type) ---- */
Type sem_ident(const char *name, int line);
Type sem_binop(BinOp op, Type l, Type r, int line);
Type sem_not(Type t, int line);
Type sem_cast(Type from, Type to, int line);   /* e /tai-otchi/ Type */

#endif
