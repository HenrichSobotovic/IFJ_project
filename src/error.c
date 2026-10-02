//
// Created by filip on 02/10/2026.
//
#include "error.h"

#include <stdio.h>

/**
 *
 * @brief prints Error messages in stderr with its error code
 */
void print_error(int error_code) {
    switch (error_code) {
        case ERR_LEXICAL:
            fprintf(stderr, "Lexical error, code: %d\n", error_code);
            break;
        case ERR_SYNTAX:
            fprintf(stderr, "Syntax error, code: %d\n", error_code);
            break;
        case ERR_UNDEFINED:
            fprintf(stderr, "Undefined function, type or variable error, code: %d\n", error_code);
            break;
        case ERR_REDEFINITION:
            fprintf(stderr, "Redefinition of function, variable or type error, code: %d\n",
                    error_code);
            break;
        case ERR_FUNCTION_CALL:
            fprintf(stderr, "Function call error, code: %d\n", error_code);
            break;
        case ERR_TYPE:
            fprintf(stderr, "Type compatibility error code: %d\n", error_code);
            break;
        case ERR_IMMUTABLE:
            fprintf(stderr, "Unmodifiable variable error code: %d\n", error_code);
            break;
        case ERR_SEMANTIC:
            fprintf(stderr, "Semantic error code: %d\n", error_code);
            break;
        case ERR_INTERNAL:
            fprintf(stderr, "Internal error, code: %d\n", error_code);
            break;
        default:
            fprintf(stderr, "Unknown error, code: %d\n", error_code);
            break;
    }
}