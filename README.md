# DOJO — Mini Programming Language

A small original language with martial-arts keywords and familiar concepts: variables, conditions, loops, functions, expressions.

Built with **Flex** (tokens), **Bison** (grammar) and **C** (semantic analysis, symbol table, errors).

> Status: specification. Items marked **(decision)** are proposed defaults; both members confirm them on Day 1.

---

## 1. Program structure

Functions come first (optional), then `hajime ... matte`. Comments start with `--`.

```
-- functions here
hajime
    -- main program
matte
```

## 2. Types

| Type | Meaning | Example |
|---|---|---|
| `Soto` | Integer | `20` |
| `Uchi` | Float | `9.5` |
| `Kochi` | String | `"Takeshi"` |
| `Chi` | Character | `'A'` |
| `Void` | No value (function return only) | |

## 3. Variables

`:` declares and initializes, `~` reassigns.

```
Soto age : 20
age ~ 21
```

- Type is mandatory. Names are case-insensitive. Duplicate or undeclared names are errors.

## 4. Operators

| Category | Tokens |
|---|---|
| Arithmetic | `+ - * / %` (`+` also concatenates `Kochi`) |
| Comparison | `> < >= <= == !=` |
| Logical | `AND OR NOT` |
| Inc / dec | `/+` `/-` (e.g. `age /+`) |
| Cast | `/tai-otchi/` |
| Grouping | `( )` **(decision)** |

Precedence, high to low **(decision)**: `( )` → `NOT` → `* / %` → `+ -` → comparisons → `AND` → `OR`.

## 5. Input / output

`Kiai expr` prints. `Ukemi var` reads into a variable.

## 6. Conditions

```
Renrakuwaza ^_ score >= 10 _^
    Kiai "Victory!"
Kaeshi                      -- optional
    Kiai "Keep training!"
Osaekomi
```

The condition must be `Soto` (no boolean type).

## 7. Loops

```
Tomoe-nage ^_ age < 5 _^
    Renrakuwaza ^_ age == 3 _^
        Kuzushi             -- break; error outside a loop
    Osaekomi
    age /+
Osaekomi
```

## 8. Casting

`value /tai-otchi/ Type` — an expression **(decision)**.
Allowed: Soto↔Uchi, Soto↔Chi, any→Kochi.

## 9. Functions

Declared before `hajime`. Called as `name ^_ a | b _^`, as expression or statement. No-parameter functions: `name ^_ _^`.

```
Soto add ^_ Soto a | Soto b _^
    Seoi-nage a + b
Osaekomi

Void greet ^_ Kochi who _^
    Kiai "Hello " + who
Osaekomi

hajime
    Soto r : add ^_ 5 | 3 _^
    greet ^_ "Takeshi" _^
matte
```

Rules: pass by value; functions may call other functions; **no recursion, no overloading**; `Void` functions need no `Seoi-nage`; non-`Void` functions must return.

## 10. Keyword and token reference

Keywords are case-sensitive:
`hajime matte Soto Uchi Kochi Chi Void Kiai Ukemi Renrakuwaza Kaeshi Tomoe-nage Kuzushi Seoi-nage Osaekomi AND OR NOT`

`Osaekomi` closes conditions, loops and functions.

Delimiters: `^_` `_^` `|` `( )`. Literals: `42`, `9.5`, `"text"`, `'A'`.

Lexer notes:
- Identifiers: letter then letters/digits/`_`, lowercased.
- Match `Tomoe-nage` / `Seoi-nage` as whole keywords before `-`.
- `/tai-otchi/`, `/+`, `/-` must win over `/`; `--` must win over `-`.

## 11. Grammar sketch

```
program     := function* "hajime" statement* "matte"
function    := type IDENT "^_" [params] "_^" statement* "Osaekomi"
params      := type IDENT ( "|" type IDENT )*

statement   := type IDENT ":" expr
             | IDENT "~" expr
             | IDENT ("/+" | "/-")
             | "Kiai" expr | "Ukemi" IDENT
             | if_stmt | loop_stmt
             | "Kuzushi" | "Seoi-nage" [expr] | call
if_stmt     := "Renrakuwaza" "^_" expr "_^" statement* ["Kaeshi" statement*] "Osaekomi"
loop_stmt   := "Tomoe-nage" "^_" expr "_^" statement* "Osaekomi"
call        := IDENT "^_" [expr ("|" expr)*] "_^"

expr        := expr (+|-|*|/|%) expr | expr (<|>|<=|>=|==|!=) expr
             | expr (AND|OR) expr | NOT expr | expr "/tai-otchi/" type
             | "(" expr ")" | call | IDENT | INT | FLOAT | STRING | CHAR
```

## 12. Semantic rules

| Operation | Allowed | Result |
|---|---|---|
| `+ - * /` | Soto, Soto | Soto |
| `+ - * /` | any Uchi with a number | Uchi |
| `%` | Soto, Soto | Soto |
| `+` | Kochi, Kochi | Kochi |
| Comparison | number/number or same type | Soto |
| `AND OR NOT` | Soto | Soto |
| Declare / assign | types match (Soto widens to Uchi) | |

Errors to detect: undeclared variable or function; duplicate variable / function / parameter; type mismatch (declaration, assignment, operation, condition); wrong argument count or type; return mismatch, value returned from `Void`, missing return; recursion; `Kuzushi` outside a loop; `/+` `/-` on non-numeric.

Format: `Line N: message`. The compiler continues after an error (internal error type), reports several errors per run, and exits non-zero if any occurred.

## 13. Excluded features

Arrays, combat scoring (`ippon`, `wazaari`), custom comparison operators, recursion, overloading, pass-by-reference.

## 14. Project structure and build

```
dojo/
├── README.md
├── Makefile
├── lexer.l          # Flex            (Person A)
├── parser.y         # Bison           (Person B)
├── main.c           # driver          (Person B)
├── sem.h            # shared contract (both)
├── sem.c            # semantic checks (Person A)
├── symtab.c/.h      # symbol tables   (Person A)
├── errors.c/.h      # error reporting (Person A)
└── tests/
    ├── valid_*.dojo
    ├── err_*.dojo
    └── run_tests.sh
```

```bash
bison -d -o parser.tab.c parser.y
flex -o lex.yy.c lexer.l
gcc -o dojo parser.tab.c lex.yy.c main.c sem.c symtab.c errors.c
./dojo tests/valid_basic.dojo
```

Install: `sudo apt install flex bison gcc`.

## 15. Team roles

Split by tool: **A owns Flex plus the C semantic layer; B owns Bison plus the driver and tests.** `sem.h` is the contract between them, fixed on Day 1, so neither blocks the other.

| | Person A — Flex + Semantics | Person B — Bison + Tests |
|---|---|---|
| Owns | `lexer.l`, `sem.c`, `symtab.*`, `errors.*` | `parser.y`, `main.c`, `Makefile`, `tests/` |
| Delivers | Tokens, symbol/function tables, type rules, error messages | Grammar, AST/semantic actions calling `sem_*`, test suite |

| Day | Person A | Person B |
|---|---|---|
| 1 | Joint: confirm decisions, write `sem.h`. Then lexer (keywords, literals, operators, comments) | Joint session. Then Bison skeleton: program, declarations, expressions |
| 2 | Symbol table, errors, type rules, assignment, cast | Grammar: I/O, assignment, inc/dec, conditions, loops |
| 3 | Functions, calls, returns, recursion check, `Kuzushi` check | Grammar: functions, calls, casts; write valid and error test programs |
| 4 | Integrate: connect `sem.c` to `parser.y`, fix lexer/semantic bugs | Integrate: run full test suite, fix grammar conflicts |
| 5 | Report: lexical + semantic parts | Report: syntax + testing parts |

## 16. Example program

```
Soto add ^_ Soto a | Soto b _^
    Seoi-nage a + b
Osaekomi

Void announce ^_ Kochi name | Soto power _^
    Kiai name + " has power:"
    Kiai power
Osaekomi

hajime
    Kochi fighter : ""
    Soto total : 0
    Soto round : 0

    Kiai "Enter your name:"
    Ukemi fighter

    Tomoe-nage ^_ round < 10 _^
        Renrakuwaza ^_ round == 7 _^
            Kuzushi
        Osaekomi
        total ~ add ^_ total | round _^
        round /+
    Osaekomi

    announce ^_ fighter | total _^

    Renrakuwaza ^_ total >= 10 AND round > 3 _^
        Kiai "Victory!"
    Kaeshi
        Kiai "Keep training!"
    Osaekomi
matte
```
