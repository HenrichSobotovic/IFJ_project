# IFJ26 Compiler

Compiler for the IFJ26 language targeting IFJcode26.
Developed as a team project for the IFJ and IAL courses at FIT BUT.

## Build

Requirements:
- GCC with C11 support
- GNU Make

Build the compiler:

    make

## Usage

Compile a source file:

    ./ifj26 < program.ifj > program.ifjcode

The compiler reads source code from standard input and writes
IFJcode26 to standard output. Diagnostics are written to standard error.

## Project structure

- `src/` — compiler source files
- `tests/` — compiler tests
- `Makefile` — build targets

The compiler consists of lexical analysis, parsing, an abstract syntax
tree, semantic analysis, symbol tables and code generation.
