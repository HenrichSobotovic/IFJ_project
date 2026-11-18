/**
 * @file expr_stack.h
 * @author Ondrej Pomietlo (xpomieo00)
 * @brief header file for the expression stack module.
 * @date 07-10-2026
 */
#ifndef EXPR_STACK_H
#define EXPR_STACK_H
#include <stdbool.h>

#include "ast.h"
#include "expr_table.h"
#include "token.h"

typedef enum { EXPR_STACK_SHIFT, EXPR_STACK_TERM, EXPR_STACK_NONTERM } ExprStackSymType;

/**
 * @brief structure representing an item in the expression stack.
 */
typedef struct ExprStackItem {
    ExprStackSymType type;
    Token token;
    ASTNode *ast_node;
    PrecSymbolGroup prec_symbol_group;
} ExprStackItem;

/**
 * @brief structure representing a node in the expression stack.
 */
typedef struct ExprStackNode {
    ExprStackItem item;
    struct ExprStackNode *next;
} ExprStackNode;

/**
 * @brief structure representing the expression stack.
 */
typedef struct ExprStack {
    ExprStackNode *top;
} ExprStack;

/**
 * @brief initializes expression stack.
 * @param stack pointer to the expression stack to initialize.
 */
void expr_stack_init(ExprStack *stack);

/**
 * @brief pushes item onto the expression stack.
 * @param stack pointer to the expression stack.
 * @param item item to push onto the stack.
 * @return true if the push was successful, false otherwise.
 */
bool expr_stack_push(ExprStack *stack, ExprStackItem item);

/**
 * @brief pops an item from the expression stack.
 * @param stack pointer to the expression stack.
 * @return true if the pop was successful, false otherwise.
 */
bool expr_stack_pop(ExprStack *stack);

/**
 * @brief returns the top item of the expression stack without removing it.
 * @param stack pointer to the expression stack.
 * @return pointer to the top terminal item, or null if the stack is empty.
 */
ExprStackItem *expr_stack_top(ExprStack *stack);

/**
 * @brief frees the memory allocated for the expression stack.
 * @param stack pointer to the expression stack to free.
 */
void expr_stack_free(ExprStack *stack);

/**
 * @brief finds the top terminal symbol in the expression stack.
 * @param stack pointer to the expression stack.
 * @return pointer to the top terminal symbol, or null if not found.
 */
ExprStackItem *expr_stack_find_top_term(ExprStack *stack);

/**
 * @brief inserts shift after the top terminal symbol in the expression stack.
 * @param stack pointer to the expression stack.
 * @return true if insertion was successful, false otherwise.
 */
bool expr_stack_insert_shift_after_top_term(ExprStack *stack);

#endif
