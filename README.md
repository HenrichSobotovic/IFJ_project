# IFJ26 Compiler

Compiler for the IFJ26 language targeting IFJcode26.
Developed as a team project for the IFJ and IAL courses at FIT BUT.

## Build

Requirements:

- GCC with C11 support
- GNU Make
- `clang-format` for formatting commands
- A Unix-compatible environment with `rm` for cleanup

Run the following commands from the project root:

| Command            | Description                                            |
|--------------------|--------------------------------------------------------|
| `make`             | Build the compiler executable `ifj26`.                 |
| `make build`       | Build the compiler explicitly.                         |
| `make check`       | Check formatting of `src/*.c` without modifying files. |
| `make format`      | Format `src/*.c` in place.                             |
| `make build-check` | Check formatting and build the compiler.               |
| `make clean`       | Remove the `ifj26` executable.                         |

The compiler is built with C11 support, debug information and strict warnings:

```text
-std=c11 -Wall -Wextra -Werror -pedantic -g
```

Formatting follows the project's `.clang-format` configuration.
`make check` checks formatting only; it does not run functional tests.

## Usage

Compile a source file:

    ./ifj26 < program.ifj > program.ifjcode

The compiler reads source code from standard input and writes
IFJcode26 to standard output. Diagnostics are written to standard error.

## Selected extensions

- **FUNEXP (5.1)** — Function calls within expressions, arbitrary expressions as arguments, and nested calls with
  arguments evaluated from left to right.

- **BOOLTHEN (5.2)** — The `Boolean` type, `true` and `false` literals, logical negation (`!`), short-circuit
  operators (`&&`, `||`), and `readBoolean()`. Also includes Boolean conditions, `else if` branches and `if` statements
  without an `else` branch.

- **CONTROL (5.3)** — `if` expressions that return a branch value, single-line branch bodies, and `for` loops with
  integer ranges (`to`, `until`), custom steps (`by`) and Boolean guards.

- **VALMEM (5.4)** — Built-in members accessed using dot notation without parentheses: `.toString` on all supported
  value types, `.length` on `String`, and `.toInt` and `.floor` on `Double`. Member access can be chained.

- **INTERPOLATEDS (5.6)** — String interpolation using `s"..."` and multiline interpolated strings, with `$id`,
  `${expression}` and `$$` for a literal dollar sign. Embedded values are converted using the same rules as `toStr`.

- **EXTKW (5.9)** — User-defined extension methods declared with `extension` and called using dot notation. Supports
  methods with arguments and distinguishes parameterless methods from methods with an empty parameter list.

- **PARAMLISTS (5.10)** — Functions without a parameter list and functions with multiple parameter lists, including
  empty lists. Calls preserve the declared argument-list structure and evaluate arguments from left to right.

## Project structure

- `src/` — compiler source files
- `tests/` — compiler tests
- `Makefile` — build targets

The compiler consists of lexical analysis, syntax analysis with a dedicated
expression parser, an abstract syntax tree (AST), semantic analysis, symbol
tables and IFJcode26 code generation.

## Authors

* Ondrej Pomietlo — `xpomieo00`
* Matej Sedliak — `xsedlim00`
* Henrich Sobotovič — `xsoboth00`
* Filip Šimor — `xsimorf00`
