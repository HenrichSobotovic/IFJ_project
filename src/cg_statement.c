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
                char *value = gen_expression(context, argument);

                if (value == NULL) {
                    print_error(ERR_INTERNAL);
                    return;
                }

                cg_printf(context, "WRITE %s\n", value);
                free(value);
            }
            break;
        }
        case AST_VAR_DEF: {
            char *value = gen_expression(context, statement_node->data.var_def.expression);

            if (value == NULL) {
                print_error(ERR_INTERNAL);
                return;
            }

            const char *target =
                cg_bind_var(context, statement_node->data.var_def.name, statement_node->value_type);
            gen_move(context, target, statement_node->value_type, value,
                     statement_node->data.var_def.expression->value_type);
            free(value);
            break;
        }
        case AST_VAR_ASSIGN: {
            char *value = gen_expression(context, statement_node->data.var_assign.expression);

            if (value == NULL) {
                print_error(ERR_INTERNAL);
                return;
            }

            const CodeGenBinding *bind =
                cg_lookup_var(context, statement_node->data.var_assign.name);

            if (bind == NULL) {
                print_error(ERR_INTERNAL);
                return;
            }

            gen_move(context, bind->frame_name, bind->type, value,
                     statement_node->data.var_assign.expression->value_type);
            free(value);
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