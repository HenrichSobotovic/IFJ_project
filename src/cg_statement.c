/**
 * @file cg_statement.c
 * @brief Code generator for statements.
 * @author Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen.h"
#include "codegen_internal.h"
#include "error.h"

/**
 * @brief prints the label of the function without the end of line.
 * A normal function has the label fn$name, an extension method ext$Type$name.
 */
static void print_function_label(FILE *out, const ASTNode *function) {
    const ASTNode *receiver = function->data.function_def.extension_receiver;

    if (receiver == NULL) {
        fprintf(out, "$fn_%s", function->data.function_def.name);
    } else {
        fprintf(out, "$ext_%s$%s", datatype_name(receiver->data.parameter.type),
                function->data.function_def.name);
    }
}

/**
 * @brief moves the value into the target variable.
 * If an Int value is stored into a Double variable, INT2FLOAT is emitted instead of MOVE.
 */
static void gen_move(CodeGenContext *context, const char *target, DataType target_type,
                     const char *value, DataType value_type) {
    if (target_type == DOUBLE && value_type == INT) {
        cg_printf(context, "INT2FLOAT %s %s\n", target, value);
    } else {
        cg_printf(context, "MOVE %s %s\n", target, value);
    }
}

void not_null_check(const void *ptr) {
    if (ptr == NULL) {
        print_error(ERR_INTERNAL);
    }
}

/**
 * @brief generates the expression and checks that the operand was created.
 * @return allocated operand with the result.
 */
static char *checked_expression(CodeGenContext *context, ASTNode *expression_node) {
    char *value = gen_expression(context, expression_node);
    not_null_check(value);
    return value;
}

/**
 * @brief generates a statement or block in its own scope.
 */
static void scoped_statement(CodeGenContext *context, ASTNode *statement_node) {
    cg_scope_push(context);
    gen_statement(context, statement_node);
    cg_scope_pop(context);
}

/**
 * @brief copies the operand into a new temporary so it is read only once.
 * @return allocated temporary name.
 */
static char *copy_to_temp(CodeGenContext *context, char *value) {
    char *tmp = cg_new_temp(context);
    not_null_check(tmp);
    cg_printf(context, "MOVE %s %s\n", tmp, value);
    free(value);
    return tmp;
}

/**
 * @brief emits the for-loop end test, jumps to $for_end_<id> when the loop is over.
 */
static void for_end_check(CodeGenContext *context, size_t id, const char *iterator, const char *end,
                          bool is_until, bool descending, const char *result) {
    const char *relation;

    if (descending != is_until) {
        relation = "LT";
    } else {
        relation = "GT";
    }

    const char *exit_when;

    if (is_until) {
        exit_when = "false";
    } else {
        exit_when = "true";
    }

    cg_printf(context, "%s %s %s %s\n", relation, result, iterator, end);
    cg_printf(context, "JUMPIFEQ $for_end_%zu %s bool@%s\n", id, result, exit_when);
}

void gen_statement(CodeGenContext *context, ASTNode *statement_node) {
    switch (statement_node->type) {
        case AST_BLOCK: {
            ASTNode *statement = statement_node->data.block.statements;

            while (statement != NULL) {
                gen_statement(context, statement);
                statement = statement->next;
            }
            break;
        }
        case AST_FUNC_CALL: {
            const ASTFuncCall *call = &statement_node->data.func_call;

            if (strcmp(call->name, "print") == 0) {
                ASTNode *argument = call->arg_lists->data.arg_list.arguments;
                char *value = checked_expression(context, argument);

                cg_printf(context, "WRITE %s\n", value);
                free(value);
            }
            break;
        }
        case AST_VAR_DEF: {
            const ASTVarDef *var_def = &statement_node->data.var_def;
            char *value = checked_expression(context, var_def->expression);

            const char *target = cg_bind_var(context, var_def->name, statement_node->value_type);
            gen_move(context, target, statement_node->value_type, value,
                     var_def->expression->value_type);
            free(value);
            break;
        }
        case AST_VAR_ASSIGN: {
            const ASTVarAssign *var_assign = &statement_node->data.var_assign;
            char *value = checked_expression(context, var_assign->expression);

            const CodeGenBinding *bind = cg_lookup_var(context, var_assign->name);

            not_null_check(bind);

            gen_move(context, bind->frame_name, bind->type, value,
                     var_assign->expression->value_type);
            free(value);
            break;
        }
        case AST_IF_STATEMENT: {
            const ASTIfStatement *if_statement = &statement_node->data.if_statement;
            size_t id = cg_next_label(context);
            char *value = checked_expression(context, if_statement->condition);

            cg_printf(context, "JUMPIFEQ $if_else_%zu %s bool@false\n", id, value);
            free(value);

            scoped_statement(context, if_statement->then_block);

            cg_printf(context, "JUMP $if_end_%zu\n", id);
            cg_printf(context, "LABEL $if_else_%zu\n", id);

            if (if_statement->else_block != NULL) {
                scoped_statement(context, if_statement->else_block);
            }

            cg_printf(context, "LABEL $if_end_%zu\n", id);
            break;
        }
        case AST_WHILE_LOOP: {
            const ASTWhileLoop *while_loop = &statement_node->data.while_loop;
            size_t id = cg_next_label(context);

            cg_printf(context, "LABEL $while_cond_%zu\n", id);

            char *value = checked_expression(context, while_loop->condition);

            cg_printf(context, "JUMPIFEQ $while_end_%zu %s bool@false\n", id, value);
            free(value);

            scoped_statement(context, while_loop->body);

            cg_printf(context, "JUMP $while_cond_%zu\n", id);
            cg_printf(context, "LABEL $while_end_%zu\n", id);
            break;
        }
        case AST_FOR_LOOP: {
            const ASTForLoop *for_loop = &statement_node->data.for_loop;
            size_t id = cg_next_label(context);

            char *value_from = checked_expression(context, for_loop->from);
            char *value_to_or_until =
                copy_to_temp(context, checked_expression(context, for_loop->to_or_until));
            char *value_step = NULL;
            char *descending = NULL;

            if (for_loop->step != NULL) {
                value_step = copy_to_temp(context, checked_expression(context, for_loop->step));
                cg_printf(context, "JUMPIFNEQ $for_ok_%zu %s int@0\n", id, value_step);
                cg_printf(context, "EXIT int@40\n");
                cg_printf(context, "LABEL $for_ok_%zu\n", id);

                descending = cg_new_temp(context);
                not_null_check(descending);
                cg_printf(context, "LT %s %s int@0\n", descending, value_step);
            }

            cg_scope_push(context);
            const char *iterator = cg_bind_var(context, for_loop->iterator_name, INT);
            not_null_check(iterator);
            cg_printf(context, "MOVE %s %s\n", iterator, value_from);
            free(value_from);

            char *finished = cg_new_temp(context);
            not_null_check(finished);

            cg_printf(context, "LABEL $for_cond_%zu\n", id);

            if (descending != NULL) {
                cg_printf(context, "JUMPIFEQ $for_down_%zu %s bool@true\n", id, descending);
            }

            for_end_check(context, id, iterator, value_to_or_until, for_loop->is_until, false,
                          finished);

            if (descending != NULL) {
                cg_printf(context, "JUMP $for_body_%zu\n", id);
                cg_printf(context, "LABEL $for_down_%zu\n", id);
                for_end_check(context, id, iterator, value_to_or_until, for_loop->is_until, true,
                              finished);
            }

            cg_printf(context, "LABEL $for_body_%zu\n", id);

            for (ASTNode *guard = for_loop->guards; guard != NULL; guard = guard->next) {
                char *value = checked_expression(context, guard);
                cg_printf(context, "JUMPIFEQ $for_step_%zu %s bool@false\n", id, value);
                free(value);
            }

            scoped_statement(context, for_loop->body);

            cg_printf(context, "LABEL $for_step_%zu\n", id);

            if (value_step != NULL) {
                cg_printf(context, "ADD %s %s %s\n", iterator, iterator, value_step);
            } else {
                cg_printf(context, "ADD %s %s int@1\n", iterator, iterator);
            }

            cg_printf(context, "JUMP $for_cond_%zu\n", id);
            cg_printf(context, "LABEL $for_end_%zu\n", id);
            cg_scope_pop(context);

            free(value_to_or_until);
            free(value_step);
            free(descending);
            free(finished);
            break;
        }
        default:
            break;
    }
}

void gen_function(CodeGenContext *context, ASTNode *function_node) {
    FILE *out = context->out;
    const ASTFunctionDef *function = &function_node->data.function_def;

    context->current_function = function_node;
    cg_scope_push(context);
    gen_statement(context, function->body);

    fprintf(out, "\nLABEL ");
    print_function_label(out, function_node);
    fprintf(out, "\n");
    fprintf(out, "PUSHFRAME\n");

    for (size_t idx = 0; idx < context->defvars.count; idx++) {
        fprintf(out, "DEFVAR %s\n", context->defvars.names[idx]);
    }

    if (context->body.data != NULL) {
        fputs(context->body.data, out);
    }

    fprintf(out, "LABEL ");
    print_function_label(out, function_node);
    fprintf(out, "$end\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");

    cg_buffer_clear(&context->body);
    cg_defvars_clear(&context->defvars);
    cg_scope_pop(context);
    context->current_function = NULL;
}