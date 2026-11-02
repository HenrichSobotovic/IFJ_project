
/**
 * @file token.c
 * @brief contains token management functions
 * @author ondrej pomietlo xpomieo00
 * @date 1.10.2026
 */

#include "token.h"

#include <stdlib.h>
/**
 * @brief initializes token structure with default values.
 * @param token pointer to the token structure to initialize.
 */
void init_token(Token *token) {
    token->type = TOKEN_EOF;
    token->attribute.string_value = NULL;
    token->line = 0;
    token->column = 0;
}
/**
 * @brief frees the memory allocated for token structure.
 * @param token pointer to the token structure to free.
 */
void free_token(Token *token) {
    if (token == NULL) {
        return;
    }
    if (token->type == TOKEN_STRING_LITERAL || token->type == TOKEN_IDENTIFIER) {
        if (token->attribute.string_value != NULL) {
            free(token->attribute.string_value);
            token->attribute.string_value = NULL;
        }
    }
}
/**
 * @brief converts token type to its string representation.
 * @param type the token type to convert.
 * @return string representing the token type.
 */
const char *token_type_to_string(TokenType type) {
    switch (type) {
        case TOKEN_KW_DO:
            return "TOKEN_KW_DO";
        case TOKEN_KW_DOUBLE:
            return "TOKEN_KW_DOUBLE";
        case TOKEN_KW_DEF:
            return "TOKEN_KW_DEF";
        case TOKEN_KW_IF:
            return "TOKEN_KW_IF";
        case TOKEN_KW_IMPORT:
            return "TOKEN_KW_IMPORT";
        case TOKEN_KW_INT:
            return "TOKEN_KW_INT";
        case TOKEN_KW_STRING:
            return "TOKEN_KW_STRING";
        case TOKEN_KW_THEN:
            return "TOKEN_KW_THEN";
        case TOKEN_KW_UNIT:
            return "TOKEN_KW_UNIT";
        case TOKEN_KW_ELSE:
            return "TOKEN_KW_ELSE";
        case TOKEN_KW_WHILE:
            return "TOKEN_KW_WHILE";
        case TOKEN_KW_RETURN:
            return "TOKEN_KW_RETURN";
        case TOKEN_KW_VAR:
            return "TOKEN_KW_VAR";
        case TOKEN_KW_VAL:
            return "TOKEN_KW_VAL";
        // extended keywords
        case TOKEN_KW_CASE:
            return "TOKEN_KW_CASE";
        case TOKEN_KW_CLASS:
            return "TOKEN_KW_CLASS";
        case TOKEN_KW_EXT:
            return "TOKEN_KW_EXT";
        case TOKEN_KW_FOR:
            return "TOKEN_KW_FOR";
        case TOKEN_KW_LIST:
            return "TOKEN_KW_LIST";
        case TOKEN_KW_MATCH:
            return "TOKEN_KW_MATCH";
        case TOKEN_KW_TYPE:
            return "TOKEN_KW_TYPE";

        case TOKEN_ANNOT_MAIN:
            return "TOKEN_ANNOT_MAIN";

        case TOKEN_IDENTIFIER:
            return "TOKEN_IDENTIFIER";
        case TOKEN_INT_LITERAL:
            return "TOKEN_INT_LITERAL";
        case TOKEN_STRING_LITERAL:
            return "TOKEN_STRING_LITERAL";
        case TOKEN_DOUBLE_LITERAL:
            return "TOKEN_DOUBLE_LITERAL";
        case TOKEN_BOOL_LITERAL:
            return "TOKEN_BOOL_LITERAL";
        case TOKEN_STR_INTERP_QOUTE:
            return "TOKEN_STR_INTERP_QOUTE";
        case TOKEN_STR_INTERP_VAR:
            return "TOKEN_STR_INTERP_VAR";
        case TOKEN_STR_INTERP_EXPR_START:
            return "TOKEN_STR_INTERP_EXPR_START";
        case TOKEN_STR_INTERP_EXPR_END:
            return "TOKEN_STR_INTERP_EXPR_END";

        case TOKEN_PLUS:
            return "TOKEN_PLUS";
        case TOKEN_MINUS:
            return "TOKEN_MINUS";
        case TOKEN_MUL:
            return "TOKEN_MUL";
        case TOKEN_DIV:
            return "TOKEN_DIV";
        case TOKEN_ASSIGN:
            return "TOKEN_ASSIGN";
        case TOKEN_EQ:
            return "TOKEN_EQ";
        case TOKEN_NEQ:
            return "TOKEN_NEQ";
        case TOKEN_LT:
            return "TOKEN_LT";
        case TOKEN_GT:
            return "TOKEN_GT";
        case TOKEN_LTE:
            return "TOKEN_LTE";
        case TOKEN_GTE:
            return "TOKEN_GTE";

        case TOKEN_LPAREN:
            return "TOKEN_LPAREN";
        case TOKEN_RPAREN:
            return "TOKEN_RPAREN";
        case TOKEN_COLON:
            return "TOKEN_COLON";
        case TOKEN_SEMICOLON:
            return "TOKEN_SEMICOLON";
        case TOKEN_COMMA:
            return "TOKEN_COMMA";
        case TOKEN_DOT:
            return "TOKEN_DOT";

        case TOKEN_EOF:
            return "TOKEN_EOF";
        case TOKEN_EOL:
            return "TOKEN_EOL";
        case TOKEN_INDENT:
            return "TOKEN_INDENT";
        case TOKEN_DEDENT:
            return "TOKEN_DEDENT";

        case TOKEN_KW_BOOLEAN:
            return "TOKEN_KW_BOOLEAN";
        case TOKEN_AND:
            return "TOKEN_AND";
        case TOKEN_OR:
            return "TOKEN_OR";
        case TOKEN_NOT:
            return "TOKEN_NOT";

        default:
            return "UNKNOWN_TOKEN";
    }
}