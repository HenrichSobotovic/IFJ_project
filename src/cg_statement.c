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

                fprintf(context->out, "WRITE %s\n", value);
                free(value);
            }
            break;
        }
        default:
            break;
    }
}

void gen_function(CodeGenContext *context, ASTNode *function_node) {
    FILE *out = context->out;
    const ASTFunctionDef *function = &function_node->data.function_def;

    fprintf(out, "\nLABEL ");
    print_function_label(out, function_node);
    fprintf(out, "\n");
    fprintf(out, "PUSHFRAME\n");

    gen_statement(context, function->body);

    fprintf(out, "LABEL ");
    print_function_label(out, function_node);
    fprintf(out, "$end\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}