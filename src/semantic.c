/**
* @file semantic.c
 *
 * @author Filip Simor (xsimorf00)
 * @date 6.11.2026
 */

#include "semantic.h"

#include <stddef.h>

#include "error.h"

/**
 * @brief distinguishes actual language value types from internal
 * markers such as UNKNOWN and ANY.
 */
static bool semantic_is_concrete_type(DataType type) {
    switch (type) {
        case INT:
        case DOUBLE:
        case STRING:
        case BOOLEAN:
        case UNIT:
            return true;

        default:
            return false;
    }
}

bool semantic_is_numeric(DataType type) {
    return type == INT || type == DOUBLE;
}

TypeCompatibility semantic_compatibility(DataType expected, DataType actual) {
    if (!semantic_is_concrete_type(expected) || !semantic_is_concrete_type(actual)) {
        return TYPE_INCOMPATIBLE;
    }

    if (expected == actual) {
        return TYPE_COMPATIBLE;
    }

    if (expected == DOUBLE && actual == INT) {
        return TYPE_REQUIRES_INT_TO_DOUBLE;
    }

    return TYPE_INCOMPATIBLE;
}

bool semantic_common_type(DataType left, DataType right, DataType *result) {
    if (result == NULL) {
        return false;
    }

    *result = UNKNOWN;

    if (!semantic_is_concrete_type(left) || !semantic_is_concrete_type(right)) {
        return false;
    }

    if (left == right) {
        *result = left;
        return true;
    }

    if (semantic_is_numeric(left) && semantic_is_numeric(right)) {
        *result = DOUBLE;
        return true;
    }

    return false;
}

SymbolData *semantic_require_symbol(const ScopeStack *scopes, const char *name) {
    if (scopes == NULL || scopes->top == NULL || name == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    SymbolData *symbol = symtable_find_symbol(scopes, name);

    if (symbol == NULL) {
        print_error(ERR_UNDEFINED);
        return NULL;
    }

    return symbol;
}

void semantic_check_new_local_name(const ScopeStack *scopes, const char *name) {
    if (scopes == NULL || scopes->top == NULL || name == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (symtable_find_current(scopes, name) != NULL) {
        print_error(ERR_REDEFINITION);
    }
}

/**
 * @brief Finds an assignment target and checks its mutability.
 */
SymbolData *semantic_require_assignment_target(const ScopeStack *scopes, const char *name) {
    SymbolData *symbol = semantic_require_symbol(scopes, name);

    if (symbol->symbol_type != VARIABLE) {
        print_error(ERR_SEMANTIC);
        return NULL;
    }

    if (!symbol->details.variable.is_mutable) {
        print_error(ERR_IMMUTABLE);
        return NULL;
    }

    return symbol;
}
/**
 * @brief Validates resolved assignment types.
 */
TypeCompatibility semantic_check_assignment_type(DataType expected, DataType actual) {
    TypeCompatibility compatibility = semantic_compatibility(expected, actual);

    if (compatibility == TYPE_INCOMPATIBLE) {
        print_error(ERR_TYPE);
    }

    return compatibility;
}
/**
 * @brief Checks binary operand types and determines the result type.
 */
DataType semantic_binary_result_type(TokenType op, DataType left, DataType right) {
    switch (op) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_MUL:
        case TOKEN_DIV: {
            if (op == TOKEN_PLUS && left == STRING && right == STRING) {
                return STRING;
            }

            if (!semantic_is_numeric(left) || !semantic_is_numeric(right)) {
                print_error(ERR_TYPE);
                return UNKNOWN;
            }

            DataType result = UNKNOWN;

            if (!semantic_common_type(left, right, &result)) {
                print_error(ERR_INTERNAL);
                return UNKNOWN;
            }

            return result;
        }

        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE: {
            bool both_numeric = semantic_is_numeric(left) && semantic_is_numeric(right);
            bool both_strings = right == STRING && left == STRING;

            if ( both_numeric || both_strings) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }

        case TOKEN_EQ:
        case TOKEN_NEQ: {
            bool same_concrete_type = right == left && semantic_is_concrete_type(left);

            bool both_numeric = semantic_is_numeric(left) && semantic_is_numeric(right);

            if (same_concrete_type || both_numeric) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }

        case TOKEN_AND:
        case TOKEN_OR: {
            if (left == BOOLEAN && right == BOOLEAN) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }
        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}