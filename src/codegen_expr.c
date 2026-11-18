/**
 * @file codegen_expr.c
 * @brief implementation of code generation for expressions.
 * @author Ondrej Pomietlo (xpomieo00)
 * @date 15.11.2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen_internal.h"
#include "error.h"

/**
 * @brief copies the string into newly allocated memory.
 * @return allocated copy of the string.
 */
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

/**
 * @brief converts the string value to an IFJcode26 constant string@.
 * Characters with code 0-32, '#' and '\' are written as the escape sequence \xyz.
 * @return allocated constant operand.
 */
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

/**
 * @brief generates && and || with short-circuit evaluation.
 * @return allocated temporary with the boolean result.
 */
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

/**
 * @brief converts an Int operand to Double with INT2FLOAT if Double is expected.
 * @return allocated operand, a new temporary or the original operand.
 */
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

/**
 * @brief generates one branch of an if used as a value and stores its result into dst.
 * The branch has its own scope, all statements except the last one are generated normally.
 */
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
    if (result_node->type == AST_IF_STATEMENT) {
        cg_gen_if_to_dst(context, result_node, dst, target_type);
    } else if (cg_is_value_node(result_node)) {
        char *val = gen_expression(context, result_node);
        if (target_type == DOUBLE && result_node->value_type == INT) {
            cg_printf(context, "INT2FLOAT %s %s\n", dst, val);
        } else {
            cg_printf(context, "MOVE %s %s\n", dst, val);
        }
        free(val);
    } else {
        gen_statement(context, result_node);
        if (result_node->type != AST_RETURN) {
            cg_printf(context, "MOVE %s nil@nil\n", dst);
        }
    }
    cg_scope_pop(context);
}

void cg_gen_if_to_dst(CodeGenContext *context, ASTNode *if_node, const char *dst,
                      DataType target_type) {
    const ASTIfStatement *if_stmt = &if_node->data.if_statement;
    size_t id = cg_next_label(context);
    char *cond = gen_expression(context, if_stmt->condition);

    cg_printf(context, "JUMPIFEQ $if_else_%zu %s bool@false\n", id, cond);
    free(cond);
    gen_branch_to_dst(context, if_stmt->then_block, dst, target_type);
    cg_printf(context, "JUMP $if_end_%zu\n", id);
    cg_printf(context, "LABEL $if_else_%zu\n", id);

    if (if_stmt->else_block != NULL) {
        gen_branch_to_dst(context, if_stmt->else_block, dst, target_type);
    } else {
        cg_printf(context, "MOVE %s nil@nil\n", dst);
    }
    cg_printf(context, "LABEL $if_end_%zu\n", id);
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
        case AST_FUNC_CALL:
        case AST_MEMBER_ACCESS: {
            return cg_gen_call(context, expression_node);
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
                // MUL by -1.0 keeps the sign of zero
                if (type == DOUBLE) {
                    cg_printf(context, "MUL %s %s float@-0x1p+0\n", dst, operand);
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
            char *left = cg_snapshot_var(
                context, gen_expression(context, expression_node->data.binary_op.left));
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
                    cg_printf(context, "%s %s %s %s\n", is_double ? "DIV" : "IDIV", dst, left,
                              right);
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
        case AST_INTERPOLATED_STRING: {
            char *acc = cg_new_temp(context);
            cg_printf(context, "MOVE %s string@\n", acc);

            ASTNode *part = expression_node->data.interpolated_string.parts;
            while (part != NULL) {
                char *val = (part->value_type == STRING) ? gen_expression(context, part)
                                                         : cg_gen_to_str(context, part);

                cg_printf(context, "CONCAT %s %s %s\n", acc, acc, val);
                free(val);
                part = part->next;
            }
            return acc;
        }
        case AST_IF_STATEMENT: {
            char *dst = cg_new_temp(context);
            cg_gen_if_to_dst(context, expression_node, dst, expression_node->value_type);
            return dst;
        }

        default:
            print_error(ERR_INTERNAL);
            return NULL;
    }
}
