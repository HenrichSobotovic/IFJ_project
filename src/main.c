/**
 * Project: Implementation of IFJ26 imperative language compilor
 *
 * @file main.c
 * @brief Main entry point of the IFJ26 compiler
 * @authors Henrich Sobotovič (xsoboth00), Ondrej Pomietlo (xpomieo00), Matej Sedliak (xsedlim00),
 * Filip Šimor (xsimorf00)
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "semantic.h"
#include "symtable.h"

/**
 * @brief root of the parsed program, owned by main and freed in main_cleanup.
 */
static ASTNode *program = NULL;

/**
 * @brief global scope with all symbols, filled by the semantic analysis.
 */
static ScopeStack scopes = {0};

/**
 * @brief true after a successful semantic analysis, only then main owns the scopes.
 */
static bool scopes_owned = false;

/**
 * @brief frees the scopes and the AST, called by atexit also after print_error.
 */
static void main_cleanup(void) {
    if (scopes_owned) {
        scope_destroy(&scopes);
        scopes_owned = false;
    }

    free_ast(program);
    program = NULL;
}

/**
 * @brief Main function of the compiler. Reads from stdin and writes IFJcode26 to stdout.
 * @return 0 on successful compilation, or respective error code.
 */
int main(void) {
    if (atexit(main_cleanup) != 0) {
        print_error(ERR_INTERNAL);
    }

    program = parse_program();

    if (semantic_analyze_program(program, &scopes) == NULL) {
        print_error(ERR_INTERNAL);
    }

    scopes_owned = true;

    generate_code(program, stdout, NULL, &scopes);

    if (fflush(stdout) != 0 || ferror(stdout)) {
        print_error(ERR_INTERNAL);
    }

    return 0;
}