/**
 * @file error.c
 *
 * @author Filip Simor (xsimorf00)
 * @date 2.10.2026
 */

#include "error.h"

#include <stdio.h>
#include <stdlib.h>

void print_error(int error_code) {
    switch (error_code) {
        case ERR_LEXICAL:
            fprintf(stderr, "Lexical error, code: %d\n", error_code);
            exit(ERR_LEXICAL);
        case ERR_SYNTAX:
            fprintf(stderr, "Syntax error, code: %d\n", error_code);
            exit(ERR_SYNTAX);
        case ERR_UNDEFINED:
            fprintf(stderr, "Undefined function, type or variable error, code: %d\n", error_code);
            exit(ERR_UNDEFINED);
        case ERR_REDEFINITION:
            fprintf(stderr, "Redefinition of function, variable or type error, code: %d\n",
                    error_code);
            exit(ERR_REDEFINITION);
        case ERR_FUNCTION_CALL:
            fprintf(stderr, "Function call error, code: %d\n", error_code);
            exit(ERR_FUNCTION_CALL);
        case ERR_TYPE:
            fprintf(stderr, "Type compatibility error code: %d\n", error_code);
            exit(ERR_TYPE);
        case ERR_IMMUTABLE:
            fprintf(stderr, "Unmodifiable variable error code: %d\n", error_code);
            exit(ERR_IMMUTABLE);
        case ERR_SEMANTIC:
            fprintf(stderr, "Semantic error code: %d\n", error_code);
            exit(ERR_SEMANTIC);
        case ERR_INTERNAL:
            fprintf(stderr, "Internal error, code: %d\n", error_code);
            exit(ERR_INTERNAL);
        default:
            fprintf(stderr, "Unknown error, code: %d\n", error_code);
            exit(ERR_INTERNAL);
    }
}