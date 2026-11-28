# DOJO — Mini Programming Language

DOJO is a small, original programming language inspired by Japanese martial arts. Its keywords use martial-arts terminology, while the concepts stay familiar: variables, conditions, loops, functions and expressions.

The compiler front end is built with:

| Tool | Role |
|---|---|
| **Flex** | Lexical analysis (tokens) |
| **Bison** | Syntax analysis (grammar) |
| **C** | Semantic analysis, symbol table, error reporting |

> Status: specification. Items marked **(decision)** were open in the first draft and are fixed here as proposed defaults. Both team members must confirm them on Day 1.

---

## Table of contents

1. [Program structure](#1-program-structure)
2. [Data types](#2-data-types)
3. [Variables and assignment](#3-variables-and-assignment)
4. [Operators](#4-operators)
5. [Input and output](#5-input-and-output)
6. [Conditions](#6-conditions)
7. [Loops and break](#7-loops-and-break)
8. [Type casting](#8-type-casting)
9. [Functions](#9-functions)
10. [Comments](#10-comments)
11. [Keyword and operator reference](#11-keyword-and-operator-reference)
12. [Grammar sketch](#12-grammar-sketch)
13. [Semantic rules](#13-semantic-rules)
14. [Excluded features](#14-excluded-features)
15. [Design decisions](#15-design-decisions)
16. [Implementation plan](#16-implementation-plan)
17. [Project structure and build](#17-project-structure-and-build)
18. [Team split (5 days)](#18-team-split-5-days)
19. [Full example program](#19-full-example-program)

---

## 1. Program structure

Every program starts with `hajime` and ends with `matte`. Functions are declared **before** `hajime`.

```
-- functions here (optional)

hajime
    -- main program instructions
matte
```

| Keyword | Meaning |
|---|---|
| `hajime` | Start of the main program |
| `matte` | End of the main program |
| `--` | Begins a comment |

## 2. Data types

Four basic types plus `Void` for functions. The first letter is uppercase.

| Type | Meaning | Example |
|---|---|---|
| `Soto` | Integer | `20` |
| `Uchi` | Float | `9.5` |
| `Kochi` | String | `"Takeshi"` |
| `Chi` | Character | `'A'` |
| `Void` | No return value (functions only) | |

## 3. Variables and assignment

- `:` **initializes** a variable (declaration).
- `~` **reassigns** an existing variable.

```
hajime
    Soto age : 20
    Uchi power : 9.5
    Kochi fighter : "Takeshi"
    Chi grade : 'A'

    age ~ 21
matte
```

Rules:

- A variable must have a declared type.
- Variable names are **case-insensitive**: `age`, `Age` and `AGE` are the same variable.
- Declaring the same name twice is an error.
- Using an undeclared variable is an error.

## 4. Operators

### Arithmetic

| Operator | Operation |
|---|---|
| `+` | Addition (also string concatenation) |
| `-` | Subtraction |
| `*` | Multiplication |
| `/` | Division |
| `%` | Modulo |

```
Soto a : 10
Soto b : 3
Soto sum : a + b
Soto remainder : a % b

Kochi first : "Hello "
Kochi second : "Dojo"
Kochi message : first + second    -- "Hello Dojo"
```

Parentheses are supported: `(a + b) * c` **(decision)**.

### Comparison

| Operator | Meaning |
|---|---|
| `>` | Greater than |
| `<` | Less than |
| `>=` | Greater or equal |
| `<=` | Less or equal |
| `==` | Equal |
| `!=` | Not equal |

### Logical

| Operator | Meaning |
|---|---|
| `AND` | Both conditions true |
| `OR` | At least one true |
| `NOT` | Reverses a condition |

```
Renrakuwaza ^_ age >= 18 AND score > 10 _^
    Kiai "Qualified!"
Osaekomi
```

### Increment and decrement

| Operator | Meaning |
|---|---|
| `/+` | Increment by 1 |
| `/-` | Decrement by 1 |

```
age /+
age /-
```

### Precedence (high to low) **(decision)**

1. `( )`
2. unary `NOT`
3. `*  /  %`
4. `+  -`
5. `>  <  >=  <=  ==  !=`
6. `AND`
7. `OR`

## 5. Input and output

| Keyword | Meaning |
|---|---|
| `Kiai` | Display output |
| `Ukemi` | Receive input into a variable |

```
hajime
    Kochi name : ""
    Kiai "Enter your name:"
    Ukemi name
    Kiai name
matte
```

## 6. Conditions

| Keyword | Meaning |
|---|---|
| `Renrakuwaza` | If |
| `Kaeshi` | Else |
| `Osaekomi` | Block terminator |

```
Soto score : 15

Renrakuwaza ^_ score >= 10 _^
    Kiai "Victory!"
Kaeshi
    Kiai "Keep training!"
Osaekomi
```

If the condition is true the first block runs, otherwise the `Kaeshi` block runs. `Kaeshi` is optional. The condition must be of a numeric type (`Soto`); there is no separate boolean type.

## 7. Loops and break

`Tomoe-nage` is the loop. It runs while the condition is true.

```
Soto age : 0

Tomoe-nage ^_ age < 5 _^
    Kiai age
    age /+
Osaekomi
```

`Kuzushi` exits the current loop immediately (like `break`). Using it outside a loop is an error.

```
Tomoe-nage ^_ age < 10 _^
    Renrakuwaza ^_ age == 5 _^
        Kuzushi
    Osaekomi
    age /+
Osaekomi
```

## 8. Type casting

Operator: `/tai-otchi/`.

**(decision)** Cast is an expression: `value /tai-otchi/ TargetType`.

```
Soto count : 7
Uchi ratio : count /tai-otchi/ Uchi
```

Allowed conversions are listed in [Semantic rules](#13-semantic-rules).

## 9. Functions

Functions are declared before `hajime`.

| Element | Meaning |
|---|---|
| `add` | Function name |
| `Soto` | Return type (written before the name) |
| `^_` | Begins parameters / arguments |
| `_^` | Ends parameters / arguments |
| `\|` | Separates parameters / arguments |
| `Seoi-nage` | Returns a value |
| `Osaekomi` | Ends the function |

```
Soto add ^_ Soto a | Soto b _^
    Seoi-nage a + b
Osaekomi

Void greet ^_ Kochi who _^
    Kiai "Hello " + who
Osaekomi

hajime
    Soto result : add ^_ 5 | 3 _^
    Kiai result
    greet ^_ "Takeshi" _^
matte
```

Function rules:

| Feature | Decision |
|---|---|
| Declaration | Before `hajime` |
| Calls | Supported, as expression or as statement |
| Calling other functions | Allowed |
| Recursion | **Not allowed** |
| Overloading | **Not allowed** (every function name is unique) |
| Parameter passing | By value |
| Return values | Supported with `Seoi-nage` |
| No return value | `Void` (no `Seoi-nage` needed) |
| Functions without parameters | `name ^_ _^` **(decision)** |

## 10. Comments

Comments start with `--` and run to the end of the line. They are ignored by the compiler.

```
-- This is a DOJO comment
Soto age : 20    -- This is also a comment
```

## 11. Keyword and operator reference

### Keywords (case-sensitive)

| Keyword | Purpose |
|---|---|
| `hajime` | Start main program |
| `matte` | End main program |
| `Soto` `Uchi` `Kochi` `Chi` | Types: integer, float, string, char |
| `Void` | No return value |
| `Kiai` | Output |
| `Ukemi` | Input |
| `Renrakuwaza` | If |
| `Kaeshi` | Else |
| `Tomoe-nage` | Loop |
| `Kuzushi` | Break |
| `Seoi-nage` | Return |
| `Osaekomi` | Block terminator (conditions, loops, functions) |
| `AND` `OR` `NOT` | Logical operators |

### Operators and symbols

| Category | Tokens |
|---|---|
| Arithmetic | `+ - * / %` |
| Assignment | `~` |
| Initialization | `:` |
| Comparison | `> < >= <= == !=` |
| Increment / decrement | `/+` `/-` |
| Type casting | `/tai-otchi/` |
| Delimiters | `^_` `_^` `\|` `( )` |
| Comment | `--` |

### Lexer notes

- Identifiers: letter followed by letters, digits or `_`; converted to lowercase.
- `Tomoe-nage`, `Seoi-nage` contain a `-`: match them as whole keywords before the `-` operator.
- `/tai-otchi/`, `/+`, `/-` must win over a single `/`.
- `--` must win over `-`.
- Literals: integers `42`, floats `9.5`, strings `"text"`, chars `'A'`.

## 12. Grammar sketch

Informal EBNF to start the Bison grammar:

```
program     := function* "hajime" statement* "matte"

function    := type IDENT "^_" [params] "_^" statement* "Osaekomi"
params      := type IDENT ( "|" type IDENT )*

statement   := declaration
             | assignment
             | incdec
             | output | input
             | if_stmt | loop_stmt
             | "Kuzushi"
             | "Seoi-nage" [expr]
             | call

declaration := type IDENT ":" expr
assignment  := IDENT "~" expr
incdec      := IDENT ( "/+" | "/-" )
output      := "Kiai" expr
input       := "Ukemi" IDENT

if_stmt     := "Renrakuwaza" "^_" expr "_^" statement*
               [ "Kaeshi" statement* ] "Osaekomi"
loop_stmt   := "Tomoe-nage" "^_" expr "_^" statement* "Osaekomi"

call        := IDENT "^_" [args] "_^"
args        := expr ( "|" expr )*

expr        := expr ("+"|"-"|"*"|"/"|"%") expr
             | expr ("<"|">"|"<="|">="|"=="|"!=") expr
             | expr ("AND"|"OR") expr
             | "NOT" expr
             | expr "/tai-otchi/" type
             | "(" expr ")"
             | call | IDENT | INT | FLOAT | STRING | CHAR

type        := "Soto" | "Uchi" | "Kochi" | "Chi"   (function return also "Void")
```

## 13. Semantic rules

### Type compatibility

| Operation | Allowed | Result |
|---|---|---|
| `+ - *` `/` | Soto/Soto | Soto |
| `+ - * /` | any operand Uchi, other numeric | Uchi |
| `%` | Soto/Soto only | Soto |
| `+` | Kochi/Kochi | Kochi (concatenation) |
| Comparisons | numeric with numeric, or same type with same type | Soto |
| `AND OR NOT` | Soto | Soto |
| Declaration / assignment | value type must match the variable type (Soto may widen to Uchi **(decision)**) | |
| Cast | Soto↔Uchi, Soto↔Chi, any→Kochi **(decision)** | target type |

### Errors the compiler must detect

- Undeclared variable
- Duplicate variable / duplicate function / duplicate parameter
- Type mismatch in declaration, assignment, operation or condition
- Wrong number or type of function arguments
- Call to an undeclared function
- Return type mismatch; value returned from a `Void` function; missing return in a non-`Void` function
- Recursion
- `Kuzushi` outside a loop
- `/+` or `/-` on a non-numeric variable

Error format: `Line N: message`. After an error the compiler keeps going (using an internal error type) to report several errors in one run, and exits with a non-zero code if any error was found.

## 14. Excluded features

To fit the deadline, these are deliberately **not** supported:

- Arrays
- Built-in combat scoring (`ippon`, `wazaari`)
- Custom comparison operators
- Recursive functions
- Function overloading
- Pass-by-reference parameters

## 15. Design decisions

Open points from the first draft, with the proposed answer:

| # | Question | Decision |
|---|---|---|
| 1 | Does `Osaekomi` close conditions, loops and functions? | Yes, all three |
| 2 | Is `^_ ... _^` final for conditions and loops? | Yes |
| 3 | Casting grammar | `expr /tai-otchi/ Type` (expression) |
| 4 | Function-call grammar | `name ^_ a \| b _^`, expression or statement |
| 5 | Parentheses in arithmetic | Yes |
| 6 | Case sensitivity | Keywords case-sensitive; identifiers case-insensitive |
| 7 | `Void` functions | `Void name ^_ params _^ ... Osaekomi`, no `Seoi-nage` |

## 16. Implementation plan

1. **Phase 1, Flex:** keywords, identifiers, literals, operators, delimiters; ignore comments and whitespace.
2. **Phase 2, Bison:** program structure, declarations, assignments, expressions, I/O, conditions, loops, functions and calls.
3. **Phase 3, Semantic analysis:** declarations, duplicates, type compatibility, function calls, return types, invalid operations.
4. **Phase 4, Testing:** valid programs, invalid syntax, undeclared variables, type mismatches, invalid calls.

## 17. Project structure and build

```
dojo/
├── README.md
├── DECISIONS.md          # frozen decisions + contract notes
├── Makefile
├── lexer.l               # Flex
├── parser.y              # Bison
├── main.c
├── sem.h                 # shared contract (types + sem_* API)
├── sem.c                 # semantic analysis
├── symtab.c / symtab.h   # symbol and function tables
├── errors.c / errors.h
├── sem_stub.c            # stub used before integration
├── test_sem.c            # direct tests of the sem API
└── tests/
    ├── valid_*.dojo
    ├── err_*.dojo
    └── run_tests.sh
```

Typical build (Linux / WSL / MSYS2):

```bash
bison -d -o parser.tab.c parser.y
flex -o lex.yy.c lexer.l
gcc -o dojo parser.tab.c lex.yy.c main.c sem.c symtab.c errors.c
./dojo tests/valid_basic.dojo
```

Install the tools with `sudo apt install flex bison gcc` on Ubuntu/Debian.

## 18. Team split (5 days)

Two people, no blocking dependency between them. See `person-A-frontend.md` and `person-B-semantics.md` for the detailed checklists.

| Day | Person A (Flex + Bison) | Person B (Semantics + Tests) |
|---|---|---|
| 1 | Joint session (decisions + `sem.h`), then lexer | Joint session, then symbol table + errors |
| 2 | Grammar: declarations, expressions, I/O | Type rules, assignment, cast |
| 3 | Grammar: control flow, functions | Functions, returns, loops, test programs |
| 4 | **Integration:** replace the stub with the real `sem.c` | **Integration:** run all tests together |
| 5 | Fixes + report (lexical and syntax parts) | Test run + report (semantic and testing parts) |

## 19. Full example program

```
-- Functions are declared before hajime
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
