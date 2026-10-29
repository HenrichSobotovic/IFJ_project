/**
 * @file parser.h
 * @brief Implementation of the syntax analyzer - header file.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 17.10.2026
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

Token get_next_token(void);
void parser_cleanup_tokens(void);

ASTNode *parse_program(void);
void parse_prolog(void);
ASTNode *parse_functions(void);
ASTNode *parse_extension_def(void);
ASTNode *parse_function_def(bool is_main, ASTNode *extension_receiver);
ASTNode *parse_function_types_of_lining(void);
ASTNode *parse_function_multiline(void);
DataType parse_optional_return_type(bool *out_declared);
ASTNode *parse_types_of_bracketing(void);
bool parse_main_annotation(void);
void parse_main_types_of_lining(void);
DataType parse_type(void);
ASTNode *parse_if_parameters(void);
ASTNode *parse_body_of_extension(ASTNode *receiver);
ASTNode *parse_extension_methods(ASTNode *receiver);
ASTNode *parse_statement_list(void);
ASTNode *parse_statement(void);
ASTNode *parse_if_statement(void);
ASTNode *parse_if_expression(void);
ASTNode *parse_else_or_not(void);
ASTNode *parse_while_statement(void);
ASTNode *parse_val_statement(void);
ASTNode *parse_var_statement(void);
DataType parse_type_of_val_var(void);
ASTNode *parse_return_statement(void);
ASTNode *parse_return_value(void);
ASTNode *parse_for_statement(void);
ASTNode *parse_expression_statement(void);
ASTNode *parse_expression_or_if(void);
ASTNode *parse_body_of_statement(void);
void parse_end_of_statement(void);
void parse_eol_or_not(void);

#endif