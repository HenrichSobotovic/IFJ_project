/**
 * @file expr_table.h
 * @author Ondrej Pomietlo (xpomieo00)
 * @brief header file for the expression table module.
 * @date 04-10-2026
 */
#ifndef EXPR_TABLE_H
#define EXPR_TABLE_H
#include <stdbool.h>

#include "token.h"

/**
 * @brief enumeration for operator precedence levels.
 */
typedef enum {
    PREC_I,
    PREC_UNARY,
    PREC_MUL,
    PREC_ADD,
    PREC_REL,
    PREC_EQ,
    PREC_AND,
    PREC_OR,
    PREC_LPAREN,
    PREC_RPAREN,
    PREC_DOLLAR
} PrecSymbolGroup;
/**
 * @brief precedence table for operators.
 */
extern const char prec_table[11][11];
/**
 * @brief get the precedence symbol group for a given token type.
 * @param token_type the type of the token.
 * @param is_unary a boolean indicating if the operator is unary.
 * @return the corresponding precedence symbol group.
 */
PrecSymbolGroup get_prec_symbol_group(TokenType token_type, bool is_unary);
/**
 * @brief get the precedence table symbol for a given stack top term and input token.
 * @param stack_top_term the precedence symbol group of the stack top term.
 * @param input_token the precedence symbol group of the input token.
 * @return the corresponding precedence table symbol.
 */
char get_prec_table_symbol(PrecSymbolGroup stack_top_term, PrecSymbolGroup input_token);
#endif  // expr_table_h