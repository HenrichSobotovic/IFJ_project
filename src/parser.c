/**
 * @file parser.c
 * @brief Implementation of the syntax analyzer.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 17.10.2026
 */

#include "parser.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "error.h"
#include "lexer.h"
#include "token.h"

Token current_token;

TokenType previous_token_type = TOKEN_EOF;

/**
 * @brief remembers the type of the token before the returned one.
 * At the start there is no previous token, so TOKEN_EOF is used as an initial value.
 * @param token token that is returned to the parser.
 * @return the same token.
 */
static Token remember_token(Token token) {
    static TokenType last_type = TOKEN_EOF;
    previous_token_type = last_type;
    last_type = token.type;
    return token;
}

/**
 * @brief returns the next token from the lexer.
 * EOL is skipped if the next token is else, because else cannot start a new statement.
 * Otherwise the token after EOL is saved and returned in the next call.
 * @return next token for the parser.
 */
Token get_next_token(void) {
    static Token held_token;
    static bool has_held_token = false;

    if (has_held_token) {
        has_held_token = false;
        return remember_token(held_token);
    }

    Token token = get_token();

    if (token.type == TOKEN_EOL) {
        Token next = get_token();

        if (next.type == TOKEN_KW_ELSE) {
            return remember_token(next);
        }

        held_token = next;
        has_held_token = true;
    }

    return remember_token(token);
}

/**
 * @brief checks if the current token has the expected type and loads the next token.
 * If the type is different, the syntax error is printed.
 * @param expected_token_type type that the current token must have.
 */
static void match(TokenType expected_token_type) {
    if (current_token.type == expected_token_type) {
        current_token = get_next_token();
    } else {
        print_error(ERR_SYNTAX);
    }
}

/**
 * @brief starts the syntax analysis of the whole program.
 */
void parse_program(void) {
    current_token = get_next_token();
    parse_prolog();
    parse_functions();
    match(TOKEN_EOF);
}

/**
 * @brief parses the prolog of the program, it must be exactly "import ifj26.*" and the end of line.
 * Syntax error if the identifier is not ifj26.
 */
void parse_prolog(void) {
    match(TOKEN_KW_IMPORT);

    if (current_token.type == TOKEN_IDENTIFIER &&
        strcmp(current_token.attribute.stringValue, "ifj26") == 0) {
        match(TOKEN_IDENTIFIER);
    } else {
        print_error(ERR_SYNTAX);
    }

    match(TOKEN_DOT);
    match(TOKEN_MUL);
    match(TOKEN_EOL);
}

/**
 * @brief parses the list of top level definitions.
 * Each definition is a function or an extension. The list ends on any other token.
 */
void parse_functions(void) {
    if (current_token.type == TOKEN_ANNOT_MAIN || current_token.type == TOKEN_KW_DEF) {
        parse_main_annotation();
        parse_function_def();
        parse_functions();
    } else if (current_token.type == TOKEN_KW_EXT) {
        parse_extension_def();
        parse_functions();
    } else {
        return;
    }
}

/**
 * @brief parses the extension definition.
 */
void parse_extension_def(void) {
    match(TOKEN_KW_EXT);
    match(TOKEN_LPAREN);
    match(TOKEN_IDENTIFIER);
    match(TOKEN_COLON);
    parse_type();
    match(TOKEN_RPAREN);
    parse_body_of_extension();
}

/**
 * @brief parses the definition of one function.
 */
void parse_function_def(void) {
    match(TOKEN_KW_DEF);
    match(TOKEN_IDENTIFIER);
    parse_types_of_bracketing();
    parse_optional_return_type();
    match(TOKEN_ASSIGN);
    parse_function_types_of_lining();
}

/**
 * @brief chooses the form of the function body.
 */
void parse_function_types_of_lining(void) {
    if (current_token.type == TOKEN_EOL) {
        parse_function_multiline();
    } else {
        parse_expression_or_if();
        parse_eol_or_not();
    }
}

/**
 * @brief parses the function body written as an indented block.
 */
void parse_function_multiline(void) {
    match(TOKEN_EOL);
    match(TOKEN_INDENT);
    parse_statement();
    parse_end_of_statement();
    parse_statement_list();
    match(TOKEN_DEDENT);
}

/**
 * @brief parses the optional return type of the function (colon and type).
 */
void parse_optional_return_type(void) {
    if (current_token.type == TOKEN_COLON) {
        match(TOKEN_COLON);
        parse_type();
    } else {
        return;
    }
}

/**
 * @brief parses zero or more parameter lists in brackets after the function name.
 * Every list is parsed recursively, so more lists can follow each other.
 */
void parse_types_of_bracketing(void) {
    if (current_token.type == TOKEN_LPAREN) {
        match(TOKEN_LPAREN);
        parse_if_parameters();
        match(TOKEN_RPAREN);
        parse_types_of_bracketing();
    } else {
        return;
    }
}

/**
 * @brief parses the optional annotation @main before the function.
 */
void parse_main_annotation(void) {
    if (current_token.type == TOKEN_ANNOT_MAIN) {
        match(TOKEN_ANNOT_MAIN);
        parse_main_types_of_lining();
    } else {
        return;
    }
}

/**
 * @brief parses the optional end of line after the annotation @main.
 */
void parse_main_types_of_lining(void) {
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else {
        return;
    }
}

/**
 * @brief parses the parameter list if it is not empty.
 */
void parse_if_parameters(void) {
    if (current_token.type == TOKEN_IDENTIFIER) {
        match(TOKEN_IDENTIFIER);
        parse_parameters();
    } else {
        return;
    }
}

/**
 * @brief parses the rest of one parameter, it is a colon and a type.
 * Then it continues with the next parameter if a comma follows.
 */
void parse_parameters(void) {
    match(TOKEN_COLON);
    parse_type();
    parse_if_comma();
}

/**
 * @brief parses a data type.
 * Allowed types are String, Int, Double, Unit and Boolean, otherwise the syntax error is printed.
 */
void parse_type(void) {
    switch (current_token.type) {
        case TOKEN_KW_STRING:
        case TOKEN_KW_INT:
        case TOKEN_KW_DOUBLE:
        case TOKEN_KW_UNIT:
        case TOKEN_KW_BOOLEAN:
            match(current_token.type);
            break;
        default:
            print_error(ERR_SYNTAX);
            break;
    }
}

/**
 * @brief parses the comma between parameters and the next parameter after it.
 * If there is no comma, the parameter list ends.
 */
void parse_if_comma(void) {
    if (current_token.type == TOKEN_COMMA) {
        match(TOKEN_COMMA);
        parse_if_parameters();
    } else {
        return;
    }
}

/**
 * @brief parses the body of the extension.
 */
void parse_body_of_extension(void) {
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
        match(TOKEN_INDENT);
        parse_function_def();
        parse_extension_methods();
        match(TOKEN_DEDENT);
    } else {
        parse_function_def();
    }
}

/**
 * @brief parses the other methods inside the block of the extension.
 */
void parse_extension_methods(void) {
    if (current_token.type == TOKEN_KW_DEF) {
        parse_function_def();
        parse_extension_methods();
    } else {
        return;
    }
}

/**
 * @brief parses the statements of a block until the token DEDENT.
 * Every statement is followed by its end.
 */
void parse_statement_list(void) {
    if (current_token.type != TOKEN_DEDENT) {
        parse_statement();
        parse_end_of_statement();
        parse_statement_list();
    } else {
        return;
    }
}

/**
 * @brief chooses the kind of the statement by the first token and parses it.
 * Any token that is not a keyword of a statement starts an expression statement.
 */
void parse_statement(void) {
    switch (current_token.type) {
        case TOKEN_KW_IF:
            parse_if_statement();
            break;
        case TOKEN_KW_WHILE:
            parse_while_statement();
            break;
        case TOKEN_KW_VAL:
            parse_val_statement();
            break;
        case TOKEN_KW_VAR:
            parse_var_statement();
            break;
        case TOKEN_KW_RETURN:
            parse_return_statement();
            break;
        case TOKEN_KW_FOR:
            parse_for_statement();
            break;
        default:
            parse_expression_statement();
            break;
    }
}

/**
 * @brief parses the if statement, it is a condition, the keyword then, a body and the optional
 * else.
 */
void parse_if_statement(void) {
    match(TOKEN_KW_IF);
    parse_expression();
    match(TOKEN_KW_THEN);
    parse_body_of_statement();
    parse_else_or_not();
}

/**
 * @brief parses the if used as an expression, the part else is required.
 * If else is followed by another if, it is parsed as an if expression too,
 * so every level must have its own else.
 */
void parse_if_expression(void) {
    match(TOKEN_KW_IF);
    parse_expression();
    match(TOKEN_KW_THEN);
    parse_body_of_statement();
    match(TOKEN_KW_ELSE);

    if (current_token.type == TOKEN_KW_IF) {
        parse_if_expression();
    } else {
        parse_body_of_statement();
    }
}

/**
 * @brief parses the optional else part of the if statement.
 */
void parse_else_or_not(void) {
    if (current_token.type == TOKEN_KW_ELSE) {
        match(TOKEN_KW_ELSE);
        parse_body_of_statement();
    } else {
        return;
    }
}

/**
 * @brief parses the while loop, it is a condition, the keyword do and a body.
 */
void parse_while_statement(void) {
    match(TOKEN_KW_WHILE);
    parse_expression();
    match(TOKEN_KW_DO);
    parse_body_of_statement();
}

/**
 * @brief parses the definition of an immutable variable.
 */
void parse_val_statement(void) {
    match(TOKEN_KW_VAL);
    match(TOKEN_IDENTIFIER);
    parse_type_of_val_var();
    match(TOKEN_ASSIGN);
    parse_expression_or_if();
}

/**
 * @brief parses the definition of a mutable variable.
 */
void parse_var_statement(void) {
    match(TOKEN_KW_VAR);
    match(TOKEN_IDENTIFIER);
    parse_type_of_val_var();
    match(TOKEN_ASSIGN);
    parse_expression_or_if();
}

/**
 * @brief parses the optional type of a variable (colon and type).
 */
void parse_type_of_val_var(void) {
    if (current_token.type == TOKEN_COLON) {
        match(TOKEN_COLON);
        parse_type();
    } else {
        return;
    }
}

/**
 * @brief parses the return statement with the optional return value.
 */
void parse_return_statement(void) {
    match(TOKEN_KW_RETURN);
    parse_return_value();
}

/**
 * @brief parses the optional value of return.
 */
void parse_return_value(void) {
    if (current_token.type == TOKEN_EOL || current_token.type == TOKEN_SEMICOLON ||
        current_token.type == TOKEN_DEDENT || current_token.type == TOKEN_KW_ELSE) {
        return;
    } else {
        parse_expression_or_if();
    }
}

/**
 * @brief parses the for loop, it is a header, the keyword do and a body.
 */
void parse_for_statement(void) {
    match(TOKEN_KW_FOR);
    parse_for_statement_type();
    match(TOKEN_KW_DO);
    parse_body_of_statement();
}

/**
 * @brief chooses the form of the for header.
 * The end of line starts the multi-line form, where the generator and every guard
 * are on separate lines, otherwise the whole header is on one line.
 */
void parse_for_statement_type(void) {
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
        match(TOKEN_INDENT);
        parse_for_generator();
        match(TOKEN_EOL);
        parse_more_ifs_multiline();
        match(TOKEN_DEDENT);
    } else {
        parse_for_generator();
        parse_more_ifs();
    }
}

/**
 * @brief parses the generator of the for loop.
 * It is a control variable, the arrow and the range with the optional step.
 */
void parse_for_generator(void) {
    match(TOKEN_IDENTIFIER);
    match(TOKEN_LARROW);
    parse_expression();
    parse_to_or_until();
    parse_expression();
    parse_optional_by();
}

/**
 * @brief parses the word to or until between the bounds of the range.
 */
void parse_to_or_until(void) {
    if (current_token.type == TOKEN_IDENTIFIER &&
        strcmp(current_token.attribute.stringValue, "to") == 0) {
        match(TOKEN_IDENTIFIER);
    } else if (current_token.type == TOKEN_IDENTIFIER &&
               strcmp(current_token.attribute.stringValue, "until") == 0) {
        match(TOKEN_IDENTIFIER);
    } else {
        print_error(ERR_SYNTAX);
    }
}

/**
 * @brief parses the optional step of the range (by and an expression).
 */
void parse_optional_by(void) {
    if (current_token.type == TOKEN_IDENTIFIER &&
        strcmp(current_token.attribute.stringValue, "by") == 0) {
        match(TOKEN_IDENTIFIER);
        parse_expression();
    } else {
        return;
    }
}

/**
 * @brief parses zero or more guards of the for loop (if and an expression).
 */
void parse_more_ifs(void) {
    if (current_token.type == TOKEN_KW_IF) {
        match(TOKEN_KW_IF);
        parse_expression();
        parse_more_ifs();
    } else {
        return;
    }
}

/**
 * @brief parses zero or more guards of the multi-line for loop.
 * Every guard is on its own line.
 */
void parse_more_ifs_multiline(void) {
    if (current_token.type == TOKEN_KW_IF) {
        match(TOKEN_KW_IF);
        parse_expression();
        match(TOKEN_EOL);
        parse_more_ifs_multiline();
    } else {
        return;
    }
}

/**
 * @brief parses a statement that is only an expression and if '=' follows, it is an assignment.
 */
void parse_expression_statement(void) {
    // TODO: check that the left side of the assignment is only an identifier
    parse_expression();
    parse_optional_assign();
}

/**
 * @brief parses the optional assignment after an expression ('=' and the right side).
 */
void parse_optional_assign(void) {
    if (current_token.type == TOKEN_ASSIGN) {
        match(TOKEN_ASSIGN);
        parse_expression_or_if();
    } else {
        return;
    }
}

/**
 * @brief parses the right side where an if can be used as an expression.
 */
void parse_expression_or_if(void) {
    if (current_token.type == TOKEN_KW_IF) {
        parse_if_expression();
    } else {
        parse_expression();
    }
}

/**
 * @brief parses the body of if, while or for.
 */
void parse_body_of_statement(void) {
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
        match(TOKEN_INDENT);
        parse_statement();
        parse_end_of_statement();
        parse_statement_list();
        match(TOKEN_DEDENT);
    } else {
        parse_statement();
    }
}

/**
 * @brief parses the end of a statement.
 * It is a semicolon with the optional end of line, or the end of line.
 * The end can be missing only after a block, so the previous token must be DEDENT.
 */
void parse_end_of_statement(void) {
    if (current_token.type == TOKEN_SEMICOLON) {
        match(TOKEN_SEMICOLON);
        if (current_token.type == TOKEN_EOL) {
            match(TOKEN_EOL);
        }
    } else if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else if (previous_token_type != TOKEN_DEDENT) {
        print_error(ERR_SYNTAX);
    }
}

/**
 * @brief parses the optional end of line.
 * The end of line can be missing only after a block, so the previous token must be DEDENT.
 */
void parse_eol_or_not(void) {
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else if (previous_token_type != TOKEN_DEDENT) {
        print_error(ERR_SYNTAX);
    }
}

void parse_expression(void) {
    // TODO: instead of this function, the function from expr_parser.c will be used
    if (current_token.type != TOKEN_EOL && current_token.type != TOKEN_EOF) {
        current_token = get_next_token();
    }
}
