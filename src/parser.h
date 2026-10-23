/**
 * @file parser.h
 * @brief Implementation of the syntax analyzer - header file.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 17.10.2026
 */

#ifndef PARSER_H
#define PARSER_H

#include "token.h"

Token get_next_token(void);

void parse_program(void);
void parse_prolog(void);
void parse_functions(void);
void parse_extension_def(void);
void parse_function_def(void);
void parse_function_types_of_lining(void);
void parse_function_multiline(void);
void parse_optional_return_type(void);
void parse_types_of_bracketing(void);
void parse_main_annotation(void);
void parse_main_types_of_lining(void);
void parse_if_parameters(void);
void parse_parameters(void);
void parse_type(void);
void parse_if_comma(void);
void parse_body_of_extension(void);
void parse_extension_methods(void);
void parse_statement_list(void);
void parse_statement(void);
void parse_if_statement(void);
void parse_if_expression(void);
void parse_else_or_not(void);
void parse_while_statement(void);
void parse_val_statement(void);
void parse_var_statement(void);
void parse_type_of_val_var(void);
void parse_return_statement(void);
void parse_return_value(void);
void parse_for_statement(void);
void parse_for_statement_type(void);
void parse_for_generator(void);
void parse_to_or_until(void);
void parse_optional_by(void);
void parse_more_ifs(void);
void parse_more_ifs_multiline(void);
void parse_expression_statement(void);
void parse_optional_assign(void);
void parse_expression_or_if(void);
void parse_body_of_statement(void);
void parse_end_of_statement(void);
void parse_eol_or_not(void);

void parse_expression(void);  // temporary function

#endif