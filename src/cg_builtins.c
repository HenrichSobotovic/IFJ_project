/**
 * @file cg_builtins.c
 * @brief Code generator for builtins.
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
 * @brief the biggest number of builtin arguments has subStr and that is 3.
 */
#define CG_BUILTIN_MAX_ARGS 3

/**
 * @brief maps a member written with dot notation to the name of the builtin function.
 * @return name of the builtin function, or NULL if the member is not a builtin.
 */
static const char *member_to_builtin(const char *member_name, DataType receiver_type) {
    if (strcmp(member_name, "length") == 0 && receiver_type == STRING) {
        return "strLength";
    }
    if (strcmp(member_name, "toString") == 0) {
        return "toStr";
    }
    if (strcmp(member_name, "toInt") == 0 && receiver_type == DOUBLE) {
        return "toInt";
    }
    if (strcmp(member_name, "floor") == 0 && receiver_type == DOUBLE) {
        return "floor";
    }
    return NULL;
}

/**
 * @brief stores the argument nodes of the builtin call into args, nothing is generated.
 * For a dot member the object is the only argument.
 * @return number of stored arguments, at most CG_BUILTIN_MAX_ARGS.
 */
static size_t collect_builtin_args(ASTNode *call_node, ASTNode *args[]) {
    if (call_node->type == AST_MEMBER_ACCESS) {
        args[0] = call_node->data.member_access.object;
        return 1;
    }
    if (call_node->type == AST_FUNC_CALL) {
        if (call_node->data.func_call.arg_lists == NULL) {
            return 0;
        }

        size_t idx = 0;
        for (ASTNode *argument = call_node->data.func_call.arg_lists->data.arg_list.arguments;
             argument != NULL && idx < CG_BUILTIN_MAX_ARGS; argument = argument->next) {
            args[idx] = argument;

            idx++;
        }
        return idx;
    }
    return 0;
}

/**
 * @brief reads a value of the given type from the standard input.
 * @param type IFJcode26 type of the value: string, int, float or bool.
 * @return allocated temporary with the read value.
 */
static char *gen_read(CodeGenContext *context, const char *type, const char *fallback) {
    char *tmp = cg_new_temp(context);
    not_null_check(tmp);
    cg_printf(context, "READ %s %s\n", tmp, type);
    if (fallback != NULL) {
        size_t id = cg_next_label(context);
        cg_printf(context, "JUMPIFNEQ $read_fallback_%zu %s nil@nil\n", id, tmp);
        cg_printf(context, "MOVE %s %s\n", tmp, fallback);
        cg_printf(context, "LABEL $read_fallback_%zu\n", id);
    }
    return tmp;
}

/**
 * @brief generates a builtin consisting of one instruction with one operand.
 * @param instruction for example STRLEN, INT2CHAR or FLOAT2INT.
 * @return allocated temporary with the result.
 */
static char *gen_single_instruction(CodeGenContext *context, const char *instruction,
                                    ASTNode *argument) {
    char *value = gen_expression(context, argument);
    not_null_check(value);

    char *tmp = cg_new_temp(context);
    not_null_check(tmp);

    cg_printf(context, "%s %s %s\n", instruction, tmp, value);
    free(value);
    return tmp;
}

char *cg_gen_to_str(CodeGenContext *context, ASTNode *argument) {
    switch (argument->value_type) {
        case INT:
            return (gen_single_instruction(context, "INT2STR", argument));
        case DOUBLE:
            return (gen_single_instruction(context, "FLOAT2STR", argument));
        case STRING:
            return (gen_single_instruction(context, "MOVE", argument));
        case UNIT: {
            char *value = gen_expression(context, argument);
            not_null_check(value);
            free(value);

            char *tmp = cg_new_temp(context);
            not_null_check(tmp);
            cg_printf(context, "MOVE %s string@()\n", tmp);
            return tmp;
        }
        case BOOLEAN: {
            char *value = gen_expression(context, argument);
            not_null_check(value);

            char *tmp = cg_new_temp(context);
            not_null_check(tmp);

            size_t id = cg_next_label(context);
            cg_printf(context, "MOVE %s string@true\n", tmp);
            cg_printf(context, "JUMPIFEQ $tostr_end_%zu %s bool@true\n", id, value);
            cg_printf(context, "MOVE %s string@false\n", tmp);
            cg_printf(context, "LABEL $tostr_end_%zu\n", id);

            free(value);
            return tmp;
        }
        default:
            print_error(ERR_INTERNAL);
    }
    return NULL;
}

void cg_emit_builtin_subroutines(FILE *out) {
    // ord(s, i)
    fputs(
        "\nLABEL $builtin_ord\n"
        "PUSHFRAME\n"
        "DEFVAR LF@%retval\n"
        "DEFVAR LF@len\n"
        "DEFVAR LF@cond\n"
        "MOVE LF@%retval int@-1\n"
        "LT LF@cond LF@%arg1 int@0\n"
        "JUMPIFEQ $builtin_ord_end LF@cond bool@true\n"
        "STRLEN LF@len LF@%arg0\n"
        "LT LF@cond LF@%arg1 LF@len\n"
        "JUMPIFEQ $builtin_ord_end LF@cond bool@false\n"
        "STRI2INT LF@%retval LF@%arg0 LF@%arg1\n"
        "LABEL $builtin_ord_end\n"
        "POPFRAME\n"
        "RETURN\n",
        out);

    // subStr(s, start, end)
    fputs(
        "\nLABEL $builtin_subStr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@%retval\n"
        "DEFVAR LF@len\n"
        "DEFVAR LF@cond\n"
        "DEFVAR LF@idx\n"
        "DEFVAR LF@char\n"
        "STRLEN LF@len LF@%arg0\n"
        "LT LF@cond LF@%arg1 int@0\n"
        "JUMPIFEQ $builtin_subStr_error LF@cond bool@true\n"
        "LT LF@cond LF@%arg2 int@0\n"
        "JUMPIFEQ $builtin_subStr_error LF@cond bool@true\n"
        "GT LF@cond LF@%arg1 LF@%arg2\n"
        "JUMPIFEQ $builtin_subStr_error LF@cond bool@true\n"
        "LT LF@cond LF@%arg1 LF@len\n"
        "JUMPIFEQ $builtin_subStr_error LF@cond bool@false\n"
        "GT LF@cond LF@%arg2 LF@len\n"
        "JUMPIFEQ $builtin_subStr_error LF@cond bool@true\n"
        "MOVE LF@%retval string@\n"
        "MOVE LF@idx LF@%arg1\n"
        "LABEL $builtin_subStr_loop\n"
        "JUMPIFEQ $builtin_subStr_end LF@idx LF@%arg2\n"
        "GETCHAR LF@char LF@%arg0 LF@idx\n"
        "CONCAT LF@%retval LF@%retval LF@char\n"
        "ADD LF@idx LF@idx int@1\n"
        "JUMP $builtin_subStr_loop\n"
        "LABEL $builtin_subStr_end\n"
        "POPFRAME\n"
        "RETURN\n"
        "LABEL $builtin_subStr_error\n"
        "EXIT int@40\n",
        out);
}

/**
 * @brief calls a builtin subroutine.
 * All arguments are evaluated before CREATEFRAME, a nested call would overwrite TF.
 * @return allocated temporary with the result.
 */
static char *gen_builtin_call(CodeGenContext *context, const char *label, ASTNode *args[],
                              size_t count) {
    char *values[CG_BUILTIN_MAX_ARGS] = {NULL};

    for (size_t idx = 0; idx < count; idx++) {
        values[idx] = gen_expression(context, args[idx]);
        not_null_check(values[idx]);
        if (idx + 1 < count) {
            values[idx] = cg_snapshot_var(context, values[idx]);
        }
    }

    cg_printf(context, "CREATEFRAME\n");

    for (size_t idx = 0; idx < count; idx++) {
        cg_printf(context, "DEFVAR TF@%%arg%zu\n", idx);
        cg_printf(context, "MOVE TF@%%arg%zu %s\n", idx, values[idx]);
        free(values[idx]);
    }

    cg_printf(context, "CALL %s\n", label);

    char *tmp = cg_new_temp(context);
    not_null_check(tmp);
    cg_printf(context, "MOVE %s TF@%%retval\n", tmp);
    return tmp;
}

/**
 * @brief rounds a Double value down to the nearest whole number.
 * FLOAT2INT rounds toward zero, so negative non-whole values are decreased by one.
 * @return allocated temporary with the Double result.
 */
static char *gen_floor(CodeGenContext *context, ASTNode *argument) {
    char *value = gen_expression(context, argument);
    not_null_check(value);
    char *int_tmp = cg_new_temp(context);
    not_null_check(int_tmp);
    char *result_tmp = cg_new_temp(context);
    not_null_check(result_tmp);
    char *cond_tmp = cg_new_temp(context);
    not_null_check(cond_tmp);

    size_t id = cg_next_label(context);
    cg_printf(context, "FLOAT2INT %s %s\n", int_tmp, value);
    cg_printf(context, "INT2FLOAT %s %s\n", result_tmp, int_tmp);
    cg_printf(context, "GT %s %s %s\n", cond_tmp, result_tmp, value);
    cg_printf(context, "JUMPIFEQ $floor_end_%zu %s bool@false\n", id, cond_tmp);
    cg_printf(context, "SUB %s %s float@0x1p+0\n", result_tmp, result_tmp);
    cg_printf(context, "LABEL $floor_end_%zu\n", id);
    free(value);
    free(int_tmp);
    free(cond_tmp);
    return result_tmp;
}

/**
 * @brief prints one value without a separator, Unit is printed as "()".
 * @return allocated temporary with nil@nil, the value () of print.
 */
static char *gen_print(CodeGenContext *context, ASTNode *argument) {
    char *value = gen_expression(context, argument);
    not_null_check(value);

    if (argument->value_type == UNIT) {
        cg_printf(context, "WRITE string@()\n");
    } else {
        cg_printf(context, "WRITE %s\n", value);
    }
    free(value);

    char *tmp = cg_new_temp(context);
    not_null_check(tmp);
    cg_printf(context, "MOVE %s nil@nil\n", tmp);
    return tmp;
}

char *cg_gen_builtin(CodeGenContext *context, ASTNode *call_node) {
    const char *name = NULL;

    if (call_node->type == AST_FUNC_CALL) {
        name = call_node->data.func_call.name;
    } else if (call_node->type == AST_MEMBER_ACCESS &&
               call_node->data.member_access.arg_lists == NULL) {
        name = member_to_builtin(call_node->data.member_access.member_name,
                                 call_node->data.member_access.object->value_type);
    }

    // not a builtin, the call is generated as a user function
    if (name == NULL) {
        return NULL;
    }

    ASTNode *args[CG_BUILTIN_MAX_ARGS] = {NULL};
    size_t count = collect_builtin_args(call_node, args);

    if (strcmp(name, "readLine") == 0) {
        return (gen_read(context, "string", NULL));
    }
    if (strcmp(name, "readInt") == 0) {
        return (gen_read(context, "int", "int@0"));
    }
    if (strcmp(name, "readDouble") == 0) {
        return (gen_read(context, "float", "float@0x0p+0"));
    }
    if (strcmp(name, "readBoolean") == 0) {
        return (gen_read(context, "bool", "bool@false"));
    }
    if (strcmp(name, "strLength") == 0) {
        return (gen_single_instruction(context, "STRLEN", args[0]));
    }
    if (strcmp(name, "chr") == 0) {
        return (gen_single_instruction(context, "INT2CHAR", args[0]));
    }
    if (strcmp(name, "toInt") == 0) {
        if (args[0]->value_type == INT) {
            return (gen_single_instruction(context, "MOVE", args[0]));
        } else {
            return (gen_single_instruction(context, "FLOAT2INT", args[0]));
        }
    }
    if (strcmp(name, "toStr") == 0) {
        return (cg_gen_to_str(context, args[0]));
    }
    if (strcmp(name, "subStr") == 0) {
        return (gen_builtin_call(context, "$builtin_subStr", args, count));
    }
    if (strcmp(name, "ord") == 0) {
        return (gen_builtin_call(context, "$builtin_ord", args, count));
    }
    if (strcmp(name, "floor") == 0 && call_node->type == AST_MEMBER_ACCESS) {
        return (gen_floor(context, args[0]));
    }
    if (strcmp(name, "print") == 0) {
        return (gen_print(context, args[0]));
    }
    return NULL;
}
