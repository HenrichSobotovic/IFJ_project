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

bool initString(DynamicString *dstr);
bool appendChar(DynamicString *dstr, char c);
void freeString(DynamicString *dstr);

Token getToken(void);

#endif
