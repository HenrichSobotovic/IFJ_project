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
 * @brief creates the label of the function.
 * A normal function has the label $fn_name, an extension method $ext_Type$name.
 * @return allocated label.
 */
static char *create_function_label(const ASTFunctionDef *function) {
    const ASTNode *receiver = function->extension_receiver;
    char *label;

    if (receiver == NULL) {
        label = cg_format("$fn_%s", function->name);
    } else {
        label =
            cg_format("$ext_%s$%s", datatype_name(receiver->data.parameter.type), function->name);
    }

    not_null_check(label);
    return label;
}

/**
 * @brief binds the parameter as a local variable and copies its value from the source.
 */
static void bind_parameter(CodeGenContext *context, const ASTNode *parameter, const char *source) {
    const ASTParameter *param = &parameter->data.parameter;
    const char *target = cg_bind_var(context, param->name, param->type);
    not_null_check(target);
    cg_printf(context, "MOVE %s %s\n", target, source);
}

/**
 * @brief binds the receiver and all parameters of the function.
 */
static void bind_parameters(CodeGenContext *context, const ASTFunctionDef *function) {
    if (function->extension_receiver != NULL) {
        bind_parameter(context, function->extension_receiver, "LF@%receiver");
    }

    size_t idx = 0;

    for (const ASTNode *list = function->param_lists; list != NULL; list = list->next) {
        for (const ASTNode *parameter = list->data.param_list.parameters; parameter != NULL;
             parameter = parameter->next) {
            char *source = cg_format("LF@%%arg%zu", idx);
            not_null_check(source);
            bind_parameter(context, parameter, source);
            free(source);
            idx++;
        }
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

/**
 * @brief returns the return type of the function, the inferred one if it is not declared.
 */
static DataType get_function_return_type(const ASTNode *function_node) {
    const ASTFunctionDef *function_def = &function_node->data.function_def;

    if (function_def->return_type_declared) {
        return function_def->return_type;
    }
    return function_node->value_type;
}

/**
 * @brief stores the returned value into LF@%retval.
 * In a Unit function the value is evaluated only for its side effects and discarded.
 */
static void store_return_value(CodeGenContext *context, ASTNode *expression_node) {
    DataType return_type = get_function_return_type(context->current_function);
    char *value = checked_expression(context, expression_node);

    if (return_type != UNIT) {
        gen_move(context, "LF@%retval", return_type, value, expression_node->value_type);
    }

    free(value);
}

bool cg_is_value_node(const ASTNode *node) {
    switch (node->type) {
        case AST_BINARY_OP:
        case AST_FUNC_CALL:
        case AST_IDENTIFIER:
        case AST_INTERPOLATED_STRING:
        case AST_LITERAL_BOOLEAN:
        case AST_LITERAL_DOUBLE:
        case AST_LITERAL_INT:
        case AST_LITERAL_STRING:
        case AST_LITERAL_UNIT:
        case AST_MEMBER_ACCESS:
        case AST_UNARY_OP:
            return true;
        default:
            return false;
    }
}

/**
 * @brief generates the last statement of the function body.
 */
static void gen_result_statement(CodeGenContext *context, ASTNode *statement_node) {
    DataType return_type = get_function_return_type(context->current_function);

    if (return_type != UNIT && statement_node->type == AST_IF_STATEMENT) {
        cg_gen_if_to_dst(context, statement_node, "LF@%retval", return_type);
    } else if (return_type != UNIT && cg_is_value_node(statement_node)) {
        store_return_value(context, statement_node);
    } else {
        gen_statement(context, statement_node);
    }
}

/**
 * @brief generates the function body including its implicit return value.
 */
static void gen_function_body(CodeGenContext *context, ASTNode *body) {
    if (body->type != AST_BLOCK) {
        gen_result_statement(context, body);
        return;
    }

    for (ASTNode *statement = body->data.block.statements; statement != NULL;
         statement = statement->next) {
        if (statement->next == NULL) {
            gen_result_statement(context, statement);
        } else {
            gen_statement(context, statement);
        }
    }
}

/**
 * @brief finds the definition of the called function.
 * An extension method is matched also by the type of its receiver.
 * @return function definition, or NULL if it does not exist.
 */
static const ASTFunctionDef *find_function(const CodeGenContext *context, const char *name,
                                           const ASTNode *object) {
    const ASTNode *declaration = context->program->data.program.declarations;

    for (; declaration != NULL; declaration = declaration->next) {
        if (declaration->type != AST_FUNCTION_DEF) {
            continue;
        }

        const ASTFunctionDef *function_def = &declaration->data.function_def;
        const ASTNode *ext_receiver = function_def->extension_receiver;

        if (strcmp(function_def->name, name) != 0) {
            continue;
        }

        if (object == NULL && ext_receiver == NULL) {
            return function_def;
        }

        if (object != NULL && ext_receiver != NULL &&
            ext_receiver->data.parameter.type == object->value_type) {
            return function_def;
        }
    }
    return NULL;
}

/**
 * @brief finds the parameter with the given index, parameter lists are counted as one list.
 * @return parameter, or NULL if the function has fewer parameters.
 */
static const ASTParameter *nth_parameter(const ASTFunctionDef *function, size_t idx) {
    size_t current_param = 0;

    for (const ASTNode *list = function->param_lists; list != NULL; list = list->next) {
        for (const ASTNode *parameter = list->data.param_list.parameters; parameter != NULL;
             parameter = parameter->next) {
            if (current_param == idx) {
                return &parameter->data.parameter;
            }
            current_param++;
        }
    }
    return NULL;
}

/**
 * @brief counts the arguments in all argument lists of the call.
 */
static size_t count_arguments(const ASTNode *arg_lists) {
    size_t arg_count = 0;

    for (const ASTNode *list = arg_lists; list != NULL; list = list->next) {
        for (const ASTNode *argument = list->data.arg_list.arguments; argument != NULL;
             argument = argument->next) {
            arg_count++;
        }
    }
    return arg_count;
}

char *cg_gen_call(CodeGenContext *context, ASTNode *call_node) {
    ASTNode *object = NULL;
    const char *name;
    ASTNode *arg_lists;

    if (call_node->type == AST_MEMBER_ACCESS) {
        object = call_node->data.member_access.object;
        name = call_node->data.member_access.member_name;
        arg_lists = call_node->data.member_access.arg_lists;
    } else {
        name = call_node->data.func_call.name;
        arg_lists = call_node->data.func_call.arg_lists;
    }

    char *result = cg_gen_builtin(context, call_node);

    if (result != NULL) {
        return result;
    }

    const ASTFunctionDef *function = find_function(context, name, object);
    not_null_check(function);

    // everything is evaluated before CREATEFRAME, a nested call would overwrite TF
    char *receiver = NULL;
    size_t arg_count = count_arguments(arg_lists);
    if (object != NULL) {
        receiver = checked_expression(context, object);
        if (arg_count > 0) {
            receiver = cg_snapshot_var(context, receiver);
        }
    }
    char **operands = NULL;

    if (arg_count > 0) {
        operands = malloc(arg_count * sizeof(char *));
        not_null_check(operands);
    }

    size_t idx = 0;

    for (ASTNode *list = arg_lists; list != NULL; list = list->next) {
        for (ASTNode *argument = list->data.arg_list.arguments; argument != NULL;
             argument = argument->next) {
            operands[idx] = checked_expression(context, argument);
            if (idx + 1 < arg_count) {
                operands[idx] = cg_snapshot_var(context, operands[idx]);
            }
            idx++;
        }
    }

    cg_printf(context, "CREATEFRAME\n");

    if (receiver != NULL) {
        cg_printf(context, "DEFVAR TF@%%receiver\n");
        cg_printf(context, "MOVE TF@%%receiver %s\n", receiver);
        free(receiver);
    }

    idx = 0;

    for (ASTNode *list = arg_lists; list != NULL; list = list->next) {
        for (ASTNode *argument = list->data.arg_list.arguments; argument != NULL;
             argument = argument->next) {
            const ASTParameter *param = nth_parameter(function, idx);
            not_null_check(param);

            char *target = cg_format("TF@%%arg%zu", idx);
            not_null_check(target);

            cg_printf(context, "DEFVAR %s\n", target);
            gen_move(context, target, param->type, operands[idx], argument->value_type);
            free(target);
            free(operands[idx]);
            idx++;
        }
    }

    free(operands);

    char *label = create_function_label(function);
    cg_printf(context, "CALL %s\n", label);
    free(label);

    char *tmp = cg_new_temp(context);
    not_null_check(tmp);
    cg_printf(context, "MOVE %s TF@%%retval\n", tmp);
    return tmp;
}

void gen_statement(CodeGenContext *context, ASTNode *statement_node) {
    switch (statement_node->type) {
        case AST_BINARY_OP:
        case AST_FUNC_CALL:
        case AST_IDENTIFIER:
        case AST_INTERPOLATED_STRING:
        case AST_MEMBER_ACCESS:
        case AST_UNARY_OP:
            free(gen_expression(context, statement_node));
            break;
        case AST_LITERAL_BOOLEAN:
        case AST_LITERAL_DOUBLE:
        case AST_LITERAL_INT:
        case AST_LITERAL_STRING:
        case AST_LITERAL_UNIT:
            break;
        case AST_BLOCK: {
            ASTNode *statement = statement_node->data.block.statements;

            while (statement != NULL) {
                gen_statement(context, statement);
                statement = statement->next;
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

            char *value_from =
                cg_snapshot_var(context, checked_expression(context, for_loop->from));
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
        case AST_RETURN: {
            const ASTReturn *ret = &statement_node->data.return_stmt;

            if (ret->expression) {
                store_return_value(context, ret->expression);
            }

            cg_printf(context, "JUMP %s$end\n", context->function_label);
            break;
        }
        default:
            print_error(ERR_INTERNAL);
            break;
    }
}

void gen_function(CodeGenContext *context, ASTNode *function_node) {
    FILE *out = context->out;
    const ASTFunctionDef *function = &function_node->data.function_def;

    context->current_function = function_node;
    context->function_label = create_function_label(function);
    cg_scope_push(context);
    bind_parameters(context, function);
    cg_scope_push(context);
    gen_function_body(context, function->body);
    cg_scope_pop(context);

    fprintf(out, "\nLABEL %s\n", context->function_label);
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@%%retval\n");
    fprintf(out, "MOVE LF@%%retval nil@nil\n");

    for (size_t idx = 0; idx < context->defvars.count; idx++) {
        fprintf(out, "DEFVAR %s\n", context->defvars.names[idx]);
    }

    if (context->body.data != NULL) {
        fputs(context->body.data, out);
    }

    fprintf(out, "LABEL %s$end\n", context->function_label);
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");

    cg_buffer_clear(&context->body);
    cg_defvars_clear(&context->defvars);
    cg_scope_pop(context);
    free(context->function_label);
    context->function_label = NULL;
    context->current_function = NULL;
}
