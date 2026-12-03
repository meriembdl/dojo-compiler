# DOJO — Lexer and Semantic Layer: Guide for Person B (parser)

Written by Person A. It covers what the lexer gives you, every `sem_*` function you call from `parser.y`, and a grammar skeleton you can copy.

Files from A: `lexer.l`, `sem.h`, `sem.c`, `symtab.h`, `symtab.c`, `errors.h`, `errors.c`.
Files from you: `parser.y`, `main.c`, `Makefile`, `tests/`.

---

## 1. Quick summary

1. The lexer returns the tokens in section 2 and fills `yylval` and `yylloc`.
2. You declare the same tokens and the `%union` in `parser.y`, and turn on `%locations`.
3. In your grammar actions, you call `sem_*` functions. Expressions **return a `Type`**, so every expression nonterminal is `<type>`.
4. You never print semantic errors yourself and never count them. `sem.c` does it through `report_error`.
5. In `main.c`, call `sem_init()` before `yyparse()` and return the result of `sem_finish()` at the end.
6. Every `sem_*` function takes a **line number**. Use `@n.first_line`.

---

## 2. What the lexer gives you

### Tokens (names must match exactly)

| Group | Tokens |
|---|---|
| Program | `HAJIME` `MATTE` |
| Type keywords | `T_INT` (Soto) `T_FLOAT` (Uchi) `T_STRING` (Kochi) `T_CHAR` (Chi) `T_VOID` (Void) |
| Statements | `PRINT` (Kiai) `READ` (Ukemi) `IF` (Renrakuwaza) `ELSE` (Kaeshi) `LOOP` (Tomoe-nage) `BREAK` (Kuzushi) `RETURN` (Seoi-nage) `END` (Osaekomi) |
| Logic | `AND` `OR` `NOT` |
| Special ops | `CAST` (`/tai-otchi/`) `INC` (`/+`) `DEC` (`/-`) |
| Delimiters | `OPENPARENTH` (`^_`) `CLOSEPARENTH` (`_^`) `BAR` (`\|`) `OPENGR` (`(`) `CLOSEGR` (`)`) |
| Assignment | `DECLAREINIT` (`:`) `ASSIGN` (`~`) |
| Comparison | `EQ` `NE` `GE` `LE` `GT` `LT` |
| Arithmetic | `PLUS` `MINUS` `STAR` `SLASH` `MOD` |
| Names | `IDENT` |
| Literals | `INT_LIT` `FLOAT_LIT` `STRING_LIT` `CHAR_LIT` |

Type keywords (`T_*`) and literals (`*_LIT`) are different tokens on purpose, so `Soto x : 5` can be parsed without a conflict.

### Values in `yylval`

| Token | Member | Notes |
|---|---|---|
| `IDENT` | `str` | already **lowercased**; `malloc`'d |
| `STRING_LIT` | `str` | text between the quotes, quotes removed; `malloc`'d |
| `INT_LIT` | `ival` | |
| `FLOAT_LIT` | `fval` | |
| `CHAR_LIT` | `cval` | the character between the quotes |

`sem.c` copies the names it keeps, so you may `free()` the `str` values or ignore them.

### Lines
Every token sets `yylloc.first_line`. That gives you `@n.first_line` in actions, so `parser.y` **must** have `%locations`.

### Lexical errors
Unterminated string, bad char literal and unknown character are reported by the lexer itself (through `report_error`). It produces no token for them and keeps going.

---

## 3. Required setup in `parser.y`

```yacc
%locations

%code requires {
    #include "sem.h"      /* gives the Type enum used in the union */
}

%union {
    char *str;
    int   ival;
    float fval;
    char  cval;
    Type  type;           /* result of expressions, types and calls */
}

%token HAJIME MATTE
%token T_INT T_FLOAT T_STRING T_CHAR T_VOID
%token PRINT READ IF ELSE LOOP BREAK RETURN END
%token AND OR NOT CAST INC DEC
%token OPENPARENTH CLOSEPARENTH BAR OPENGR CLOSEGR
%token DECLAREINIT ASSIGN
%token EQ NE GE LE GT LT PLUS MINUS STAR SLASH MOD
%token <str>  IDENT STRING_LIT
%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <cval> CHAR_LIT

%type <type> type expr call
```

Precedence (README §4, lowest to highest):

```yacc
%left  OR
%left  AND
%nonassoc EQ NE LT GT LE GE
%left  PLUS MINUS
%left  STAR SLASH MOD
%right NOT
%left  CAST
```

---

## 4. Function reference

`line` is always the source line: use `@n.first_line` of the relevant symbol.

### 4.1 Program

| Function | When to call | What it does |
|---|---|---|
| `void sem_init(void)` | once in `main`, before `yyparse()` | resets the tables and counters |
| `int sem_finish(void)` | once in `main`, after `yyparse()` | returns `0` if no semantic error was reported, `1` otherwise |

### 4.2 Functions

| Function | When to call | What it checks |
|---|---|---|
| `sem_func_begin(Type ret, const char *name, int line)` | after reading `type IDENT ^_` | registers the function; **duplicate function** error; opens a new variable scope |
| `sem_param(Type t, const char *name, int line)` | once per parameter | declares it in the function scope; **duplicate parameter**; parameter cannot be `Void` |
| `sem_func_end(int line)` | at `Osaekomi` of the function | **non-`Void` function without a valid `Seoi-nage`**; closes the scope |
| `sem_main_begin(void)` | right after `hajime` | opens the scope for the main program |
| `sem_main_end(void)` | at `matte` | closes it |

The function is registered at `sem_func_begin`, before its body is read. That is how a call to itself is caught as recursion.

### 4.3 Statements

| Function | Grammar | What it checks |
|---|---|---|
| `sem_declare(Type t, name, Type init, line)` | `type IDENT : expr` | `Void` variable; **duplicate variable**; init type vs declared type (`Soto` widens to `Uchi`) |
| `sem_assign(name, Type value, line)` | `IDENT ~ expr` | **undeclared variable**; type mismatch |
| `sem_incdec(name, int is_inc, line)` | `IDENT /+` (`is_inc=1`) or `/-` (`0`) | undeclared; variable must be `Soto` or `Uchi` |
| `sem_print(Type value, line)` | `Kiai expr` | cannot print a `Void` value |
| `sem_read(name, line)` | `Ukemi IDENT` | undeclared variable |
| `sem_condition(Type cond, line)` | after the `( expr )` of `Renrakuwaza` / `Tomoe-nage` | condition must be `Soto` |
| `sem_loop_enter()` / `sem_loop_leave()` | around the body of `Tomoe-nage` | keeps the loop depth for `Kuzushi` |
| `sem_break(line)` | `Kuzushi` | error if not inside a loop |
| `sem_return(Type value, int has_value, line)` | `Seoi-nage [expr]` | outside a function; value returned from `Void`; missing value; return type mismatch. Use `has_value=0` and `TY_VOID` when there is no expression |

### 4.4 Calls (they can be nested and used as statement or expression)

| Function | When to call | What it does |
|---|---|---|
| `sem_call_begin(name, line)` | after `IDENT ^_` | looks the function up: **undeclared function**, **recursion** |
| `sem_call_arg(Type t, line)` | after **each** argument expression | checks the argument type against the parameter |
| `Type sem_call_end(line)` | at `_^` | checks the **argument count**, returns the function's return type |

When a call is a statement, ignore the returned type.

### 4.5 Expressions (each returns the resulting `Type`)

| Function | Grammar | Result |
|---|---|---|
| `Type sem_ident(name, line)` | `IDENT` | the variable's type; **undeclared variable** gives `TY_ERROR` |
| `Type sem_binop(BinOp op, Type l, Type r, line)` | `expr op expr` | see the table in section 5 |
| `Type sem_not(Type t, line)` | `NOT expr` | `Soto` |
| `Type sem_cast(Type from, Type to, line)` | `expr /tai-otchi/ type` | `to`, or an error |
| literals | `INT_LIT` etc. | return `TY_INT`, `TY_FLOAT`, `TY_STRING`, `TY_CHAR` yourself, with no call |

`BinOp` values: `OP_ADD OP_SUB OP_MUL OP_DIV OP_MOD OP_LT OP_GT OP_LE OP_GE OP_EQ OP_NE OP_AND OP_OR`.

### 4.6 Errors

| Function | Meaning |
|---|---|
| `report_error(int line, const char *fmt, ...)` | prints `Line N: message` on stderr and counts it |
| `int error_count(void)` | number of errors so far |

Use `report_error` in your `yyerror` so syntax errors have the same format and are counted too.

### 4.7 Types

```c
TY_ERROR   /* an error was already reported */
TY_INT     /* Soto  */   TY_FLOAT  /* Uchi  */
TY_STRING  /* Kochi */   TY_CHAR   /* Chi   */
TY_VOID    /* Void  */
```

**`TY_ERROR` is never reported twice.** Once an expression is `TY_ERROR`, every function that receives it stays silent and returns `TY_ERROR`. You don't have to do anything special.

---

## 5. Type rules (what `sem_binop` / `sem_cast` accept)

| Operation | Allowed | Result |
|---|---|---|
| `+ - * /` | Soto, Soto | Soto |
| `+ - * /` | any Uchi with Soto or Uchi | Uchi |
| `%` | Soto, Soto | Soto |
| `+` | Kochi, Kochi | Kochi |
| `< > <= >= == !=` | number with number, or the same type | Soto |
| `AND OR NOT` | Soto | Soto |
| Declare / assign / argument / return | same type; Soto widens to Uchi | |
| Cast | Soto to Uchi, Uchi to Soto, Soto to Chi, Chi to Soto, anything (not Void) to Kochi | target type |

Decisions A made where the README was silent: a non-`Void` function needs at least one valid `Seoi-nage` (not every path); `Seoi-nage` inside `hajime` is an error; every function has one flat scope (parameters included), so a name cannot be declared twice anywhere in the same function.

---

## 6. Grammar skeleton

Position numbers matter in mid-rule actions (a mid-rule action counts as a symbol).

```yacc
program
    : functions HAJIME { sem_main_begin(); } stmts MATTE { sem_main_end(); }
    ;

functions : /* empty */ | functions function ;

function
    : type IDENT OPENPARENTH { sem_func_begin($1, $2, @2.first_line); }
      params CLOSEPARENTH stmts END
      { sem_func_end(@8.first_line); }
    ;

params : /* empty */ | param_list ;
param_list
    : type IDENT                     { sem_param($1, $2, @2.first_line); }
    | param_list BAR type IDENT      { sem_param($3, $4, @4.first_line); }
    ;

type : T_INT { $$ = TY_INT; } | T_FLOAT { $$ = TY_FLOAT; }
     | T_STRING { $$ = TY_STRING; } | T_CHAR { $$ = TY_CHAR; }
     | T_VOID { $$ = TY_VOID; } ;

stmts : /* empty */ | stmts stmt ;

stmt
    : type IDENT DECLAREINIT expr   { sem_declare($1, $2, $4, @2.first_line); }
    | IDENT ASSIGN expr             { sem_assign($1, $3, @1.first_line); }
    | IDENT INC                     { sem_incdec($1, 1, @1.first_line); }
    | IDENT DEC                     { sem_incdec($1, 0, @1.first_line); }
    | PRINT expr                    { sem_print($2, @1.first_line); }
    | READ IDENT                    { sem_read($2, @1.first_line); }
    | BREAK                         { sem_break(@1.first_line); }
    | RETURN expr                   { sem_return($2, 1, @1.first_line); }
    | RETURN                        { sem_return(TY_VOID, 0, @1.first_line); }
    | call
    | IF OPENPARENTH expr CLOSEPARENTH { sem_condition($3, @3.first_line); }
      stmts else_part END
    | LOOP OPENPARENTH expr CLOSEPARENTH
      { sem_condition($3, @3.first_line); sem_loop_enter(); }
      stmts END
      { sem_loop_leave(); }
    ;

else_part : /* empty */ | ELSE stmts ;

call
    : IDENT OPENPARENTH { sem_call_begin($1, @1.first_line); }
      args CLOSEPARENTH { $$ = sem_call_end(@1.first_line); }
    ;
args : /* empty */ | arg_list ;
arg_list
    : expr                          { sem_call_arg($1, @1.first_line); }
    | arg_list BAR expr             { sem_call_arg($3, @3.first_line); }
    ;

expr
    : expr PLUS  expr  { $$ = sem_binop(OP_ADD, $1, $3, @2.first_line); }
    | expr MINUS expr  { $$ = sem_binop(OP_SUB, $1, $3, @2.first_line); }
    | expr STAR  expr  { $$ = sem_binop(OP_MUL, $1, $3, @2.first_line); }
    | expr SLASH expr  { $$ = sem_binop(OP_DIV, $1, $3, @2.first_line); }
    | expr MOD   expr  { $$ = sem_binop(OP_MOD, $1, $3, @2.first_line); }
    | expr LT expr     { $$ = sem_binop(OP_LT, $1, $3, @2.first_line); }
    | expr GT expr     { $$ = sem_binop(OP_GT, $1, $3, @2.first_line); }
    | expr LE expr     { $$ = sem_binop(OP_LE, $1, $3, @2.first_line); }
    | expr GE expr     { $$ = sem_binop(OP_GE, $1, $3, @2.first_line); }
    | expr EQ expr     { $$ = sem_binop(OP_EQ, $1, $3, @2.first_line); }
    | expr NE expr     { $$ = sem_binop(OP_NE, $1, $3, @2.first_line); }
    | expr AND expr    { $$ = sem_binop(OP_AND, $1, $3, @2.first_line); }
    | expr OR  expr    { $$ = sem_binop(OP_OR,  $1, $3, @2.first_line); }
    | NOT expr         { $$ = sem_not($2, @1.first_line); }
    | expr CAST type   { $$ = sem_cast($1, $3, @2.first_line); }
    | OPENGR expr CLOSEGR { $$ = $2; }
    | call             { $$ = $1; }
    | IDENT            { $$ = sem_ident($1, @1.first_line); }
    | INT_LIT          { $$ = TY_INT; }
    | FLOAT_LIT        { $$ = TY_FLOAT; }
    | STRING_LIT       { $$ = TY_STRING; }
    | CHAR_LIT         { $$ = TY_CHAR; }
    ;
```

Things to watch for when Bison reports conflicts:

- `RETURN` with and without an expression: after `Seoi-nage`, a following statement that starts with an identifier or `(` can be read as the returned expression. Bison picks "shift" by default, which is what you want, but it will print a conflict warning. Check that `Seoi-nage` followed by `Osaekomi` still works.
- `NOT` has higher precedence than `*`, so `NOT a * b` means `(NOT a) * b`. That follows the README.

---

## 7. `main.c` and `yyerror`

```c
#include <stdio.h>
#include "sem.h"
#include "errors.h"

extern FILE *yyin;
extern int   yylineno;
int yyparse(void);

void yyerror(const char *msg) {
    report_error(yylineno, "%s", msg);
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "Usage: ./dojo file.dojo\n"); return 2; }
    yyin = fopen(argv[1], "r");
    if (!yyin) { perror("Cannot open file"); return 2; }

    sem_init();
    int syntax_failed = yyparse();
    int sem_failed = sem_finish();
    fclose(yyin);
    return (syntax_failed || sem_failed) ? 1 : 0;
}
```

---

## 8. Build

```bash
bison -d -o parser.tab.c parser.y     # Bison first: lexer.l includes parser.tab.h
flex  -o lex.yy.c lexer.l
gcc -Wall -o dojo parser.tab.c lex.yy.c main.c sem.c symtab.c errors.c
./dojo tests/valid_basic.dojo
```

---

## 9. Error messages you will see

```
Line N: undeclared variable 'x'            Line N: duplicate variable 'x'
Line N: undeclared function 'f'            Line N: duplicate function 'f'
Line N: duplicate parameter 'x'            Line N: recursion is not allowed: 'f' calls itself
Line N: cannot initialize 'x' (Soto) with a Kochi value
Line N: cannot assign a Kochi value to 'x' (Soto)
Line N: operator '+' cannot be applied to Soto and Kochi
Line N: operator 'NOT' requires Soto, got Kochi
Line N: condition must be Soto, got Kochi
Line N: cannot cast Kochi to Soto
Line N: function 'f' expects 2 argument(s), got 1
Line N: argument 1 of 'f': expected Soto, got Kochi
Line N: return type mismatch in 'f': expected Soto, got Kochi
Line N: Void function 'f' cannot return a value
Line N: function 'f' must return a Soto value
Line N: 'Kuzushi' used outside a loop
Line N: 'Seoi-nage' used outside a function
Line N: operator '/+' requires a numeric variable, 'x' is Kochi
Line N: cannot print a Void value
Line N: unterminated string / unexpected character: @    (from the lexer)
```

## 10. Suggested error tests (one per file in `tests/`)

`err_undeclared`, `err_duplicate_var`, `err_type_mismatch`, `err_condition`, `err_break_outside`, `err_arg_count`, `err_arg_type`, `err_return_void`, `err_missing_return`, `err_recursion`, `err_cast`, `err_incdec_string`, `err_lex` (unterminated string, `'ab'`, `@`). Each one should print the expected line and make `./dojo` exit non-zero.
