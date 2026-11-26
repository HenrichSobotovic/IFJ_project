/**
 * @file ast.c
 * @brief Abstract Syntax Tree construction and destruction
 * @author Henrich Sobotovic (xsoboth00)
 * @date 4.10.2026
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"

/**
 * @brief Reports an internal allocation failure and terminates the compiler.
 */
static void handle_allocation_failure(void) {
    print_error(ERR_INTERNAL);
}

/**
 * @brief Duplicates an owned AST string.
 * @param value String to duplicate.
 * @return Allocated copy of value.
 */
static char *duplicate_string(const char *value) {
    char *copy;

    if (value == NULL) {
        handle_allocation_failure();
    }

    // +1 for null terminator
    copy = malloc(strlen(value) + 1);
    if (copy == NULL) {
        handle_allocation_failure();
    }

    strcpy(copy, value);
    return copy;
}

ASTNode *create_program_node(ASTNode *declarations) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_PROGRAM;
    node->data.program.declarations = declarations;
    // Initialize next pointer to NULL,
    // calloc already sets it to zero, but this is explicit for clarity
    // it is the same in every other node creation function below
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_function_def_node(char *name, ASTNode *param_lists, DataType return_type,
                                  ASTNode *body, bool return_type_declared,
                                  ASTNode *extension_receiver, bool is_main) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_FUNCTION_DEF;
    // Duplicate the function name to ensure the AST owns its own copy
    node->data.function_def.name = duplicate_string(name);
    node->data.function_def.param_lists = param_lists;
    node->data.function_def.return_type = return_type;
    node->data.function_def.body = body;
    node->data.function_def.return_type_declared = return_type_declared;
    node->data.function_def.is_main = is_main;
    node->data.function_def.extension_receiver = extension_receiver;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_return_node(ASTNode *expression) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_RETURN;
    node->data.return_stmt.expression = expression;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_var_def_node(char *name, bool is_mutable, DataType explicit_type,
                             ASTNode *expression) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_VAR_DEF;
    node->data.var_def.name = duplicate_string(name);
    node->data.var_def.is_mutable = is_mutable;
    node->data.var_def.explicit_type = explicit_type;
    node->data.var_def.expression = expression;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_var_assign_node(char *name, ASTNode *expression) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_VAR_ASSIGN;
    node->data.var_assign.name = duplicate_string(name);
    node->data.var_assign.expression = expression;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_if_node(ASTNode *condition, ASTNode *then_block, ASTNode *else_block) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_IF_STATEMENT;
    node->data.if_statement.condition = condition;
    node->data.if_statement.then_block = then_block;
    node->data.if_statement.else_block = else_block;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_while_node(ASTNode *condition, ASTNode *body) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_WHILE_LOOP;
    node->data.while_loop.condition = condition;
    node->data.while_loop.body = body;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_for_loop_node(char *iterator_name, ASTNode *from, ASTNode *to_or_until,
                              bool is_until, ASTNode *step, ASTNode *guards, ASTNode *body) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_FOR_LOOP;
    node->data.for_loop.iterator_name = duplicate_string(iterator_name);
    node->data.for_loop.from = from;
    node->data.for_loop.to_or_until = to_or_until;
    node->data.for_loop.is_until = is_until;
    node->data.for_loop.step = step;
    node->data.for_loop.guards = guards;
    node->data.for_loop.body = body;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_block_node(ASTNode *statements) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_BLOCK;
    node->data.block.statements = statements;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_binary_op_node(TokenType op, ASTNode *left, ASTNode *right) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_BINARY_OP;
    node->data.binary_op.op = op;
    node->data.binary_op.left = left;
    node->data.binary_op.right = right;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_unary_op_node(TokenType op, ASTNode *operand) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_UNARY_OP;
    node->data.unary_op.op = op;
    node->data.unary_op.operand = operand;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_int_literal_node(int value) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_LITERAL_INT;
    node->data.int_val = value;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_double_literal_node(double value) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_LITERAL_DOUBLE;
    node->data.double_val = value;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_string_literal_node(char *value) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_LITERAL_STRING;
    node->data.string_val = duplicate_string(value);
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_boolean_literal_node(bool value) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_LITERAL_BOOLEAN;
    node->data.boolean_val = value;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_unit_literal_node(void) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_LITERAL_UNIT;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_identifier_node(char *name) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_IDENTIFIER;
    node->data.identifier.name = duplicate_string(name);
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_func_call_node(char *name, ASTNode *arg_lists) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_FUNC_CALL;
    node->data.func_call.name = duplicate_string(name);
    node->data.func_call.arg_lists = arg_lists;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_member_access_node(ASTNode *object, char *member_name, ASTNode *arg_lists) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_MEMBER_ACCESS;
    node->data.member_access.object = object;
    node->data.member_access.member_name = duplicate_string(member_name);
    node->data.member_access.arg_lists = arg_lists;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_param_list_node(ASTNode *parameters) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_PARAM_LIST;
    node->data.param_list.parameters = parameters;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_arg_list_node(ASTNode *arguments) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_ARG_LIST;
    node->data.arg_list.arguments = arguments;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_interpolated_string_node(ASTNode *parts) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_INTERPOLATED_STRING;
    node->data.interpolated_string.parts = parts;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

ASTNode *create_parameter_node(char *name, DataType type) {
    ASTNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        handle_allocation_failure();
    }

    node->type = AST_PARAMETER;
    node->data.parameter.name = duplicate_string(name);
    node->data.parameter.type = type;
    node->value_type = UNKNOWN;
    node->next = NULL;
    return node;
}

/**
 * Function was generated by AI (Gemini Argon). Prompt:
 * Implement function free_ast in ast.c to recursively free all child AST subtrees and owned
 * heap strings. Use combination of switch statement and recursion to free all child nodes.
 * The function should handle all AST node types defined in ast.h
 */
void free_ast(ASTNode *node) {
    while (node != NULL) {
        // Store the next pointer before freeing the current node
        ASTNode *next = node->next;

        switch (node->type) {
            case AST_PROGRAM:
                free_ast(node->data.program.declarations);
                break;

            case AST_FUNCTION_DEF:
                free(node->data.function_def.name);
                free_ast(node->data.function_def.param_lists);
                free_ast(node->data.function_def.body);
                free_ast(node->data.function_def.extension_receiver);
                break;

            case AST_RETURN:
                free_ast(node->data.return_stmt.expression);
                break;

            case AST_VAR_DEF:
                free(node->data.var_def.name);
                free_ast(node->data.var_def.expression);
                break;

            case AST_VAR_ASSIGN:
                free(node->data.var_assign.name);
                free_ast(node->data.var_assign.expression);
                break;

            case AST_IF_STATEMENT:
                free_ast(node->data.if_statement.condition);
                free_ast(node->data.if_statement.then_block);
                free_ast(node->data.if_statement.else_block);
                break;

            case AST_WHILE_LOOP:
                free_ast(node->data.while_loop.condition);
                free_ast(node->data.while_loop.body);
                break;

            case AST_FOR_LOOP:
                free(node->data.for_loop.iterator_name);
                free_ast(node->data.for_loop.from);
                free_ast(node->data.for_loop.to_or_until);
                free_ast(node->data.for_loop.step);
                free_ast(node->data.for_loop.guards);
                free_ast(node->data.for_loop.body);
                break;

            case AST_BLOCK:
                free_ast(node->data.block.statements);
                break;

            case AST_BINARY_OP:
                free_ast(node->data.binary_op.left);
                free_ast(node->data.binary_op.right);
                break;

            case AST_UNARY_OP:
                free_ast(node->data.unary_op.operand);
                break;

            case AST_LITERAL_STRING:
                free(node->data.string_val);
                break;

            case AST_IDENTIFIER:
                free(node->data.identifier.name);
                break;

            case AST_FUNC_CALL:
                free(node->data.func_call.name);
                free_ast(node->data.func_call.arg_lists);
                break;

            case AST_PARAMETER:
                free(node->data.parameter.name);
                break;

            case AST_MEMBER_ACCESS:
                free_ast(node->data.member_access.object);
                free(node->data.member_access.member_name);
                free_ast(node->data.member_access.arg_lists);
                break;

            case AST_PARAM_LIST:
                free_ast(node->data.param_list.parameters);
                break;

            case AST_ARG_LIST:
                free_ast(node->data.arg_list.arguments);
                break;

            case AST_INTERPOLATED_STRING:
                free_ast(node->data.interpolated_string.parts);
                break;

            // For literal int, double, and boolean, no additional memory to free
            case AST_LITERAL_INT:
            case AST_LITERAL_DOUBLE:
            case AST_LITERAL_BOOLEAN:
            case AST_LITERAL_UNIT:
                break;
        }

        free(node);
        node = next;
    }
}
