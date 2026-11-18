/**
 * @file expr_parser.h
 * @author Ondrej Pomietlo (xpomieo00)
 * @brief header file for the expression parser.
 * @date 07-10-2026
 */
#ifndef EXPR_PARSER_H
#define EXPR_PARSER_H

#include "ast.h"
#include "token.h"

/**
 * @brief parses an expression starting from the current token.
 * @param current_token pointer to the current token in the token stream.
 * @return pointer to the root ast node of the parsed expression, or null on failure.
 */
ASTNode *parse_expression_ast(Token *current_token);

#endif