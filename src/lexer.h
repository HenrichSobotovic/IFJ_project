/**
 * @file lexer.h
 * @brief Implementation of the lexical analyzer header file.
 *
 * @author Filip Simor (xsimorf00) and Matej Sedliak (xsedlim00)
 * @date 7.10.2026
 */

#ifndef LEXER_H
#define LEXER_H

#include "token.h"

/**
 * @brief structure representing a dynamic string.
 */
typedef struct {
    char *str;     // pointer to the null-terminated string
    int length;    // current number of characters (without '\0')
    int capacity;  // allocated size of the buffer in bytes
} DynamicString;

/**
 * @brief freeing the memory.
 * @param dstr pointer to the dynamic string structure to free.
 */
void free_string(DynamicString *dstr);

/**
 * @brief using function to find out if the given string is keyword.
 * @param str string to check.
 * @return token type of the matching keyword or TOKEN_IDENTIFIER if the string is not a keyword.
 */
TokenType keyword_check(const char *str);

/**
 * @brief main function of lexical analyzer.
 * Function is reading characters from stdin character after character
 * and using finite state machine (FSM) to connect them into offical tokens
 * of IFJ26 language. It is automatically skipping basic whitespace
 * characters. Also it internally manages occupancy levels (indent and dedent)
 * and state during interpolation.
 * @return token structure representing an identified token.
 */
Token get_token(void);

#endif
