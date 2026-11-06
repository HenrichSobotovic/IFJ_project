/**
 * @author ondrej pomietlo xpomieo00
 * @file expr_stack.c
 * @brief implementation of the expression stack module.
 * @date 04-10-2026
 */
#include "expr_stack.h"

#include <stdlib.h>

#include "error.h"

void expr_stack_init(ExprStack *stack) {
    if (stack != NULL) {
        stack->top = NULL;
    }
}

bool expr_stack_push(ExprStack *stack, ExprStackItem item) {
    if (stack == NULL) {
        return false;
    }

    ExprStackNode *new_node = malloc(sizeof(ExprStackNode));
    if (new_node == NULL) {
        print_error(ERR_INTERNAL);
        return false;
    }

    new_node->item = item;
    new_node->next = stack->top;
    stack->top = new_node;

    return true;
}

bool expr_stack_pop(ExprStack *stack) {
    if (stack == NULL || stack->top == NULL) {
        return false;
    }

    ExprStackNode *temp = stack->top;
    stack->top = stack->top->next;
    free(temp);

    return true;
}

ExprStackItem *expr_stack_top(ExprStack *stack) {
    if (stack == NULL || stack->top == NULL) {
        return NULL;
    }
    return &stack->top->item;
}

void expr_stack_free(ExprStack *stack) {
    if (stack == NULL) {
        return;
    }

    while (stack->top != NULL) {
        if (stack->top->item.type == EXPR_STACK_NONTERM && stack->top->item.ast_node != NULL) {
            free_ast(stack->top->item.ast_node);
        } else if (stack->top->item.type == EXPR_STACK_TERM) {
            if (stack->top->item.ast_node != NULL) {
                free_ast(stack->top->item.ast_node);
            }
            free_token(&stack->top->item.token);
        }
        expr_stack_pop(stack);
    }
}

ExprStackItem *expr_stack_find_top_term(ExprStack *stack) {
    if (stack == NULL) {
        return NULL;
    }
    ExprStackNode *current = stack->top;
    while (current != NULL) {
        if (current->item.type == EXPR_STACK_TERM) {
            return &current->item;
        }
        current = current->next;
    }
    return NULL;
}

bool expr_stack_insert_shift_after_top_term(ExprStack *stack) {
    if (stack == NULL) {
        return false;
    }
    ExprStackNode *previous = NULL;
    ExprStackNode *current = stack->top;
    while (current != NULL && current->item.type != EXPR_STACK_TERM) {
        previous = current;
        current = current->next;
    }
    if (current == NULL) {
        return false;  // $ is missing or no terminal found
    }
    ExprStackNode *shift_node = malloc(sizeof(ExprStackNode));
    if (shift_node == NULL) {
        print_error(ERR_INTERNAL);
        return false;
    }
    ExprStackItem shift_item = {
        .type = EXPR_STACK_SHIFT, .token = {0}, .ast_node = NULL, .prec_symbol_group = PREC_I};
    shift_node->item = shift_item;  // use the predefined shift item
    if (previous == NULL) {
        // insert at the top of the stack
        shift_node->next = stack->top;
        stack->top = shift_node;
    } else {
        shift_node->next = current;
        previous->next = shift_node;
    }
    return true;  // shift item inserted successfully
}
