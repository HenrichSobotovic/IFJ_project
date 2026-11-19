/**
 * @file expr_parser.c
 * @author Ondrej Pomietlo (xpomieo00)
 * @brief implementation of the expression parser.
 * @date 07-10-2026
 */
#include "expr_parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "expr_stack.h"
#include "expr_table.h"
#include "lexer.h"
#include "parser.h"

/**
 * @brief Linked list node for tracking resources that must be freed on exit().
 */
typedef struct ExprCleanup {
    void *ptr;
    void (*fn)(void *);
    struct ExprCleanup *next;
} ExprCleanup;

static ExprCleanup *g_expr_cleanup = NULL;
static bool g_expr_atexit_registered = false;

/**
 * @brief atexit handler that frees all active expression parser resources.
 */
static void expr_cleanup_all(void) {
    while (g_expr_cleanup != NULL) {
        ExprCleanup *entry = g_expr_cleanup;
        g_expr_cleanup = entry->next;
        entry->fn(entry->ptr);
        free(entry);
    }
}

/**
 * @brief Registers a resource to be freed if exit() is called during expression parsing.
 * @param ptr Pointer to the resource.
 * @param fn Cleanup function to call with ptr.
 */
static void expr_track(void *ptr, void (*fn)(void *)) {
    if (ptr == NULL) {
        return;
    }
    if (!g_expr_atexit_registered) {
        if (atexit(expr_cleanup_all) == 0) {
            g_expr_atexit_registered = true;
        }
    }
    ExprCleanup *entry = malloc(sizeof(ExprCleanup));
    if (entry == NULL) {
        fn(ptr);
        print_error(ERR_INTERNAL);
    }
    entry->ptr = ptr;
    entry->fn = fn;
    entry->next = g_expr_cleanup;
    g_expr_cleanup = entry;
}

/**
 * @brief Unregisters a resource once ownership transfers or it is explicitly freed.
 * @param ptr Pointer to the resource.
 */
static void expr_untrack(const void *ptr) {
    ExprCleanup **curr = &g_expr_cleanup;
    while (*curr != NULL) {
        if ((*curr)->ptr == ptr) {
            ExprCleanup *entry = *curr;
            *curr = entry->next;
            free(entry);
            return;
        }
        curr = &(*curr)->next;
    }
}

/**
 * @brief Wrapper for free_ast with void* signature.
 */
static void expr_release_ast(void *ptr) {
    free_ast((ASTNode *)ptr);
}

/**
 * @brief Wrapper for expr_stack_free with void* signature.
 */
static void expr_release_stack(void *ptr) {
    expr_stack_free((ExprStack *)ptr);
}

/**
 * @brief Frees the expression stack and terminates with ERR_INTERNAL (99).
 * @param stack Pointer to the expression stack to clean up.
 */
static void expr_internal_error(ExprStack *stack) {
    expr_untrack(stack);
    expr_stack_free(stack);
    print_error(ERR_INTERNAL);
}

/**
 * @brief duplicates a string by allocating memory and copying the content.
 * @param str the string to duplicate.
 * @return a pointer to the duplicated string, or NULL if allocation fails.
 */
static char *duplicate_string(const char *str) {
    if (str == NULL) {
        return NULL;
    }
    size_t len = strlen(str);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }
    memcpy(copy, str, len + 1);

    return copy;
}

/**
 * @brief checks if the token is a unary operator
 * @param type the token type
 * @return true if the token is a unary operator, false otherwise
 */
static bool is_unary_operator(TokenType type) {
    switch (type) {
        case TOKEN_MINUS:
        case TOKEN_NOT:
        case TOKEN_PLUS:
            return true;
        default:
            return false;
    }
}

/**
 * @brief checks if the token is a binary operator
 * @param type the token type
 * @return true if the token is a binary operator, false otherwise
 */
static bool is_binary_operator(TokenType type) {
    switch (type) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_MUL:
        case TOKEN_DIV:
        case TOKEN_LT:
        case TOKEN_GT:
        case TOKEN_LTE:
        case TOKEN_GTE:
        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_AND:
        case TOKEN_OR:
            return true;
        default:
            return false;
    }
}

/**
 * @brief checks if the token starts an operand
 * @param type the token type
 * @return true if the token is an atom start, false otherwise
 */
static bool is_atom_start(TokenType type) {
    switch (type) {
        case TOKEN_INT_LITERAL:
        case TOKEN_DOUBLE_LITERAL:
        case TOKEN_STRING_LITERAL:
        case TOKEN_BOOL_LITERAL:
        case TOKEN_IDENTIFIER:
        case TOKEN_STR_INTERP_QUOTE:
        case TOKEN_KW_IF:
            return true;
        default:
            return false;
    }
}

/**
 * @brief parses argument lists as (list1)(list2)
 * @param current_token the current token
 * @return the root of the AST of the argument lists
 */
static ASTNode *parse_argument_lists(Token *current_token) {
    ASTNode *first_list = NULL;
    ASTNode *last_list = NULL;

    while (current_token->type == TOKEN_LPAREN) {
        free_token(current_token);
        *current_token = get_next_token();

        ASTNode *first_arg = NULL;
        ASTNode *last_arg = NULL;

        if (current_token->type != TOKEN_RPAREN) {
            while (true) {
                ASTNode *arg = parse_expression_ast(current_token);
                if (arg == NULL) {
                    if (first_arg != NULL) {
                        expr_untrack(first_arg);
                        free_ast(first_arg);
                    }
                    if (first_list != NULL) {
                        expr_untrack(first_list);
                        free_ast(first_list);
                    }
                    return NULL;
                }
                arg->next = NULL;
                if (first_arg == NULL) {
                    first_arg = arg;
                    last_arg = arg;
                    expr_track(first_arg, expr_release_ast);
                } else {
                    last_arg->next = arg;
                    last_arg = arg;
                }

                if (current_token->type == TOKEN_COMMA) {
                    int comma_line = current_token->line;
                    free_token(current_token);
                    *current_token = get_next_token();
                    if (current_token->type == TOKEN_RPAREN) {
                        if (current_token->line <= comma_line) {
                            if (first_arg != NULL) {
                                expr_untrack(first_arg);
                                free_ast(first_arg);
                            }
                            if (first_list != NULL) {
                                expr_untrack(first_list);
                                free_ast(first_list);
                            }
                            return NULL;
                        }
                        break;
                    }
                } else if (current_token->type == TOKEN_RPAREN) {
                    break;
                } else {
                    if (first_arg != NULL) {
                        expr_untrack(first_arg);
                        free_ast(first_arg);
                    }
                    if (first_list != NULL) {
                        expr_untrack(first_list);
                        free_ast(first_list);
                    }
                    return NULL;
                }
            }
        }

        if (current_token->type != TOKEN_RPAREN) {
            if (first_arg != NULL) {
                expr_untrack(first_arg);
                free_ast(first_arg);
            }
            if (first_list != NULL) {
                expr_untrack(first_list);
                free_ast(first_list);
            }
            return NULL;
        }
        free_token(current_token);
        *current_token = get_next_token();

        if (first_arg != NULL) {
            expr_untrack(first_arg);
        }
        ASTNode *list_node = create_arg_list_node(first_arg);
        if (list_node == NULL) {
            if (first_arg != NULL) {
                free_ast(first_arg);
            }
            if (first_list != NULL) {
                expr_untrack(first_list);
                free_ast(first_list);
            }
            return NULL;
        }
        list_node->next = NULL;

        if (first_list == NULL) {
            first_list = list_node;
            last_list = list_node;
            expr_track(first_list, expr_release_ast);
        } else {
            last_list->next = list_node;
            last_list = list_node;
        }
    }
    if (first_list != NULL) {
        expr_untrack(first_list);
    }
    return first_list;
}

/**
 * @brief parses postfix chain needed for method calls handles A.b, (A.b).c and method calls
 * @param base the base of the postfix chain
 * @param current_token the current token
 * @return the root of the AST of the postfix chain
 */
static ASTNode *parse_postfix_chain(ASTNode *base, Token *current_token) {
    if (base == NULL) {
        return NULL;
    }
    expr_track(base, expr_release_ast);
    while (current_token->type == TOKEN_DOT || current_token->type == TOKEN_LPAREN) {
        if (current_token->type == TOKEN_DOT) {
            free_token(current_token);
            *current_token = get_next_token();
            if (current_token->type != TOKEN_IDENTIFIER) {
                expr_untrack(base);
                free_ast(base);
                return NULL;
            }
            char *member_name = duplicate_string(current_token->attribute.string_value);
            expr_track(member_name, free);
            free_token(current_token);
            *current_token = get_next_token();

            ASTNode *arg_lists = NULL;
            if (current_token->type == TOKEN_LPAREN) {
                arg_lists = parse_argument_lists(current_token);
                if (arg_lists == NULL) {
                    expr_untrack(member_name);
                    free(member_name);
                    expr_untrack(base);
                    free_ast(base);
                    return NULL;
                }
            }
            expr_untrack(base);
            base = create_member_access_node(base, member_name, arg_lists);
            expr_untrack(member_name);
            free(member_name);
            if (base == NULL) {
                return NULL;
            }
            expr_track(base, expr_release_ast);
        } else if (current_token->type == TOKEN_LPAREN) {
            ASTNode *arg_lists = parse_argument_lists(current_token);
            if (arg_lists == NULL) {
                expr_untrack(base);
                free_ast(base);
                return NULL;
            }
            if (base->type == AST_FUNC_CALL) {
                ASTNode *cur = base->data.func_call.arg_lists;
                if (cur == NULL) {
                    base->data.func_call.arg_lists = arg_lists;
                } else {
                    while (cur->next != NULL) {
                        cur = cur->next;
                    }
                    cur->next = arg_lists;
                }
            } else if (base->type == AST_MEMBER_ACCESS) {
                if (base->data.member_access.arg_lists == NULL) {
                    base->data.member_access.arg_lists = arg_lists;
                } else {
                    ASTNode *cur = base->data.member_access.arg_lists;
                    while (cur->next != NULL) {
                        cur = cur->next;
                    }
                    cur->next = arg_lists;
                }
            } else {
                free_ast(arg_lists);
                expr_untrack(base);
                free_ast(base);
                return NULL;
            }
        }
    }
    expr_untrack(base);
    return base;
}

/**
 * @brief parses interpolated string
 * @param current_token the current token
 * @return the root of the AST of the interpolated string
 */
static ASTNode *parse_interpolated_string(Token *current_token) {
    free_token(current_token);
    *current_token = get_next_token();

    ASTNode *first_part = NULL;
    ASTNode *last_part = NULL;

    while (current_token->type != TOKEN_STR_INTERP_QUOTE && current_token->type != TOKEN_EOF) {
        ASTNode *part = NULL;
        if (current_token->type == TOKEN_STRING_LITERAL) {
            part = create_string_literal_node(current_token->attribute.string_value);
            expr_track(part, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
        } else if (current_token->type == TOKEN_STR_INTERP_VAR) {
            free_token(current_token);
            *current_token = get_next_token();
            if (current_token->type != TOKEN_IDENTIFIER) {
                if (first_part != NULL) {
                    expr_untrack(first_part);
                    free_ast(first_part);
                }
                return NULL;
            }
            part = create_identifier_node(current_token->attribute.string_value);
            expr_track(part, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
        } else if (current_token->type == TOKEN_STR_INTERP_EXPR_START) {
            free_token(current_token);
            *current_token = get_next_token();
            part = parse_expression_ast(current_token);
            if (part == NULL) {
                if (first_part != NULL) {
                    expr_untrack(first_part);
                    free_ast(first_part);
                }
                return NULL;
            }
            if (current_token->type != TOKEN_STR_INTERP_EXPR_END) {
                free_ast(part);
                if (first_part != NULL) {
                    expr_untrack(first_part);
                    free_ast(first_part);
                }
                return NULL;
            }
            expr_track(part, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
        } else {
            if (first_part != NULL) {
                expr_untrack(first_part);
                free_ast(first_part);
            }
            return NULL;
        }

        if (part == NULL) {
            if (first_part != NULL) {
                expr_untrack(first_part);
                free_ast(first_part);
            }
            return NULL;
        }

        expr_untrack(part);
        part->next = NULL;
        if (first_part == NULL) {
            first_part = part;
            last_part = part;
            expr_track(first_part, expr_release_ast);
        } else {
            last_part->next = part;
            last_part = part;
        }
    }

    if (current_token->type != TOKEN_STR_INTERP_QUOTE) {
        if (first_part != NULL) {
            expr_untrack(first_part);
            free_ast(first_part);
        }
        return NULL;
    }

    free_token(current_token);
    *current_token = get_next_token();

    if (first_part != NULL) {
        expr_untrack(first_part);
    }
    return create_interpolated_string_node(first_part);
}

/**
 * @brief parses if expression
 * @param current_token the current token
 * @return the root of the AST of the if expression
 */
static ASTNode *parse_if_expression(Token *current_token) {
    free_token(current_token);
    *current_token = get_next_token();

    ASTNode *cond = parse_expression_ast(current_token);
    if (cond == NULL) {
        return NULL;
    }
    expr_track(cond, expr_release_ast);

    if (current_token->type != TOKEN_KW_THEN) {
        expr_untrack(cond);
        free_ast(cond);
        return NULL;
    }
    free_token(current_token);
    *current_token = get_next_token();

    bool indented_then = false;
    if (current_token->type == TOKEN_EOL) {
        free_token(current_token);
        *current_token = get_next_token();
        if (current_token->type != TOKEN_INDENT) {
            expr_untrack(cond);
            free_ast(cond);
            return NULL;
        }
        indented_then = true;
        free_token(current_token);
        *current_token = get_next_token();
    }

    ASTNode *then_branch = parse_expression_ast(current_token);
    if (then_branch == NULL) {
        expr_untrack(cond);
        free_ast(cond);
        return NULL;
    }
    expr_track(then_branch, expr_release_ast);

    if (indented_then) {
        while (current_token->type == TOKEN_EOL) {
            free_token(current_token);
            *current_token = get_next_token();
        }
        if (current_token->type != TOKEN_DEDENT) {
            expr_untrack(cond);
            free_ast(cond);
            expr_untrack(then_branch);
            free_ast(then_branch);
            return NULL;
        }
        free_token(current_token);
        *current_token = get_next_token();
    }

    if (current_token->type == TOKEN_EOL) {
        free_token(current_token);
        *current_token = get_next_token();
    }

    if (current_token->type != TOKEN_KW_ELSE) {
        expr_untrack(cond);
        free_ast(cond);
        expr_untrack(then_branch);
        free_ast(then_branch);
        return NULL;
    }
    free_token(current_token);
    *current_token = get_next_token();

    bool indented_else = false;
    if (current_token->type == TOKEN_EOL) {
        free_token(current_token);
        *current_token = get_next_token();
        if (current_token->type != TOKEN_INDENT) {
            expr_untrack(cond);
            free_ast(cond);
            expr_untrack(then_branch);
            free_ast(then_branch);
            return NULL;
        }
        indented_else = true;
        free_token(current_token);
        *current_token = get_next_token();
    }

    ASTNode *else_branch = parse_expression_ast(current_token);
    if (else_branch == NULL) {
        expr_untrack(cond);
        free_ast(cond);
        expr_untrack(then_branch);
        free_ast(then_branch);
        return NULL;
    }
    expr_track(else_branch, expr_release_ast);

    if (indented_else) {
        while (current_token->type == TOKEN_EOL) {
            free_token(current_token);
            *current_token = get_next_token();
        }
        if (current_token->type != TOKEN_DEDENT) {
            expr_untrack(cond);
            free_ast(cond);
            expr_untrack(then_branch);
            free_ast(then_branch);
            expr_untrack(else_branch);
            free_ast(else_branch);
            return NULL;
        }
        free_token(current_token);
        *current_token = get_next_token();
    }

    expr_untrack(else_branch);
    expr_untrack(then_branch);
    expr_untrack(cond);
    return create_if_node(cond, then_branch, else_branch);
}

/**
 * @brief parses primary atom (parenthesis, literals, identifiers, if expression, interpolated
 * string)
 * @param current_token the current token
 * @return the root of the AST of the primary atom
 */
static ASTNode *parse_primary_atom(Token *current_token) {
    ASTNode *atom = NULL;
    switch (current_token->type) {
        case TOKEN_INT_LITERAL:
            atom = create_int_literal_node(current_token->attribute.int_value);
            expr_track(atom, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
            expr_untrack(atom);
            break;
        case TOKEN_DOUBLE_LITERAL:
            atom = create_double_literal_node(current_token->attribute.double_value);
            expr_track(atom, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
            expr_untrack(atom);
            break;
        case TOKEN_STRING_LITERAL:
            atom = create_string_literal_node(current_token->attribute.string_value);
            expr_track(atom, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
            expr_untrack(atom);
            break;
        case TOKEN_BOOL_LITERAL:
            atom = create_boolean_literal_node(current_token->attribute.bool_value);
            expr_track(atom, expr_release_ast);
            free_token(current_token);
            *current_token = get_next_token();
            expr_untrack(atom);
            break;
        case TOKEN_IDENTIFIER: {
            char *name = duplicate_string(current_token->attribute.string_value);
            expr_track(name, free);
            free_token(current_token);
            *current_token = get_next_token();
            if (current_token->type == TOKEN_LPAREN) {
                ASTNode *arg_lists = parse_argument_lists(current_token);
                if (arg_lists == NULL) {
                    expr_untrack(name);
                    free(name);
                    return NULL;
                }
                atom = create_func_call_node(name, arg_lists);
            } else {
                atom = create_identifier_node(name);
            }
            expr_untrack(name);
            free(name);
            break;
        }
        case TOKEN_STR_INTERP_QUOTE:
            atom = parse_interpolated_string(current_token);
            break;
        case TOKEN_KW_IF:
            atom = parse_if_expression(current_token);
            break;
        default:
            return NULL;
    }

    if (atom == NULL) {
        return NULL;
    }

    return parse_postfix_chain(atom, current_token);
}

/**
 * @brief cleans up the handle by freeing any allocated AST nodes and tokens
 * @param handle the handle to clean up
 * @param handle_size the size of the handle
 * @return false always, indicating that the handle was not reduced
 */
static bool cleanup_handle(ExprStackItem *handle, int handle_size) {
    for (int i = 0; i <= (handle_size - 1); i++) {
        if (handle[i].type == EXPR_STACK_NONTERM && handle[i].ast_node != NULL) {
            free_ast(handle[i].ast_node);
        } else if (handle[i].type == EXPR_STACK_TERM) {
            if (handle[i].ast_node != NULL) {
                free_ast(handle[i].ast_node);
            }
            free_token(&handle[i].token);
        }
    }
    return false;
}

/**
 * @brief reduces the handle
 * @param stack the stack
 * @return true if the handle was reduced, false otherwise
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
    // reduce argument (if a1) -> E
    if (handle_size == 1) {
        if (handle[0].type == EXPR_STACK_TERM && handle[0].ast_node != NULL) {
            new_node = handle[0].ast_node;
        }
        // 2. reduce -E -> E || ()
    } else if (handle_size == 2) {
        if (handle[1].type == EXPR_STACK_TERM && handle[0].type == EXPR_STACK_NONTERM &&
            is_unary_operator(handle[1].token.type) && handle[0].ast_node != NULL) {
            new_node = create_unary_op_node(handle[1].token.type, handle[0].ast_node);
            free_token(&handle[1].token);
        } else if (handle[1].type == EXPR_STACK_TERM && handle[1].token.type == TOKEN_LPAREN &&
                   handle[0].type == EXPR_STACK_TERM && handle[0].token.type == TOKEN_RPAREN) {
            new_node = create_unit_literal_node();
            free_token(&handle[1].token);
            free_token(&handle[0].token);
        }
        // 3. reduce (E) -> E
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
        free_ast(new_node);
        expr_internal_error(stack);
    }
    return true;
}

ASTNode *parse_expression_ast(Token *current_token) {
    ExprStack stack;
    int paren_depth = 0;
    expr_stack_init(&stack);
    expr_track(&stack, expr_release_stack);

    ExprStackItem dollar_item = {
        .type = EXPR_STACK_TERM, .token = {0}, .ast_node = NULL, .prec_symbol_group = PREC_DOLLAR};
    if (!expr_stack_push(&stack, dollar_item)) {
        expr_internal_error(&stack);
        return NULL;
    }
    TokenType prev_token_type = TOKEN_EOF;
    bool expr_done = false;

    while (!expr_done) {
        ExprStackItem *top_term_item = expr_stack_find_top_term(&stack);
        if (!top_term_item) {
            expr_untrack(&stack);
            expr_stack_free(&stack);
            return NULL;
        }

        bool is_unary = (prev_token_type == TOKEN_EOF || prev_token_type == TOKEN_LPAREN ||
                         prev_token_type == TOKEN_PLUS || prev_token_type == TOKEN_MINUS ||
                         prev_token_type == TOKEN_MUL || prev_token_type == TOKEN_DIV ||
                         prev_token_type == TOKEN_EQ || prev_token_type == TOKEN_NEQ ||
                         prev_token_type == TOKEN_LT || prev_token_type == TOKEN_GT ||
                         prev_token_type == TOKEN_LTE || prev_token_type == TOKEN_GTE ||
                         prev_token_type == TOKEN_AND || prev_token_type == TOKEN_OR ||
                         prev_token_type == TOKEN_NOT);

        bool is_for_keyword = current_token->type == TOKEN_IDENTIFIER &&
                              current_token->attribute.string_value != NULL &&
                              (!strcmp(current_token->attribute.string_value, "to") ||
                               !strcmp(current_token->attribute.string_value, "until") ||
                               !strcmp(current_token->attribute.string_value, "by"));

        PrecSymbolGroup input_prec;
        if (paren_depth == 0 && !is_unary &&
            (is_for_keyword || current_token->type == TOKEN_KW_IF)) {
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
                    expr_internal_error(&stack);
                    return NULL;
                }

                if (is_atom_start(current_token->type) && is_unary) {
                    ASTNode *atom = parse_primary_atom(current_token);
                    if (atom == NULL) {
                        expr_untrack(&stack);
                        expr_stack_free(&stack);
                        return NULL;
                    }
                    ExprStackItem item = {.type = EXPR_STACK_TERM,
                                          .prec_symbol_group = PREC_I,
                                          .token = {0},
                                          .ast_node = atom};
                    if (!expr_stack_push(&stack, item)) {
                        free_ast(atom);
                        expr_internal_error(&stack);
                        return NULL;
                    }
                    prev_token_type = TOKEN_IDENTIFIER;
                } else {
                    ExprStackItem item = {.type = EXPR_STACK_TERM,
                                          .prec_symbol_group = input_prec,
                                          .token = *current_token,
                                          .ast_node = NULL};
                    if (!expr_stack_push(&stack, item)) {
                        expr_internal_error(&stack);
                        return NULL;
                    }
                    if (current_token->type == TOKEN_LPAREN) {
                        paren_depth++;
                    }
                    prev_token_type = current_token->type;
                    *current_token = get_next_token();
                }
                break;
            }
            case '=': {
                ExprStackItem item = {.type = EXPR_STACK_TERM,
                                      .prec_symbol_group = input_prec,
                                      .token = *current_token,
                                      .ast_node = NULL};
                if (!expr_stack_push(&stack, item)) {
                    expr_internal_error(&stack);
                    return NULL;
                }

                if (current_token->type == TOKEN_RPAREN) {
                    paren_depth--;
                }
                prev_token_type = current_token->type;
                *current_token = get_next_token();
                break;
            }
            case '>': {
                if (!reduce_handle(&stack)) {
                    expr_untrack(&stack);
                    expr_stack_free(&stack);
                    return NULL;
                }
                ExprStackItem *top_item = expr_stack_top(&stack);
                if (top_item != NULL && top_item->type == EXPR_STACK_NONTERM &&
                    top_item->ast_node != NULL) {
                    if (current_token->type == TOKEN_DOT) {
                        ASTNode *base = top_item->ast_node;
                        top_item->ast_node = NULL;
                        top_item->ast_node = parse_postfix_chain(base, current_token);
                        if (top_item->ast_node == NULL) {
                            expr_untrack(&stack);
                            expr_stack_free(&stack);
                            return NULL;
                        }
                    }
                }
                break;
            }
            case 'O': {  // ACCEPT
                expr_done = true;
                break;
            }
            case 'E':
            default:
                expr_untrack(&stack);
                expr_stack_free(&stack);
                return NULL;
        }
    }
    // stack should have only one non-terminal and a dollar symbol at the bottom
    ExprStackItem *root_item = expr_stack_top(&stack);

    if (root_item == NULL || root_item->type != EXPR_STACK_NONTERM || stack.top->next == NULL ||
        stack.top->next->item.prec_symbol_group != PREC_DOLLAR || stack.top->next->next != NULL) {
        expr_untrack(&stack);
        expr_stack_free(&stack);
        return NULL;
    }
    ASTNode *root_ast = root_item->ast_node;
    root_item->ast_node = NULL;  // prevent double free
    expr_untrack(&stack);
    expr_stack_free(&stack);
    return root_ast;
}
