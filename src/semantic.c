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

            if (both_numeric || both_strings) {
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
/**
 * @brief Checks a unary operand and determines the result type.
 */
DataType semantic_unary_result_type(TokenType op, DataType operand) {
    switch (op) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
            if (semantic_is_numeric(operand)) {
                return operand;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;

        case TOKEN_NOT:
            if (operand == BOOLEAN) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}

/**
 * @brief Analyzes an expression and returns its data type.
 */
DataType semantic_analyze_expression(const ASTNode *node, const ScopeStack *scopes) {
    if (node == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    switch (node->type) {
        case AST_LITERAL_INT:
            return INT;

        case AST_LITERAL_DOUBLE:
            return DOUBLE;

        case AST_LITERAL_STRING:
            return STRING;

        case AST_LITERAL_BOOLEAN:
            return BOOLEAN;

        case AST_IDENTIFIER: {
            SymbolData *symbol = semantic_require_symbol(scopes, node->data.identifier.name);

            if (symbol->symbol_type == VARIABLE) {
                return symbol->data_type;
            }

            print_error(ERR_INTERNAL);
            return UNKNOWN;
        }

        case AST_UNARY_OP: {
            DataType operand = semantic_analyze_expression(node->data.unary_op.operand, scopes);

            return semantic_unary_result_type(node->data.unary_op.op, operand);
        }

        case AST_BINARY_OP: {
            DataType left = semantic_analyze_expression(node->data.binary_op.left, scopes);
            DataType right = semantic_analyze_expression(node->data.binary_op.right, scopes);

            return semantic_binary_result_type(node->data.binary_op.op, left, right);
        }

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}
/**
 * @brief Checks an assignment and returns its type compatibility.
 */
TypeCompatibility semantic_analyze_assignment(const ASTNode *node, const ScopeStack *scopes) {
    if (node == NULL || node->type != AST_VAR_ASSIGN) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    SymbolData *target = semantic_require_assignment_target(scopes, node->data.var_assign.name);

    DataType actual = semantic_analyze_expression(node->data.var_assign.expression, scopes);

    return semantic_check_assignment_type(target->data_type, actual);
}

/**
 * @brief Checks a variable definition and registers its symbol.
 */
TypeCompatibility semantic_analyze_var_definition(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_VAR_DEF) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    semantic_check_new_local_name(scopes, node->data.var_def.name);

    DataType actual = semantic_analyze_expression(node->data.var_def.expression, scopes);

    if (!semantic_is_concrete_type(actual)) {
        print_error(ERR_TYPE);
        return TYPE_INCOMPATIBLE;
    }

    DataType declared = node->data.var_def.explicit_type;
    DataType variable_type;
    TypeCompatibility compatibility;

    if (declared == UNKNOWN) {
        variable_type = actual;
        compatibility = TYPE_COMPATIBLE;
    } else {
        variable_type = declared;

        compatibility = semantic_check_assignment_type(declared, actual);
    }

    if (!symtable_add_var(scopes, node->data.var_def.name, variable_type,
                          node->data.var_def.is_mutable)) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    return compatibility;
}
/**
 * @brief Analyzes statements in a new local scope.
 */
void semantic_analyze_block(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_BLOCK || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (!scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTNode *statement = node->data.block.statements;

    while (statement != NULL) {
        semantic_analyze_statement(statement, scopes);

        statement = statement->next;
    }

    if (!scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
    }
}
/**
 * @brief Analyzes a single statement in the current scope.
 */
void semantic_analyze_statement(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    switch (node->type) {
        case AST_VAR_DEF:
            semantic_analyze_var_definition(node, scopes);
            break;

        case AST_VAR_ASSIGN:
            semantic_analyze_assignment(node, scopes);
            break;

        case AST_BLOCK:
            semantic_analyze_block(node, scopes);
            break;

        case AST_LITERAL_INT:
        case AST_LITERAL_DOUBLE:
        case AST_LITERAL_STRING:
        case AST_LITERAL_BOOLEAN:
        case AST_IDENTIFIER:
        case AST_UNARY_OP:
        case AST_BINARY_OP:
            semantic_analyze_expression(node, scopes);
            break;
        case AST_WHILE_LOOP:
            semantic_analyze_while(node, scopes);
            break;

        default:
            print_error(ERR_INTERNAL);
            return;
    }
}
/**
 * @brief Analyzes a control-flow body in its own scope (if and while).
 */
void semantic_analyze_body(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (node->type == AST_BLOCK) {
        semantic_analyze_block(node, scopes);
        return;
    }

    if (!scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return;
    }

    semantic_analyze_statement(node, scopes);

    if (!scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
    }
}
/**
 * @brief Checks a while condition and analyzes its body.
 */
void semantic_analyze_while(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_WHILE_LOOP || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    DataType condition_type = semantic_analyze_expression(node->data.while_loop.condition, scopes);

    if (condition_type != BOOLEAN) {
        print_error(ERR_TYPE);
        return;
    }

    semantic_analyze_body(node->data.while_loop.body, scopes);
}