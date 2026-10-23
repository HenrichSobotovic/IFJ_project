/**
 * @file lexer.h
 * @brief Implementation of the lexical analyzer header file.
 *
 * @author Filip Simor (xsimorf00)
 * @date 7.10.2026
 */

#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>

#include "token.h"

typedef struct {
    char *str;
    int length;
    int capacity;
} DynamicString;

bool init_string(DynamicString *dstr);
bool append_char(DynamicString *dstr, char c);
void free_string(DynamicString *dstr);

Token get_token(void);

#endif
