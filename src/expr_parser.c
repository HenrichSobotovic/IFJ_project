/**
 * @author ondrej pomietlo
 * @file expr_parser.c
 * @brief implementation of the expression parser.
 * @date 07-10-2026
 */
#include "expr_parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expr_stack.h"
#include "expr_table.h"
#include "lexer.h"
#include "parser.h"

static bool is_unary_operator(TokenType type) {
    switch (type) {
        case TOKEN_MINUS:
            return true;
        case TOKEN_NOT:
            return true;
        case TOKEN_PLUS:
            return true;
        default:
            return false;
    }
}

static bool is_binary_operator(TokenType type) {
    if (type == TOKEN_PLUS || type == TOKEN_MINUS || type == TOKEN_MUL || type == TOKEN_DIV ||
        type == TOKEN_LT || type == TOKEN_GT || type == TOKEN_LTE || type == TOKEN_GTE ||
        type == TOKEN_EQ || type == TOKEN_NEQ || type == TOKEN_AND || type == TOKEN_OR) {
        return true;
    }
    return false;
}
static bool cleanup_handle(ExprStackItem *handle, int handle_size) {
    for (int i = 0; i <= (handle_size - 1); i++) {
        if (handle[i].type == EXPR_STACK_NONTERM && handle[i].ast_node != NULL) {
            free_ast(handle[i].ast_node);
        } else if (handle[i].type == EXPR_STACK_TERM) {
            free_token(&handle[i].token);
        }
    }
    return false;
}
/**
 * @brief
 */
static bool reduce_handle(ExprStack *stack) {
    ExprStackItem handle[3];
    int handle_size = 0;

    ExprStackItem *top = expr_stack_top(stack);
    while (top != NULL && top->type != EXPR_STACK_SHIFT && handle_size < 3) {
        handle[handle_size++] = *top;
        expr_stack_pop(stack);
        top = expr_stack_top(stack);
    }
    if (top == NULL || top->type != EXPR_STACK_SHIFT) {
        return cleanup_handle(handle, handle_size);
    }

    expr_stack_pop(stack);
    ASTNode *new_node = NULL;

    if (handle_size == 1) {
        if (handle[0].type == EXPR_STACK_TERM) {
            Token *token = &handle[0].token;
            switch (token->type) {
                case TOKEN_INT_LITERAL:
                    new_node = create_int_literal_node(token->attribute.int_value);
                    break;
                case TOKEN_DOUBLE_LITERAL:
                    new_node = create_double_literal_node(token->attribute.double_value);
                    break;
                case TOKEN_STRING_LITERAL:
                    new_node = create_string_literal_node(token->attribute.string_value);
                    break;
                case TOKEN_BOOL_LITERAL:
                    new_node = create_boolean_literal_node(token->attribute.bool_value);
                    break;
                case TOKEN_IDENTIFIER:
                    new_node = create_identifier_node(token->attribute.string_value);
                    break;
                default:
                    break;
            }
            if (new_node != NULL) {
                free_token(&handle[0].token);
            }
        }
    } else if (handle_size == 2) {
        if (handle[1].type == EXPR_STACK_TERM && handle[0].type == EXPR_STACK_NONTERM &&
            is_unary_operator(handle[1].token.type) && handle[0].ast_node != NULL) {
            new_node = create_unary_op_node(handle[1].token.type, handle[0].ast_node);
            free_token(&handle[1].token);
        }
    } else if (handle_size == 3) {
        if (handle[2].type == EXPR_STACK_TERM && handle[2].token.type == TOKEN_LPAREN &&
            handle[1].type == EXPR_STACK_NONTERM && handle[1].ast_node != NULL &&
            handle[0].type == EXPR_STACK_TERM && handle[0].token.type == TOKEN_RPAREN) {
            new_node = handle[1].ast_node;
            free_token(&handle[2].token);
            free_token(&handle[0].token);
        } else if (handle[2].type == EXPR_STACK_NONTERM && handle[2].ast_node != NULL &&
                   handle[1].type == EXPR_STACK_TERM && is_binary_operator(handle[1].token.type) &&
                   handle[0].type == EXPR_STACK_NONTERM && handle[0].ast_node != NULL) {
            new_node =
                create_binary_op_node(handle[1].token.type, handle[2].ast_node, handle[0].ast_node);
            free_token(&handle[1].token);
        }
    }
    if (new_node == NULL) {
        return cleanup_handle(handle, handle_size);
    }
    ExprStackItem new_item = {.type = EXPR_STACK_NONTERM,
                              .token = {0},
                              .ast_node = new_node,
                              .prec_symbol_group = PREC_I};
    if (!expr_stack_push(stack, new_item)) {
        expr_stack_free(stack);
        return false;
    }
    return true;
}
ASTNode *parse_expression_ast(Token *current_token) {
    ExprStack stack;
    int paren_depth = 0;
    expr_stack_init(&stack);

    ExprStackItem dollar_item = {
        .type = EXPR_STACK_TERM, .token = {0}, .ast_node = NULL, .prec_symbol_group = PREC_DOLLAR};
    if (!expr_stack_push(&stack, dollar_item)) {
        expr_stack_free(&stack);
        return NULL;
    }
    TokenType prev_token_type = TOKEN_UNKNOWN;
    bool expr_done = false;

    while (!expr_done) {
        ExprStackItem *top_term_item = expr_stack_find_top_term(&stack);
        if (!top_term_item) {
            expr_stack_free(&stack);
            return NULL;
        }
        bool is_unary = (prev_token_type == TOKEN_UNKNOWN || prev_token_type == TOKEN_LPAREN ||
                         prev_token_type == TOKEN_PLUS || prev_token_type == TOKEN_MINUS ||
                         prev_token_type == TOKEN_MUL || prev_token_type == TOKEN_DIV ||
                         prev_token_type == TOKEN_EQ || prev_token_type == TOKEN_NEQ ||
                         prev_token_type == TOKEN_LT || prev_token_type == TOKEN_GT ||
                         prev_token_type == TOKEN_LTE || prev_token_type == TOKEN_GTE ||
                         prev_token_type == TOKEN_AND || prev_token_type == TOKEN_OR ||
                         prev_token_type == TOKEN_NOT);

        PrecSymbolGroup input_prec;
        bool is_for_keyword = current_token->type == TOKEN_IDENTIFIER &&
                              current_token->attribute.string_value != NULL &&
                              (!strcmp(current_token->attribute.string_value, "to") ||
                               !strcmp(current_token->attribute.string_value, "until") ||
                               !strcmp(current_token->attribute.string_value, "by"));
        if (paren_depth == 0 && !is_unary && is_for_keyword) {
            input_prec = PREC_DOLLAR;
        } else if (current_token->type == TOKEN_RPAREN && paren_depth == 0) {
            input_prec = PREC_DOLLAR;
        } else {
            input_prec = get_prec_symbol_group(current_token->type, is_unary);
        }
        char action = get_prec_table_symbol(top_term_item->prec_symbol_group, input_prec);

        switch (action) {
            case '<': {
                if (!expr_stack_insert_shift_after_top_term(&stack)) {
                    expr_stack_free(&stack);
                    return NULL;
                }
                ExprStackItem item = {.type = EXPR_STACK_TERM,
                                      .prec_symbol_group = input_prec,
                                      .token = *current_token,
                                      .ast_node = NULL};
                if (!expr_stack_push(&stack, item)) {
                    expr_stack_free(&stack);
                    return NULL;
                }
                if (current_token->type == TOKEN_LPAREN) {
                    paren_depth++;
                }
                prev_token_type = current_token->type;
                *current_token = get_next_token();
                break;
            }
            case '=': {
                ExprStackItem item = {.type = EXPR_STACK_TERM,
                                      .prec_symbol_group = input_prec,
                                      .token = *current_token,
                                      .ast_node = NULL};
                if (!expr_stack_push(&stack, item)) {
                    expr_stack_free(&stack);
                    return NULL;
                }
                if (current_token->type == TOKEN_RPAREN) {
                    paren_depth--;
                }
                prev_token_type = current_token->type;
                *current_token = get_next_token();
                break;
            }
            case '>': {  // REDUCE
                if (!reduce_handle(&stack)) {
                    expr_stack_free(&stack);
                    return NULL;
                }
                break;
            }
            case 'O': {  // ACCEPT
                expr_done = true;
                break;
            }
            case 'E':
            default:
                expr_stack_free(&stack);
                return NULL;
        }
    }
    ExprStackItem *root_item = expr_stack_top(&stack);
    ASTNode *root_ast =
        (root_item && root_item->type == EXPR_STACK_NONTERM) ? root_item->ast_node : NULL;
    if (root_ast) {
        root_item->ast_node = NULL;
    }
    expr_stack_free(&stack);
    return root_ast;
}
