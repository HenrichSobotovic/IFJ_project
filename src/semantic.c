/**
 * @file semantic.c
 *
 * @author Filip Simor (xsimorf00)
 * @date 6.11.2026
 */

#include "semantic.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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
DataType semantic_analyze_expression(const ASTNode *node, ScopeStack *scopes) {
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

        case AST_IF_STATEMENT:
            return semantic_analyze_if(node, scopes, true);

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}
/**
 * @brief Checks an assignment and returns its type compatibility.
 */
TypeCompatibility semantic_analyze_assignment(const ASTNode *node, ScopeStack *scopes) {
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

    SymResult result = symtable_add_var(scopes, node->data.var_def.name, variable_type,
                                        node->data.var_def.is_mutable);
    if (result == SYM_DUPLICATE) {
        print_error(ERR_REDEFINITION);
        return TYPE_INCOMPATIBLE;
    }
    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    return compatibility;
}
/**
 * @brief Analyzes a block and returns its last statement type.
 */
DataType semantic_analyze_block(const ASTNode *node, ScopeStack *scopes, bool value_required) {
    if (node == NULL || node->type != AST_BLOCK || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    if (!scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    DataType result = UNIT;
    const ASTNode *statement = node->data.block.statements;

    while (statement != NULL) {
        bool statement_value_required = value_required && statement->next == NULL;
        result = semantic_analyze_statement(statement, scopes, statement_value_required);

        statement = statement->next;
    }

    if (!scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    return result;
}
/**
 * @brief Analyzes a statement and returns its result type.
 */
DataType semantic_analyze_statement(const ASTNode *node, ScopeStack *scopes, bool value_required) {
    if (node == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    switch (node->type) {
        case AST_VAR_DEF:
            semantic_analyze_var_definition(node, scopes);
            return UNIT;

        case AST_VAR_ASSIGN:
            semantic_analyze_assignment(node, scopes);
            return UNIT;

        case AST_BLOCK:
            return semantic_analyze_block(node, scopes, value_required);

        case AST_LITERAL_INT:
        case AST_LITERAL_DOUBLE:
        case AST_LITERAL_STRING:
        case AST_LITERAL_BOOLEAN:
        case AST_IDENTIFIER:
        case AST_UNARY_OP:
        case AST_BINARY_OP:
            return semantic_analyze_expression(node, scopes);

        case AST_WHILE_LOOP:
            semantic_analyze_while(node, scopes);
            return UNIT;

        case AST_IF_STATEMENT:
            return semantic_analyze_if(node, scopes, value_required);

        case AST_FOR_LOOP:
            semantic_analyze_for(node, scopes);
            return UNIT;

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}
/**
 * @brief Analyzes a body in its own scope and returns its type.
 */
DataType semantic_analyze_body(const ASTNode *node, ScopeStack *scopes, bool value_required) {
    if (node == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    if (node->type == AST_BLOCK) {
        return semantic_analyze_block(node, scopes, value_required);
    }

    if (!scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    DataType result = semantic_analyze_statement(node, scopes, value_required);

    if (!scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    return result;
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

    semantic_analyze_body(node->data.while_loop.body, scopes, false);
}
/**
 * @brief Checks an if and determines its type when a value is required.
 */
DataType semantic_analyze_if(const ASTNode *node, ScopeStack *scopes, bool value_required) {
    if (node == NULL || node->type != AST_IF_STATEMENT || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    DataType condition_type =
        semantic_analyze_expression(node->data.if_statement.condition, scopes);

    if (condition_type != BOOLEAN) {
        print_error(ERR_TYPE);
        return UNKNOWN;
    }

    if (value_required && node->data.if_statement.else_block == NULL) {
        print_error(ERR_SYNTAX);
        return UNKNOWN;
    }

    DataType then_type =
        semantic_analyze_body(node->data.if_statement.then_block, scopes, value_required);

    DataType else_type = UNIT;

    if (node->data.if_statement.else_block != NULL) {
        else_type =
            semantic_analyze_body(node->data.if_statement.else_block, scopes, value_required);
    }

    if (!value_required) {
        return UNIT;
    }

    DataType result = UNKNOWN;

    if (!semantic_common_type(then_type, else_type, &result)) {
        print_error(ERR_TYPE);
        return UNKNOWN;
    }

    return result;
}
/**
 * @brief Checks the types of range bounds and an optional step.
 */
static void semantic_check_for_range(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_FOR_LOOP || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    DataType from_type = semantic_analyze_expression(node->data.for_loop.from, scopes);

    DataType end_type = semantic_analyze_expression(node->data.for_loop.to_or_until, scopes);

    if (from_type != INT || end_type != INT) {
        print_error(ERR_TYPE);
        return;
    }

    if (node->data.for_loop.step != NULL) {
        DataType step_type = semantic_analyze_expression(node->data.for_loop.step, scopes);

        if (step_type != INT) {
            print_error(ERR_TYPE);
            return;
        }

        const ASTNode *step = node->data.for_loop.step;

        while (step->type == AST_UNARY_OP &&
               (step->data.unary_op.op == TOKEN_PLUS || step->data.unary_op.op == TOKEN_MINUS)) {
            step = step->data.unary_op.operand;
        }

        if (step->type == AST_LITERAL_INT && step->data.int_val == 0) {
            print_error(ERR_SEMANTIC);
            return;
        }
    }
}
/**
 * @brief Checks a for range, iterator, guards and body.
 */
void semantic_analyze_for(const ASTNode *node, ScopeStack *scopes) {
    semantic_check_for_range(node, scopes);

    if (!scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return;
    }

    SymResult result = symtable_add_var(scopes, node->data.for_loop.iterator_name, INT, false);

    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTNode *guard = node->data.for_loop.guards;

    while (guard != NULL) {
        DataType guard_type = semantic_analyze_expression(guard, scopes);

        if (guard_type != BOOLEAN) {
            print_error(ERR_TYPE);
            return;
        }

        guard = guard->next;
    }

    semantic_analyze_body(node->data.for_loop.body, scopes, false);

    if (!scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
    }
}
/**
 * @brief Counts parameter lists and their parameters.
 */
static void semantic_count_parameters(const ASTNode *lists, size_t *list_count,
                                      size_t *parameter_count) {
    *list_count = 0;
    *parameter_count = 0;

    const ASTNode *list = lists;

    while (list != NULL) {
        if (list->type != AST_PARAM_LIST) {
            print_error(ERR_INTERNAL);
            return;
        }

        (*list_count)++;

        const ASTNode *parameter = list->data.param_list.parameters;

        while (parameter != NULL) {
            if (parameter->type != AST_PARAMETER) {
                print_error(ERR_INTERNAL);
                return;
            }

            (*parameter_count)++;
            parameter = parameter->next;
        }

        list = list->next;
    }
}
/**
 * @brief Collects parameter names, types and list sizes into prepared arrays.
 */
static void semantic_collect_parameters(const ASTNode *lists, const char **parameter_names,
                                        DataType *parameter_types, size_t *list_sizes) {
    size_t list_index = 0;
    size_t parameter_index = 0;

    const ASTNode *list = lists;

    while (list != NULL) {
        if (list->type != AST_PARAM_LIST) {
            print_error(ERR_INTERNAL);
            return;
        }

        list_sizes[list_index] = 0;

        const ASTNode *parameter = list->data.param_list.parameters;

        while (parameter != NULL) {
            if (parameter->type != AST_PARAMETER || parameter->data.parameter.name == NULL) {
                print_error(ERR_INTERNAL);
                return;
            }

            DataType type = parameter->data.parameter.type;

            if (!semantic_is_concrete_type(type)) {
                print_error(ERR_TYPE);
                return;
            }

            parameter_names[parameter_index] = parameter->data.parameter.name;
            parameter_types[parameter_index] = type;

            list_sizes[list_index]++;
            parameter_index++;

            parameter = parameter->next;
        }

        list_index++;
        list = list->next;
    }
}
/**
 * @brief Rejects duplicate parameter names across all parameter lists.
 */
static void semantic_check_parameter_names(const char *const *names, size_t parameter_count) {
    for (size_t i = 0; i < parameter_count; i++) {
        for (size_t j = 0; j < i; j++) {
            if (strcmp(names[i], names[j]) == 0) {
                print_error(ERR_REDEFINITION);
                return;
            }
        }
    }
}
/**
 * @brief Registers a function signature without analyzing its body.
 */
void semantic_register_function(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_FUNCTION_DEF || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTFunctionDef *function = &node->data.function_def;

    if (function->name == NULL || function->body == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    DataType return_type = UNKNOWN;

    if (function->return_type_declared) {
        return_type = function->return_type;

        if (!semantic_is_concrete_type(return_type)) {
            print_error(ERR_TYPE);
            return;
        }
    }

    const ASTNode *receiver = function->extension_receiver;

    if (receiver != NULL) {
        if (receiver->type != AST_PARAMETER || receiver->data.parameter.name == NULL) {
            print_error(ERR_INTERNAL);
            return;
        }

        if (!semantic_is_concrete_type(receiver->data.parameter.type)) {
            print_error(ERR_TYPE);
            return;
        }
    }

    size_t list_count = 0;
    size_t parameter_count = 0;

    semantic_count_parameters(function->param_lists, &list_count, &parameter_count);

    const char **parameter_names = NULL;
    DataType *parameter_types = NULL;
    size_t *list_sizes = NULL;

    if (parameter_count > 0) {
        parameter_names = calloc(parameter_count, sizeof(*parameter_names));
        parameter_types = calloc(parameter_count, sizeof(*parameter_types));
    }

    if (list_count > 0) {
        list_sizes = calloc(list_count, sizeof(*list_sizes));
    }

    if ((parameter_count > 0 && (parameter_names == NULL || parameter_types == NULL)) ||
        (list_count > 0 && list_sizes == NULL)) {
        free(parameter_names);
        free(parameter_types);
        free(list_sizes);
        print_error(ERR_INTERNAL);
        return;
    }

    semantic_collect_parameters(function->param_lists, parameter_names, parameter_types,
                                list_sizes);

    semantic_check_parameter_names(parameter_names, parameter_count);

    if (receiver != NULL) {
        for (size_t i = 0; i < parameter_count; i++) {
            if (strcmp(receiver->data.parameter.name, parameter_names[i]) == 0) {
                free(parameter_names);
                free(parameter_types);
                free(list_sizes);
                print_error(ERR_REDEFINITION);
                return;
            }
        }
    }

    SymResult result;

    if (receiver == NULL) {
        result = symtable_add_func_with_names(scopes, function->name, return_type, parameter_names,
                                              parameter_types, list_sizes, list_count,
                                              function->return_type_declared);
    } else {
        result = symtable_add_ext_method_with_names(
            scopes, receiver->data.parameter.type, function->name, return_type, parameter_names,
            parameter_types, list_sizes, list_count, function->return_type_declared);
    }

    free(parameter_names);
    free(parameter_types);
    free(list_sizes);

    if (result == SYM_DUPLICATE) {
        print_error(ERR_REDEFINITION);
        return;
    }

    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return;
    }
}
/**
 * @brief Registers all top-level function signatures before body analysis.
 */
void semantic_register_functions(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_PROGRAM || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTNode *declaration = node->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF) {
            semantic_register_function(declaration, scopes);
        }

        declaration = declaration->next;
    }
}
