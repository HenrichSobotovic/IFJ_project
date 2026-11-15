/**
 * @author ondrej pomietlo xpomieo00
 * @file codegen_expr.c
 * @brief implementation of code generation for expressions.
 * @date 15-11-2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen_internal.h"
#include "error.h"

static char *alloc_string(const char *str) {
    if (str == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }
    size_t len = strlen(str) + 1;
    char *copy = malloc(len);
    if (copy == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }
    memcpy(copy, str, len);
    return copy;
}

static char *format_string_literal(const char *str) {
    if (str == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }
    size_t len = strlen(str);
    char *formatted = malloc(7 + len * 4 + 1);  // worst case string@+/xyz*len+\0
    if (formatted == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    memcpy(formatted, "string@", 7);
    size_t pos = 7;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)str[i];
        if (c <= 32 || c == '#' || c == '\\') {
            pos += snprintf(formatted + pos, 5, "\\%03u", (unsigned)c);  // rewrite using ascii
        } else {
            formatted[pos++] = c;
        }
    }
    formatted[pos] = '\0';
    return formatted;
}

static char *gen_short_circuit(CodeGenContext *context, TokenType op, ASTNode *left_node,
                               ASTNode *right_node) {
    const char *skip_val =
        (op == TOKEN_AND) ? "bool@false" : "bool@true";  // if op is and and the left side is false
                                                         // automatically turn false similar for or
    size_t id = cg_next_label(context);
    char *dst = cg_new_temp(context);

    char *left = gen_expression(context, left_node);
    cg_printf(context, "MOVE %s %s\n", dst, skip_val);
    cg_printf(context, "JUMPIFEQ $sc_end_%zu %s %s\n", id, left, skip_val);
    free(left);

    char *right = gen_expression(context, right_node);
    cg_printf(context, "MOVE %s %s\n", dst, right);
    free(right);

    cg_printf(context, "LABEL $sc_end_%zu\n", id);
    return dst;
}

static char *promote_if_needed(CodeGenContext *context, char *val, DataType actual,
                               DataType expected) {
    if (actual == INT && expected == DOUBLE) {
        char *tmp = cg_new_temp(context);
        cg_printf(context, "INT2FLOAT %s %s\n", tmp, val);
        free(val);
        return tmp;
    }
    return val;
}

// integer division in ifjcode26 truncates towards minus infinity, so handle negative numbers
static void gen_int_div(CodeGenContext *context, const char *dst, const char *left,
                        const char *right) {
    size_t id = cg_next_label(context);
    char *neg_l = cg_new_temp(context);
    char *neg_r = cg_new_temp(context);
    char *abs_l = cg_new_temp(context);
    char *abs_r = cg_new_temp(context);

    // abs(left)
    cg_printf(context, "LT %s %s int@0\n", neg_l, left);
    cg_printf(context, "MOVE %s %s\n", abs_l, left);
    cg_printf(context, "JUMPIFNEQ $div_l_pos_%zu %s bool@true\n", id, neg_l);
    cg_printf(context, "SUB %s int@0 %s\n", abs_l, left);
    cg_printf(context, "LABEL $div_l_pos_%zu\n", id);

    // abs(right)
    cg_printf(context, "LT %s %s int@0\n", neg_r, right);
    cg_printf(context, "MOVE %s %s\n", abs_r, right);
    cg_printf(context, "JUMPIFNEQ $div_r_pos_%zu %s bool@true\n", id, neg_r);
    cg_printf(context, "SUB %s int@0 %s\n", abs_r, right);
    cg_printf(context, "LABEL $div_r_pos_%zu\n", id);

    cg_printf(context, "IDIV %s %s %s\n", dst, abs_l, abs_r);

    // switch sign if neq
    cg_printf(context, "JUMPIFEQ $div_end_%zu %s %s\n", id, neg_l, neg_r);
    cg_printf(context, "SUB %s int@0 %s\n", dst, dst);
    cg_printf(context, "LABEL $div_end_%zu\n", id);

    free(neg_l);
    free(neg_r);
    free(abs_l);
    free(abs_r);
}

static void emit_to_str(CodeGenContext *context, const char *dst, const char *val) {
    cg_printf(context, "CREATEFRAME\n");
    cg_printf(context, "DEFVAR TF@%%arg0\n");
    cg_printf(context, "MOVE TF@%%arg0 %s\n", val);
    cg_printf(context, "CALL $builtin_toStr\n");
    cg_printf(context, "MOVE %s TF@%%retval\n", dst);
}

static char **eval_call_args(CodeGenContext *context, ASTNode *arg_lists, const SymbolData *sym,
                             size_t *out_count) {
    size_t param_count = sym->details.function.parameter_count;
    *out_count = param_count;
    if (param_count == 0) {
        return NULL;
    }

    char **arg_vals = malloc(sizeof(char *) * param_count);
    if (arg_vals == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    size_t idx = 0;
    ASTNode *list = arg_lists;
    while (list != NULL) {
        ASTNode *arg = list->data.arg_list.arguments;
        while (arg != NULL) {
            DataType expected = sym->details.function.parameter_types[idx];
            char *val = gen_expression(context, arg);
            arg_vals[idx++] = promote_if_needed(context, val, arg->value_type, expected);
            arg = arg->next;
        }
        list = list->next;
    }
    return arg_vals;
}

static void emit_tf_args(CodeGenContext *context, char **arg_vals, size_t count) {
    for (size_t i = 0; i < count; i++) {
        cg_printf(context, "DEFVAR TF@%%arg%zu\n", i);
        cg_printf(context, "MOVE TF@%%arg%zu %s\n", i, arg_vals[i]);
        free(arg_vals[i]);
    }
    free(arg_vals);
}

static void gen_branch_to_dst(CodeGenContext *context, ASTNode *branch, const char *dst,
                              DataType target_type) {
    cg_scope_push(context);

    // run earlier statements, last node is result
    ASTNode *result_node = branch;
    if (branch->type == AST_BLOCK) {
        ASTNode *stmt = branch->data.block.statements;
        while (stmt != NULL && stmt->next != NULL) {
            gen_statement(context, stmt);
            stmt = stmt->next;
        }
        result_node = stmt;
    }

    char *val = gen_expression(context, result_node);
    if (target_type == DOUBLE && result_node->value_type == INT) {
        cg_printf(context, "INT2FLOAT %s %s\n", dst, val);
    } else {
        cg_printf(context, "MOVE %s %s\n", dst, val);
    }
    free(val);

    cg_scope_pop(context);
}

char *gen_expression(CodeGenContext *context, ASTNode *expression_node) {
    char buff[CG_OPERAND_BUFFER_SIZE];
    if (expression_node == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }
    switch (expression_node->type) {
        case AST_LITERAL_INT: {
            snprintf(buff, sizeof(buff), "int@%d", expression_node->data.int_val);
            return alloc_string(buff);
        }
        case AST_LITERAL_DOUBLE: {
            snprintf(buff, sizeof(buff), "float@%a", expression_node->data.double_val);
            return alloc_string(buff);
        }
        case AST_LITERAL_STRING: {
            return format_string_literal(expression_node->data.string_val);
        }
        case AST_LITERAL_BOOLEAN: {
            return alloc_string(expression_node->data.boolean_val ? "bool@true" : "bool@false");
        }
        case AST_LITERAL_UNIT: {
            return alloc_string("nil@nil");
        }
        case AST_IDENTIFIER: {
            const char *name = expression_node->data.identifier.name;
            const CodeGenBinding *bind = cg_lookup_var(context, name);
            if (bind != NULL) {
                return alloc_string(bind->frame_name);
            }
            // parameterless function call
            char *dst = cg_new_temp(context);
            cg_printf(context, "CREATEFRAME\n");
            cg_printf(context, "CALL $fn_%s\n", name);
            cg_printf(context, "MOVE %s TF@%%retval\n", dst);
            return dst;
        }
        case AST_UNARY_OP: {
            TokenType op = expression_node->data.unary_op.op;
            char *operand = gen_expression(context, expression_node->data.unary_op.operand);
            if (op == TOKEN_PLUS) {
                return operand;
            } else if (op == TOKEN_MINUS) {
                DataType type = expression_node->data.unary_op.operand->value_type;
                char *dst = cg_new_temp(context);
                if (type == INT) {
                    cg_printf(context, "SUB %s int@0 %s\n", dst, operand);
                }
                if (type == DOUBLE) {
                    cg_printf(context, "SUB %s float@0x0p+0 %s\n", dst, operand);
                }
                free(operand);
                return dst;
            } else if (op == TOKEN_NOT) {
                DataType type = expression_node->data.unary_op.operand->value_type;
                char *dst = cg_new_temp(context);
                if (type == BOOLEAN) {
                    cg_printf(context, "NOT %s %s\n", dst, operand);
                }
                free(operand);
                return dst;
            } else {
                print_error(ERR_INTERNAL);
                return NULL;
            }
        }
        case AST_BINARY_OP: {
            if (expression_node->data.binary_op.op == TOKEN_AND ||
                expression_node->data.binary_op.op ==
                    TOKEN_OR) {  // short-circuit evaluation for logical and and or
                return gen_short_circuit(context, expression_node->data.binary_op.op,
                                         expression_node->data.binary_op.left,
                                         expression_node->data.binary_op.right);
            }
            char *left = gen_expression(context, expression_node->data.binary_op.left);
            char *right = gen_expression(context, expression_node->data.binary_op.right);
            DataType lt = expression_node->data.binary_op.left->value_type;
            DataType rt = expression_node->data.binary_op.right->value_type;
            char *dst = cg_new_temp(context);

            if (expression_node->data.binary_op.op == TOKEN_PLUS && lt == STRING) {
                cg_printf(context, "CONCAT %s %s %s\n", dst, left, right);
                free(left);
                free(right);
                return dst;
            }
            bool is_double = (lt == DOUBLE || rt == DOUBLE);
            if (is_double) {
                left = promote_if_needed(context, left, lt, DOUBLE);
                right = promote_if_needed(context, right, rt, DOUBLE);
            }
            switch (expression_node->data.binary_op.op) {
                case TOKEN_PLUS:
                    cg_printf(context, "ADD %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_MINUS:
                    cg_printf(context, "SUB %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_MUL:
                    cg_printf(context, "MUL %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_DIV:
                    if (is_double) {
                        cg_printf(context, "DIV %s %s %s\n", dst, left, right);
                    } else {
                        gen_int_div(context, dst, left, right);
                    }
                    break;
                case TOKEN_LT:
                    cg_printf(context, "LT %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_GT:
                    cg_printf(context, "GT %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_EQ:
                    cg_printf(context, "EQ %s %s %s\n", dst, left, right);
                    break;
                case TOKEN_NEQ:
                case TOKEN_LTE:
                case TOKEN_GTE: {  // these are not directly supported by ifjcode26, so we need to
                                   // invert the logic
                    const char *base_op;
                    if (expression_node->data.binary_op.op == TOKEN_NEQ) {
                        base_op = "EQ";
                    } else if (expression_node->data.binary_op.op == TOKEN_LTE) {
                        base_op = "GT";
                    } else {
                        base_op = "LT";
                    }
                    char *cmp = cg_new_temp(context);
                    cg_printf(context, "%s %s %s %s\n", base_op, cmp, left, right);
                    cg_printf(context, "NOT %s %s\n", dst, cmp);
                    free(cmp);
                    break;
                }
                default:
                    print_error(ERR_INTERNAL);
                    break;
            }
            free(left);
            free(right);
            return dst;
        }
        case AST_FUNC_CALL: {
            const char *name = expression_node->data.func_call.name;
            ASTNode *arg_lists = expression_node->data.func_call.arg_lists;
            char *dst = cg_new_temp(context);

            if (cg_try_emit_builtin(context, name, arg_lists, dst)) {
                return dst;
            }

            SymbolData *sym = symtable_find_symbol(context->scope_stack, name);
            if (sym == NULL || sym->symbol_type != FUNCTION) {
                free(dst);
                print_error(ERR_INTERNAL);
                return NULL;
            }
            // extension handling nested calls and paramlists
            size_t param_count = sym->details.function.parameter_count;
            char **arg_vals = eval_call_args(context, arg_lists, sym, &param_count);
            cg_printf(context, "CREATEFRAME\n");
            emit_tf_args(context, arg_vals, param_count);

            cg_printf(context, "CALL $fn_%s\n", name);
            cg_printf(context, "MOVE %s TF@%%retval\n", dst);
            return dst;
        }
        case AST_INTERPOLATED_STRING: {
            char *acc = cg_new_temp(context);
            cg_printf(context, "MOVE %s string@\n", acc);

            ASTNode *part = expression_node->data.interpolated_string.parts;
            while (part != NULL) {
                char *val = gen_expression(context, part);

                if (part->value_type != STRING) {
                    char *str_val = cg_new_temp(context);
                    emit_to_str(context, str_val, val);
                    free(val);
                    val = str_val;
                }

                cg_printf(context, "CONCAT %s %s %s\n", acc, acc, val);
                free(val);
                part = part->next;
            }
            return acc;
        }
        case AST_MEMBER_ACCESS: {
            ASTNode *obj = expression_node->data.member_access.object;
            const char *member = expression_node->data.member_access.member_name;
            ASTNode *arg_lists = expression_node->data.member_access.arg_lists;

            char *recv = gen_expression(context, obj);
            DataType recv_type = obj->value_type;
            char *dst = cg_new_temp(context);
            if (arg_lists == NULL) {
                if (strcmp(member, "toString") == 0) {
                    emit_to_str(context, dst, recv);
                    free(recv);
                    return dst;
                }
                if ((strcmp(member, "toInt") == 0) && recv_type == DOUBLE) {
                    cg_printf(context, "FLOAT2INT %s %s\n", dst, recv);
                    free(recv);
                    return dst;
                }
                if ((strcmp(member, "length") == 0) && recv_type == STRING) {
                    cg_printf(context, "STRLEN %s %s\n", dst, recv);
                    free(recv);
                    return dst;
                }
                if ((strcmp(member, "floor") == 0) && recv_type == DOUBLE) {
                    size_t id = cg_next_label(context);
                    char *ti = cg_new_temp(context);
                    char *gt = cg_new_temp(context);
                    // round toward zero
                    cg_printf(context, "FLOAT2INT %s %s\n", ti, recv);
                    cg_printf(context, "INT2FLOAT %s %s\n", dst, ti);
                    cg_printf(context, "GT %s %s %s\n", gt, dst, recv);
                    cg_printf(context, "JUMPIFNEQ $floor_done_%zu %s bool@true\n", id, gt);
                    cg_printf(context, "SUB %s %s float@0x1p+0\n", dst, dst);
                    cg_printf(context, "LABEL $floor_done_%zu\n", id);
                    free(ti);
                    free(gt);
                    free(recv);
                    return dst;
                }
            }
            // user extension method x.y() or x.y(args)
            SymbolData *sym = symtable_find_ext_method(context->scope_stack, recv_type, member);
            if (sym == NULL || sym->symbol_type != FUNCTION) {
                free(recv);
                free(dst);
                print_error(ERR_INTERNAL);
                return NULL;
            }

            size_t param_count = 0;
            char **arg_vals = eval_call_args(context, arg_lists, sym, &param_count);

            cg_printf(context, "CREATEFRAME\n");
            cg_printf(context, "DEFVAR TF@%%receiver\n");
            cg_printf(context, "MOVE TF@%%receiver %s\n", recv);
            free(recv);

            emit_tf_args(context, arg_vals, param_count);

            cg_printf(context, "CALL $ext_%s$%s\n", datatype_name(recv_type), member);
            cg_printf(context, "MOVE %s TF@%%retval\n", dst);
            return dst;
        }
        case AST_IF_STATEMENT: {
            const ASTIfStatement *if_stmt = &expression_node->data.if_statement;
            size_t id = cg_next_label(context);
            char *dst = cg_new_temp(context);

            char *cond = gen_expression(context, if_stmt->condition);
            cg_printf(context, "JUMPIFEQ $if_else_%zu %s bool@false\n", id, cond);
            free(cond);

            gen_branch_to_dst(context, if_stmt->then_block, dst, expression_node->value_type);
            cg_printf(context, "JUMP $if_end_%zu\n", id);
            cg_printf(context, "LABEL $if_else_%zu\n", id);

            gen_branch_to_dst(context, if_stmt->else_block, dst, expression_node->value_type);
            cg_printf(context, "LABEL $if_end_%zu\n", id);
            return dst;
        }

        default:
            print_error(ERR_INTERNAL);
            return NULL;
    }
}
