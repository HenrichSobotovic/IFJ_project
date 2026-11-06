/**
 * @author ondrej pomietlo xpomieo00
 * @file expr_table.c
 * @brief implementation of the expression table module.
 * @date 04-10-2026
 */
#include "expr_table.h"

#include <stdbool.h>

#include "token.h"
const char prec_table[11][11] = {//      i   un  mul  add  rel  eq   and  or   (    )    $
                                 /* i */ {'E', 'E', '>', '>', '>', '>', '>', '>', 'E', '>', '>'},
                                 /* un */ {'<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '>'},
                                 /* mul */ {'<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '>'},
                                 /* add */ {'<', '<', '<', '>', '>', '>', '>', '>', '<', '>', '>'},
                                 /* rel */ {'<', '<', '<', '<', 'E', '>', '>', '>', '<', '>', '>'},
                                 /* eq */ {'<', '<', '<', '<', '<', '>', '>', '>', '<', '>', '>'},
                                 /* and */ {'<', '<', '<', '<', '<', '<', '>', '>', '<', '>', '>'},
                                 /* or */ {'<', '<', '<', '<', '<', '<', '<', '>', '<', '>', '>'},
                                 /* ( */ {'<', '<', '<', '<', '<', '<', '<', '<', '<', '=', 'E'},
                                 /* ) */ {'E', 'E', '>', '>', '>', '>', '>', '>', 'E', '>', '>'},
                                 /* $ */ {'<', '<', '<', '<', '<', '<', '<', '<', '<', 'E', 'O'}};
PrecSymbolGroup get_prec_symbol_group(TokenType token_type, bool is_unary) {
    switch (token_type) {
        case TOKEN_NOT:
            return PREC_UNARY;
        case TOKEN_INT_LITERAL:
        case TOKEN_DOUBLE_LITERAL:
        case TOKEN_STRING_LITERAL:
        case TOKEN_BOOL_LITERAL:
        case TOKEN_IDENTIFIER:
        case TOKEN_STR_INTERP_QOUTE:
        case TOKEN_KW_IF:
            return PREC_I;
        case TOKEN_PLUS:
        case TOKEN_MINUS:
            return is_unary ? PREC_UNARY : PREC_ADD;
        case TOKEN_MUL:
        case TOKEN_DIV:
            return PREC_MUL;
        case TOKEN_EQ:
        case TOKEN_NEQ:
            return PREC_EQ;
        case TOKEN_LT:
        case TOKEN_GT:
        case TOKEN_LTE:
        case TOKEN_GTE:
            return PREC_REL;
        case TOKEN_AND:
            return PREC_AND;
        case TOKEN_OR:
            return PREC_OR;
        case TOKEN_LPAREN:
            return PREC_LPAREN;
        case TOKEN_RPAREN:
            return PREC_RPAREN;
        default:
            return PREC_DOLLAR;
    }
}
char get_prec_table_symbol(PrecSymbolGroup stack_top_term, PrecSymbolGroup input_token) {
    return prec_table[stack_top_term][input_token];
}