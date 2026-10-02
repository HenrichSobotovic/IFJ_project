//
// Created by Sedli38 on 02/10/2026.
//

#include "token.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define INITIAL_CAPACITY 8

/**
 * @brief structure representing dynamic string.
 */

typedef struct {
    char *str;
    int length;
    int capacity;
} DynamicString;

/**
 * @brief inicialization of empty dynamic string.
 * @param dstr pointer to the dynamic string structure to initialize.
 */

bool initString(DynamicString *dstr) {
    dstr->str = (char *)malloc(INITIAL_CAPACITY * sizeof(char));
    if (dstr->str == NULL) {
        return false;
    }
    dstr->capacity = INITIAL_CAPACITY;
    dstr->length = 0;
    dstr->str[0] = '\0';
    return true;
}

/**
 * @brief addition of character at the end of the string with realloc.
 * @param c character.
 * @param dstr pointer to the dynamic string structure to realloc.
 */

bool appendChar(DynamicString *dstr, char c) {
    if (dstr->length + 1 >= dstr->capacity) {
        int new_capacity = dstr->capacity * 2;
        char *new_str = (char *)realloc(dstr->str, new_capacity * sizeof(char));
        if (new_str == NULL) {
            return false;
        }
        dstr->str = new_str;
        dstr->capacity = new_capacity;
    }
    dstr->str[dstr->length] = c;
    dstr->length++;
    dstr->str[dstr->length] = '\0';
    return true;
}

/**
 * @brief freeing the memory.
 * @param dstr pointer to the dynamic string structure to free.
 */

void freeString(DynamicString *dstr) {
    if (dstr->str != NULL) {
        free(dstr->str);
        dstr->str = NULL;
    }
    dstr->length = 0;
    dstr->capacity = 0;
}

/**
 * @brief states of the lexical analyzer´finite automat.
 */

typedef enum {
    // state start
    STATE_START,

    // state identifiers
    STATE_ID_KW,
    STATE_INT_LITERAL,
    STATE_DOUBLE,
    STATE_DOUBLE_FRACTION,

    // state annotation
    STATE_ANNOTATION,

    // state strings
    STATE_STR_START,
    STATE_STR_ESCAPE,

    // state operators
    STATE_ASSIGN,
    STATE_LESS_THAN,
    STATE_GREATER_THAN,
    STATE_NOT,

    // state logical operators
    STATE_AND,
    STATE_OR,

    // state comment
    STATE_COMMENT,
    STATE_LINE_COMMENT,
    STATE_BLOCK_COMMENT,
    STATE_BLOCK_COMMENT_END,

    // state indent
    STATE_INDENT,
} LexerState;

/**
 * @brief using function to find out if the string is keyword.
 * @param str string to check.
 * @return the exact token of keyword or TOKEN_IDENTIFIER.
 */

TokenType keywordCheck(const char *str) {
    if (strcmp(str, "do") == 0) {
        return TOKEN_KW_DO;
    } else if (strcmp(str, "Double") == 0) {
        return TOKEN_KW_DOUBLE;
    } else if (strcmp(str, "def") == 0) {
        return TOKEN_KW_DEF;
    } else if (strcmp(str, "if") == 0) {
        return TOKEN_KW_IF;
    } else if (strcmp(str, "import") == 0) {
        return TOKEN_KW_IMPORT;
    } else if (strcmp(str, "Int") == 0) {
        return TOKEN_KW_INT;
    } else if (strcmp(str, "String") == 0) {
        return TOKEN_KW_STRING;
    } else if (strcmp(str, "then") == 0) {
        return TOKEN_KW_THEN;
    } else if (strcmp(str, "Unit") == 0) {
        return TOKEN_KW_UNIT;
    } else if (strcmp(str, "else") == 0) {
        return TOKEN_KW_ELSE;
    } else if (strcmp(str, "while") == 0) {
        return TOKEN_KW_WHILE;
    } else if (strcmp(str, "return") == 0) {
        return TOKEN_KW_RETURN;
    } else if (strcmp(str, "var") == 0) {
        return TOKEN_KW_VAR;
    } else if (strcmp(str, "val") == 0) {
        return TOKEN_KW_VAL;
    } else if (strcmp(str, "Boolean") == 0) {
        return TOKEN_KW_BOOLEAN;
    } else if (strcmp(str, "case") == 0) {
        return TOKEN_KW_CASE;
    } else if (strcmp(str, "class") == 0) {
        return TOKEN_KW_CLASS;
    } else if (strcmp(str, "extension") == 0) {
        return TOKEN_KW_EXT;
    } else if (strcmp(str, "for") == 0) {
        return TOKEN_KW_FOR;
    } else if (strcmp(str, "List") == 0) {
        return TOKEN_KW_LIST;
    } else if (strcmp(str, "match") == 0) {
        return TOKEN_KW_MATCH;
    } else if (strcmp(str, "type") == 0) {
        return TOKEN_KW_TYPE;
    } else if (strcmp(str, "true") == 0) {
        return TOKEN_BOOL_LITERAL;
    } else {
        return TOKEN_IDENTIFIER;
    }
}

/**
 * @brief main function of lexical analyzer.
 * Function is reading characters from stdin character after character 
 * and using finite state machine (FSM) to connect them into offical tokens
 * of IFJ26 language. It is automatically skipping basic whitespace
 * characters. Also it internally manages occupancy levels (indent and dedent)
 * and state during interpolation.
 * @return token structure representing an identified token
 */

Token getToken() {
    static int indent_stack[100] = {0};
    static int indent_top = 0;
    static int pending_dedents = 0;
    static bool is_start_of_line = true;
    static int interpolated_state = 0;

    Token token;
    initToken(&token);

    DynamicString dstr;
    if (!initString(&dstr)) {
        exit(99);
    }

    LexerState state = STATE_START;

    if (interpolated_state == 1) {
        state = STATE_STR_START;
    }

    if (pending_dedents > 0) {
        pending_dedents--;
        token.type = TOKEN_DEDENT;
        return token;
    }

    while(true) {
        int c = fgetc(stdin);
        switch(state) {
            case STATE_START:
                if (c == EOF) {
                    if (indent_top > 0) {
                        indent_top--;
                        token.type = TOKEN_DEDENT;
                        ungetc(EOF, stdin);
                        freeString(&dstr);
                        return token;
                    }
                    token.type = TOKEN_EOF;
                    freeString(&dstr);
                    return token;
                }

                else if (c == '\n' || c == '\r') {
                    is_start_of_line = true;
                    token.type = TOKEN_EOL;
                    freeString(&dstr);
                    return token;
                }

                else if (c == ' ' && is_start_of_line) {
                    appendChar(&dstr, (char)c);
                    state = STATE_INDENT;
                }

                else if (c == ' ' || c == '\t') {
                    continue;
                }

                else {
                    is_start_of_line = false;

                    if (c >= '0' && c <= '9') {
                        appendChar(&dstr, (char)c);
                        state = STATE_INT_LITERAL;
                    }

                    else if ((c >= 'A' && c <= 'Z') || 
                    (c >= 'a' && c <= 'z') || (c == '_')) {
                        appendChar(&dstr, (char)c);
                        state = STATE_ID_KW;
                    }

                    else if (c == '+') {
                        token.type = TOKEN_PLUS;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == '-') {
                        token.type = TOKEN_MINUS;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == '*') {
                        token.type = TOKEN_MUL;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == '/') {
                        appendChar(&dstr, (char)c);
                        state = STATE_COMMENT;
                    }

                    else if (c == '=') {
                        appendChar(&dstr, (char)c);
                        state = STATE_ASSIGN;
                    }

                    else if (c == '<') {
                        appendChar(&dstr, (char)c);
                        state = STATE_LESS_THAN;
                    }

                    else if (c == '>') {
                        appendChar(&dstr, (char)c);
                        state = STATE_GREATER_THAN;
                    }

                    else if (c == '!') {
                        appendChar(&dstr, (char)c);
                        state = STATE_NOT;
                    }
                    
                    else if (c == '(') {
                        token.type = TOKEN_LPAREN;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == ')') {
                        token.type = TOKEN_RPAREN;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == ':') {
                        token.type = TOKEN_COLON;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == ';') {
                        token.type = TOKEN_SEMICOLON;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == ',') {
                        token.type = TOKEN_COMMA;
                        freeString(&dstr);
                        return token;
                    }

                    else if (c == '.') {
                        token.type = TOKEN_DOT;
                        freeString(&dstr);
                        return token;
                    } 
                    
                    else if (c == '"') {
                        state = STATE_STR_START;
                    }

                    else if (c == '&') {
                        state = STATE_AND;
                    }

                    else if (c == '|') {
                        state = STATE_OR;
                    }

                    else if (c == '@') {
                        appendChar(&dstr, (char)c);
                        state = STATE_ANNOTATION;
                    }

                    else if (c == '}') {
                        if (interpolated_state == 3) {
                            interpolated_state = 1;
                            token.type = TOKEN_STR_INTERP_EXPR_END;
                            freeString(&dstr);
                            return token;
                        } else {
                            exit(1);
                        }
                    }
                    break;
                }

            case STATE_ID_KW:
                if (c == '"' && dstr.length == 1 && dstr.str[0] == 's') {
                    token.type = TOKEN_STR_INTERP_QOUTE;
                    interpolated_state = 1;
                    freeString(&dstr);
                    return token;
                } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
                c == '_' || (c >= '0' && c <= '9')) {
                    appendChar(&dstr, (char)c);
                } else {
                    if (interpolated_state == 2) {
                        interpolated_state = 1;
                    }

                    if (strcmp(dstr.str, "true") == 0) {
                        token.type = TOKEN_BOOL_LITERAL;
                        token.attribute.boolValue = true;
                        freeString(&dstr);
                    } else if (strcmp(dstr.str, "false") == 0) {
                        token.type = TOKEN_BOOL_LITERAL;
                        token.attribute.boolValue = false;
                        freeString(&dstr);
                    } else {
                        TokenType kw_type = keywordCheck(dstr.str);
                        if (kw_type != TOKEN_IDENTIFIER) {
                            token.type = kw_type;
                            freeString(&dstr);
                        } else {
                            token.type = TOKEN_IDENTIFIER;
                            token.attribute.stringValue = dstr.str;
                        }
                    }
                    ungetc(c, stdin);
                    return token;
                }
                break;

            case STATE_INT_LITERAL:
                if (c >= '0' && c <= '9') {
                    appendChar(&dstr, (char)c);
                } else if (c == '_') {
                    continue;
                } else if (c == '.') {
                    appendChar(&dstr, (char)c);
                    state = STATE_DOUBLE;
                } else {
                    token.type = TOKEN_INT_LITERAL;
                    token.attribute.intValue = atoi(dstr.str);
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_DOUBLE:
                if (c >= '0' && c <= '9') {
                    appendChar(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                } else {
                    exit(1);
                }
                break;
            
            case STATE_DOUBLE_FRACTION:
                if (c >= '0' && c <= '9') {
                    appendChar(&dstr, (char)c);
                } else if (c == '_') {
                    continue;
                } else {
                    token.type = TOKEN_DOUBLE_LITERAL;
                    token.attribute.doubleValue = atof(dstr.str);
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;
            
            case STATE_ANNOTATION:
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
                    appendChar(&dstr, (char)c);
                } else {
                    if (strcmp(dstr.str, "@main") == 0) {
                        token.type = TOKEN_ANNOT_MAIN;
                    } else {
                        exit(1);
                    }
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_STR_START:
                if (c == '"') {
                    if (interpolated_state == 1) {
                        if (dstr.length > 0) {
                            token.type = TOKEN_STRING_LITERAL;
                            token.attribute.stringValue = dstr.str;
                            ungetc(c, stdin);
                            return token;
                        } else {
                            token.type = TOKEN_STR_INTERP_QOUTE;
                            interpolated_state = 0;
                            freeString(&dstr);
                            return token;
                        }
                    } else {
                        token.type = TOKEN_STRING_LITERAL;
                        token.attribute.stringValue = dstr.str;
                        return token;
                    }
                } else if (c == '\\') {
                    state = STATE_STR_ESCAPE;
                } else if (c == '$' && interpolated_state == 1) {
                    if (dstr.length > 0) {
                        token.type = TOKEN_STRING_LITERAL;
                        token.attribute.stringValue = dstr.str;
                        ungetc(c, stdin);
                        return token;
                    } else {
                        int next_c = fgetc(stdin);
                        if (next_c == '{') {
                            token.type = TOKEN_STR_INTERP_EXPR_START;
                            interpolated_state = 3;
                            freeString(&dstr);
                            return token;
                        } else if ((next_c >= 'a' && next_c <= 'z') || 
                        (next_c >= 'A' && next_c <= 'Z') || next_c == '_') {
                            token.type = TOKEN_STR_INTERP_VAR;
                            interpolated_state = 2;
                            ungetc(next_c, stdin);
                            freeString(&dstr);
                            return token;
                        } else {
                            exit(1);
                        }
                    }
                } else if (c == EOF || c == '\n') {
                    exit(1);
                } else {
                    appendChar(&dstr, (char)c);
                }
                break;

            case STATE_STR_ESCAPE:
                if (c == 'n') {
                    appendChar(&dstr, '\n');
                } else if (c == 't') {
                    appendChar(&dstr, '\t');
                } else if (c == '\\') {
                    appendChar(&dstr, '\\');
                } else if (c == '"') {
                    appendChar(&dstr, '"');
                } else {
                    exit(1);
                }
                state = STATE_STR_START;
                break;

            case STATE_ASSIGN:
                if (c == '=') {
                    token.type = TOKEN_EQ;
                    freeString(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_ASSIGN;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_LESS_THAN:
                if (c == '=') {
                    token.type = TOKEN_LTE;
                    freeString(&dstr);
                    return token;
                } else if (c == '-') {
                    token.type = TOKEN_LARROW;
                    freeString(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_LT;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_GREATER_THAN:
                if (c == '=') {
                    token.type = TOKEN_GTE;
                    freeString(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_GT;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_NOT:
                if (c == '=') {
                    token.type = TOKEN_NEQ;
                    freeString(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_NOT;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_AND:
                if (c == '&') {
                    token.type = TOKEN_AND;
                    freeString(&dstr);
                    return token;
                } else {
                    exit(1);
                }
                break;
            
            case STATE_OR:
                if (c == '|') {
                    token.type = TOKEN_OR;
                    freeString(&dstr);
                    return token;
                } else {
                    exit(1);
                }
                break;

            case STATE_COMMENT:
                if (c == '/') {
                    state = STATE_LINE_COMMENT;
                } else if (c == '*') {
                    state = STATE_BLOCK_COMMENT;
                } else {
                    token.type = TOKEN_DIV;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_LINE_COMMENT:
                if (c == '\n' || c == '\r' || c == EOF) {
                    ungetc(c, stdin);
                    state = STATE_START;
                } 
                break;

            case STATE_BLOCK_COMMENT:
                if (c == '*') {
                    state = STATE_BLOCK_COMMENT_END;
                } else if (c == EOF) {
                    token.type = TOKEN_EOF;
                    freeString(&dstr);
                    return token;
                }
                break;

            case STATE_BLOCK_COMMENT_END:
                if (c == '/') {
                    state = STATE_START;
                } else if (c == '*') {
                    state = STATE_BLOCK_COMMENT_END;
                } else {
                    state = STATE_BLOCK_COMMENT;
                }
                break;

            case STATE_INDENT:
                if (c == ' ') {
                    appendChar(&dstr, (char)c);
                } else {
                    int current_indent = dstr.length;
                    int previous_indent = indent_stack[indent_top];

                    ungetc(c, stdin);
                    freeString(&dstr);
                    is_start_of_line = false;

                    if (current_indent > previous_indent) {
                        indent_top++;
                        indent_stack[indent_top] = current_indent;
                        token.type = TOKEN_INDENT;
                        return token;
                    } else if (current_indent < previous_indent) {
                        while (indent_top > 0 && 
                        indent_stack[indent_top] > current_indent) {
                            indent_top--;
                            pending_dedents++;
                        }
                        if (indent_stack[indent_top] != current_indent) {
                            exit(1);
                        }
                        pending_dedents--;
                        token.type = TOKEN_DEDENT;
                        return token;
                    } else {
                        state = STATE_START;
                    }
                }
                break;
        }
    }
}