/**
 * @file parser.h
 * @brief Implementation of the syntax analyzer - header file.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 17.10.2026
 */

#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#include "ast.h"
#include "token.h"

/**
 * @brief returns the next token from the lexer.
 * EOL is skipped if the next token is else, because else cannot start a new statement.
 * Otherwise the token after EOL is saved and returned in the next call.
 * @return next token for the parser.
 */
Token get_next_token(void);

void parser_cleanup_tokens(void);

/**
 * @brief starts the syntax analysis of the whole program.
 * @return the root node of the parsed program.
 */
ASTNode *parse_program(void);

/**
 * @brief parses the prolog of the program, it must be exactly "import ifj26.*" and the end of line.
 * Syntax error if the identifier is not ifj26.
 */
void parse_prolog(void);

/**
 * @brief parses the list of top level definitions.
 * Each definition is a function or an extension. The list ends on any other token.
 */
ASTNode *parse_functions(void);

/**
 * @brief parses the extension definition.
 */
ASTNode *parse_extension_def(void);

/**
 * @brief parses the definition of one function.
 */
ASTNode *parse_function_def(bool is_main, ASTNode *extension_receiver);

/**
 * @brief chooses the form of the function body.
 */
ASTNode *parse_function_types_of_lining(void);

/**
 * @brief parses the function body written as an indented block.
 */
ASTNode *parse_function_multiline(void);

/**
 * @brief parses the optional return type of the function (colon and type).
 */
DataType parse_optional_return_type(bool *out_declared);

/**
 * @brief parses zero or more parameter lists in brackets after the function name.
 * Every list is parsed recursively, so more lists can follow each other.
 */
ASTNode *parse_types_of_bracketing(void);

/**
 * @brief parses the optional annotation @main before the function.
 */
bool parse_main_annotation(void);

/**
 * @brief parses the optional end of line after the annotation @main.
 */
void parse_main_types_of_lining(void);

/**
 * @brief parses a data type.
 * Allowed types are String, Int, Double, Unit and Boolean, otherwise the syntax error is printed.
 */
DataType parse_type(void);

/**
 * @brief parses the parameter list if it is not empty.
 */
ASTNode *parse_parameters_non_empty(void);

/**
 * @brief parses the body of the extension.
 */
ASTNode *parse_body_of_extension(ASTNode *receiver);

/**
 * @brief parses the other methods inside the block of the extension.
 */
ASTNode *parse_extension_methods(ASTNode *receiver);

/**
 * @brief parses the statements of a block until the token DEDENT.
 * Every statement is followed by its end.
 */
ASTNode *parse_statement_list(void);

/**
 * @brief chooses the kind of the statement by the first token and parses it.
 * Any token that is not a keyword of a statement starts an expression statement.
 */
ASTNode *parse_statement(void);

/**
 * @brief parses the if statement, it is a condition, the keyword then, a body and the optional
 * else.
 */
ASTNode *parse_if_statement(void);

/**
 * @brief parses the optional else part of the if statement.
 */
ASTNode *parse_else_or_not(void);

/**
 * @brief parses the while loop, it is a condition, the keyword do and a body.
 */
ASTNode *parse_while_statement(void);

/**
 * @brief parses the definition of an immutable variable.
 */
ASTNode *parse_val_statement(void);

/**
 * @brief parses the definition of a mutable variable.
 */
ASTNode *parse_var_statement(void);

/**
 * @brief parses the optional type of a variable (colon and type).
 */
DataType parse_type_of_val_var(void);

/**
 * @brief parses the return statement with the optional return value.
 */
ASTNode *parse_return_statement(void);

/**
 * @brief parses the optional value of return.
 */
ASTNode *parse_return_value(void);

/**
 * @brief parses the for loop, it is a header, the keyword do and a body.
 */
ASTNode *parse_for_statement(void);

/**
 * @brief parses a statement that is only an expression and if '=' follows, it is an assignment.
 */
ASTNode *parse_expression_statement(void);

/**
 * @brief parses the right side where an if can be used as an expression.
 */
ASTNode *parse_expression_or_if(void);

/**
 * @brief parses the body of if, while or for.
 */
ASTNode *parse_body_of_statement(void);

/**
 * @brief parses the end of a statement.
 * It is a semicolon with the optional end of line, or the end of line.
 * No additional separator is required after a block (DEDENT), before DEDENT, or before EOF.
 */
void parse_end_of_statement(void);

/**
 * @brief parses the optional end of line after a single-line function body.
 * No additional separator is required after a block (DEDENT), before DEDENT, or before EOF.
 */
void parse_eol_or_not(void);

#endif