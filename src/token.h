/**
 * @file token.h
 * @brief header file for token management
 * @author Ondrej Pomietlo (xpomieo00)
 * @date 1.10.2026
 */

#ifndef TOKEN_H
#define TOKEN_H
#include <stdbool.h>

/**
 * @brief enum representing the different types of tokens.
 */
typedef enum {
    TOKEN_UNKNOWN,

    // keywords
    TOKEN_KW_DO,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_DEF,
    TOKEN_KW_IF,
    TOKEN_KW_IMPORT,
    TOKEN_KW_INT,
    TOKEN_KW_STRING,
    TOKEN_KW_THEN,
    TOKEN_KW_UNIT,
    TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_RETURN,
    TOKEN_KW_VAR,
    TOKEN_KW_VAL,
    TOKEN_KW_BOOLEAN,

    // extended keywords
    TOKEN_KW_CASE,
    TOKEN_KW_CLASS,
    TOKEN_KW_EXT,
    TOKEN_KW_FOR,
    TOKEN_KW_LIST,
    TOKEN_KW_MATCH,
    TOKEN_KW_TYPE,

    // annotations
    TOKEN_ANNOT_MAIN,

    // identifiers
    TOKEN_IDENTIFIER,
    TOKEN_INT_LITERAL,
    TOKEN_STRING_LITERAL,
    TOKEN_STR_INTERP_QUOTE,
    TOKEN_STR_INTERP_VAR,
    TOKEN_STR_INTERP_EXPR_START,
    TOKEN_STR_INTERP_EXPR_END,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_BOOL_LITERAL,

    // operators
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_ASSIGN,
    TOKEN_EQ,
    TOKEN_NEQ,
    TOKEN_LT,
    TOKEN_GT,
    TOKEN_LTE,
    TOKEN_GTE,
    TOKEN_LARROW,

    // logical operators
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_NOT,

    // separators
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_DOT,

    // flow control
    TOKEN_EOF,
    TOKEN_EOL,
    TOKEN_INDENT,
    TOKEN_DEDENT,

} TokenType;

/**
 * @brief union for storing the attribute of a token.
 */
typedef union {
    int int_value;
    double double_value;
    char *string_value;
    bool bool_value;
} TokenAttribute;

/**
 * @brief structure representing a token.
 */
typedef struct {
    TokenType type;
    TokenAttribute attribute;
    int line;
} Token;

/**
 * @brief initializes a token with default values.
 * @param token pointer to the token to initialize.
 */
void init_token(Token *token);

/**
 * @brief frees the memory allocated for a token.
 * @param token pointer to the token to free.
 */
void free_token(Token *token);

/**
 * @brief converts a token type to its string representation.
 * @param type the token type to convert.
 * @return a string representing the token type.
 */
const char *token_type_to_string(TokenType type);
#endif