# Two-Pass C Compiler

A two-pass compiler for a subset of the C language, built with **Flex** (lexical analysis) and **Bison/Yacc** (syntax-directed parsing). The compiler constructs an Abstract Syntax Tree (AST), manages a scoped symbol table, performs semantic checks, and generates **three-address code (TAC)** as intermediate representation.

Built as part of **CSE420 — Compiler Design** at BRAC University.

## Features

- **Lexical Analysis** — Flex-based scanner that tokenizes C keywords, operators, identifiers, integer/float constants, and punctuation.
- **Syntax Analysis** — Bison/Yacc parser implementing a context-free grammar for a C subset covering functions, control flow (`if`/`else`, `for`, `while`), expressions, arrays, and return statements.
- **Symbol Table** — Hash-based, scope-chained symbol table supporting nested scopes, variable/array/function declarations, and parameter tracking.
- **AST Construction** — Full abstract syntax tree built during parsing with node types for expressions (binary, unary, assignment, function call, constants, variables), statements (if, while, for, return, declaration, block), and top-level function definitions.
- **Semantic Analysis** — Type checking for assignments, arithmetic, relational, and logical operations; void-type validation; array index type enforcement; function argument count and type matching; duplicate declaration detection.
- **Three-Address Code Generation** — TAC output using temporaries (`t0`, `t1`, …) and labels (`L0`, `L1`, …) with support for short-circuit evaluation of `&&`/`||`, control flow linearization, function call conventions (`param`/`call`), and `return` statements.

## Supported Language Constructs

- **Types:** `int`, `float`, `void`
- **Declarations:** scalar variables, arrays with constant size, function definitions with typed parameters
- **Statements:** assignment, `if`/`if-else`, `while`, `for`, `return`, compound blocks, `printf`
- **Expressions:** arithmetic (`+`, `-`, `*`, `/`, `%`), relational (`<`, `>`, `<=`, `>=`, `==`, `!=`), logical (`&&`, `||`, `!`), increment/decrement (`++`, `--`), function calls, array indexing
- **Scoping:** nested block scopes with proper variable shadowing

## Project Structure

```
├── lex_analyzer.l        # Flex lexer specification
├── syntax_analyzer.y     # Bison parser + semantic actions + AST wiring
├── symbol_info.h         # Symbol info class (name, type, params, AST pointer)
├── scope_table.h         # Hash-based scope table with chaining
├── symbol_table.h        # Multi-scope symbol table with enter/exit scope
├── ast.h                 # AST node hierarchy (expressions, statements, program)
├── three_addr_code.h     # TAC generator that walks the AST
├── input1.c              # Sample input — simple functions and declarations
├── input2.c              # Sample input — loops, conditionals, multiple functions
├── script.sh             # Build and run script
```

## Build & Run

**Prerequisites:** `flex`, `bison` (or `yacc`), and `g++` installed on a Unix/Linux system.

```bash
chmod +x script.sh
./script.sh
```

This will compile the compiler and run it against `input1.c`. To compile a different input file, run the compiler directly:

```bash
./two_pass_compiler input2.c
```

### Output Files

| File | Contents |
|---|---|
| `log.txt` | Full parse trace, symbol table dumps at each scope exit, and final symbol table |
| `error.txt` | Semantic and syntax errors with line numbers |
| `code.txt` | Generated three-address code |

## Example

Given this input (`input1.c`):

```c
int func(int a, float b) {
    return a+b;
}

void main () {
    int a, b, c, i;
    int e, f[10], g[11];
    a = 1;
    b = 2;
    c = func(a, b);
    float d;
}
```

The compiler generates TAC in `code.txt`:

```
// Function: int func(int a, float b)
t0 = a
t1 = b
t2 = t0 + t1
return t2

// Function: void main()
// Declaration int a
// Declaration int b
// ...
t3 = 1
a = t3
t4 = 2
b = t4
param a
param b
t5 = call func, 2
c = t5
```

## How It Works

1. **Pass 1 — Parsing & AST Construction:** The Flex scanner feeds tokens to the Bison parser, which applies grammar rules, performs semantic checks, populates the symbol table, and constructs the AST bottom-up through semantic actions.

2. **Pass 2 — Code Generation:** The `ThreeAddrCodeGenerator` walks the completed AST, emitting three-address instructions. Temporaries are allocated incrementally, labels are generated for control flow, and short-circuit evaluation is applied to logical operators.

## Tools Used

- **Flex** — Lexical analyzer generator
- **Bison/Yacc** — Parser generator (LALR)
- **G++** — C++ compiler
- **Bash** — Build automation

## Course

**CSE420 — Compiler Design**, BRAC University

## License

This project is academic coursework. Use it for learning and reference.
