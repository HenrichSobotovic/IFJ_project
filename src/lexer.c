/**
 * @file lexer.c
 * @brief Implementation of the lexical analyzer.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 4.10.2026
 */

#include "lexer.h"
#include "error.h"
#include "token.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Initial capacity of a dynamic string (in bytes).
 */

#define INITIAL_CAPACITY 8

/**
 * @brief inicialization of empty dynamic string.
 * @param dstr pointer to the dynamic string structure to initialize.
 * @return true on success, false if malloc fails.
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
 * @return true on success, false if realloc fails.
 */

bool appendChar(DynamicString *dstr, char c) {
    if (dstr->length + 1 >= dstr->capacity) {
        int new_capacity;

        if (dstr->capacity != 0) {
            new_capacity = dstr->capacity * 2;
        } else {
            new_capacity = INITIAL_CAPACITY;
        }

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
 * @brief appends a character to the dynamic string and checks for success.
 * @param dstr pointer to the dynamic string structure.
 * @param c character to append.
 */

static void appendCharCheck(DynamicString *dstr, char c) {
    if (!appendChar(dstr, c)) {
        print_error(ERR_INTERNAL);
    }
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
 * @brief states of the lexical analyzer´s finite automat.
 */

typedef enum {
    // state start
    STATE_START,

    // state identifiers
    STATE_ID_KW,

    // all states connected to literals
    STATE_ZERO,
    STATE_DOT,
    STATE_INT,
    STATE_INT_UNDERSCORE,
    STATE_DOUBLE,
    STATE_DOUBLE_FRACTION,
    STATE_DOUBLE_FRACTION_UNDERSCORE,
    STATE_DOUBLE_EXPONENT,
    STATE_DOUBLE_EXPONENT_SIGN,
    STATE_DOUBLE_EXPONENT_DIGITS,
    STATE_DOUBLE_EXPONENT_DIGITS_UNDERSCORE,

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
    STATE_INDENT
} LexerState;

/**
 * @brief Structure pairs a keyword spelling with its token type.
 */

typedef struct {
    const char *name;
    TokenType type;
} Keyword;

/**
 * @brief Table of all keywords of the IFJ26 language.
 */

static const Keyword keywords[] = {
    {"do", TOKEN_KW_DO},         {"Double", TOKEN_KW_DOUBLE}, {"def", TOKEN_KW_DEF},
    {"if", TOKEN_KW_IF},         {"import", TOKEN_KW_IMPORT}, {"Int", TOKEN_KW_INT},
    {"String", TOKEN_KW_STRING}, {"then", TOKEN_KW_THEN},     {"Unit", TOKEN_KW_UNIT},
    {"else", TOKEN_KW_ELSE},     {"while", TOKEN_KW_WHILE},   {"return", TOKEN_KW_RETURN},
    {"var", TOKEN_KW_VAR},       {"val", TOKEN_KW_VAL},       {"Boolean", TOKEN_KW_BOOLEAN},
    {"case", TOKEN_KW_CASE},     {"class", TOKEN_KW_CLASS},   {"extension", TOKEN_KW_EXT},
    {"for", TOKEN_KW_FOR},       {"List", TOKEN_KW_LIST},     {"match", TOKEN_KW_MATCH},
    {"type", TOKEN_KW_TYPE}};

/**
 * @brief using function to find out if the given string is keyword.
 * @param str string to check.
 * @return token type of the matching keyword or TOKEN_IDENTIFIER if the string is not a keyword.
 */

TokenType keywordCheck(const char *str) {
    for (size_t idx = 0; idx < sizeof keywords / sizeof keywords[0]; idx++) {
        if (strcmp(str, keywords[idx].name) == 0) {
            return keywords[idx].type;
        }
    }
    return TOKEN_IDENTIFIER;
}

/**
 * @brief checks if the character is a digit.
 * @param c character to check.
 * @return true if c is a digit from 0 to 9, otherwise false.
 */

static bool is_digit(int c) {
    return (c >= '0' && c <= '9');
}

/**
 * @brief checks if the letter is a letter of the English alphabet.
 * @param c character to check.
 * @return true if c is a letter, otherwise false.
 */

static bool is_letter(int c) {
    return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

/**
 * @brief checks if the character can be a part of an identifier.
 * @param c character to check.
 * @return true if c is a letter, a digit or an underscore, otherwise false.
 */

static bool is_identificator_char(int c) {
    return (is_digit(c) || is_letter(c) || c == '_');
}

/**
 * @brief frees the dynamic string and ends the program with a lexical error.
 * @param dstr pointer to the dynamic string structure to free.
 */

static void lexical_error(DynamicString *dstr) {
    freeString(dstr);
    print_error(ERR_LEXICAL);
}

/**
 * @brief creates an integer literal token from the string and frees the string.
 * @param dstr pointer to the dynamic string with the number.
 * @param token token to fill.
 * @param c last read character, it is returned back to stdin.
 * @return token of type TOKEN_INT_LITERAL with the number value.
 */

static Token finished_int(DynamicString *dstr, Token token, int c) {
    token.type = TOKEN_INT_LITERAL;
    token.attribute.intValue = atoi(dstr->str);
    ungetc(c, stdin);
    freeString(dstr);
    return token;
}

/**
 * @brief creates a double literal token from the string and frees the string.
 * @param dstr pointer to the dynamic string with the number.
 * @param token token to fill.
 * @param c last read character, it is returned back to stdin.
 * @return token of type TOKEN_DOUBLE_LITERAL with the number value.
 */

static Token finished_double(DynamicString *dstr, Token token, int c) {
    token.type = TOKEN_DOUBLE_LITERAL;
    token.attribute.doubleValue = atof(dstr->str);
    ungetc(c, stdin);
    freeString(dstr);
    return token;
}

/**
 * @brief creates a double literal token after the suffix d or D and frees the string.
 * The next character after the suffix is checked, it must not be a part of an identifier.
 * @param dstr pointer to the dynamic string with the digits of the number.
 * @param token token to fill.
 * @return token of type TOKEN_INT_LITERAL with the number value.
 * lexical error if a letter, a digit or an underscore follows the suffix.
 */

static Token finished_double_with_suffix(DynamicString *dstr, Token token) {
    int next_c = getc(stdin);

    if (is_identificator_char(next_c)) {
        lexical_error(dstr);
    }

    ungetc(next_c, stdin);
    token.type = TOKEN_DOUBLE_LITERAL;
    token.attribute.doubleValue = atof(dstr->str);
    freeString(dstr);
    return token;
}


/**
 * @brief main function of lexical analyzer.
 * Function is reading characters from stdin character after character
 * and using finite state machine (FSM) to connect them into offical tokens
 * of IFJ26 language. It is automatically skipping basic whitespace
 * characters. Also it internally manages occupancy levels (indent and dedent)
 * and state during interpolation.
 * @return token structure representing an identified token.
 */

Token getToken(void) {
    static int indent_stack[100] = {0};
    static int indent_top = 0;
    static int pending_dedents = 0;
    static bool is_start_of_line = true;
    static int interpolated_state = 0;

    Token token;
    initToken(&token);

    DynamicString dstr;
    if (!initString(&dstr)) {
        exit(ERR_INTERNAL);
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

    while (true) {
        int c = fgetc(stdin);
        switch (state) {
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
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_INDENT;
                }

                else if (c == '\t' && is_start_of_line) {
                    freeString(&dstr);
                    print_error(ERR_LEXICAL);
                }

                else if (c == ' ' || c == '\t') {
                    continue;
                }

                else if (is_start_of_line && indent_top > 0) {
                    ungetc(c, stdin);
                    is_start_of_line = false;
                    while (indent_top > 0) {
                        indent_top--;
                        pending_dedents++;
                    }
                    pending_dedents--;
                    token.type = TOKEN_DEDENT;
                    freeString(&dstr);
                    return token;
                }

                else {
                    is_start_of_line = false;

                    if (c >= '1' && c <= '9') {
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_INT;
                    } 

                    else if (c == '0') {
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_ZERO;
                    }

                    else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c == '_')) {
                        appendCharCheck(&dstr, (char)c);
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
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_COMMENT;
                    }

                    else if (c == '=') {
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_ASSIGN;
                    }

                    else if (c == '<') {
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_LESS_THAN;
                    }

                    else if (c == '>') {
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_GREATER_THAN;
                    }

                    else if (c == '!') {
                        appendCharCheck(&dstr, (char)c);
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
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_DOT;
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
                        appendCharCheck(&dstr, (char)c);
                        state = STATE_ANNOTATION;
                    }

                    else if (c == '}') {
                        if (interpolated_state == 3) {
                            interpolated_state = 1;
                            token.type = TOKEN_STR_INTERP_EXPR_END;
                            freeString(&dstr);
                            return token;
                        } else {
                            freeString(&dstr);
                            print_error(ERR_LEXICAL);
                        }
                    }

                    else {
                        freeString(&dstr);
                        print_error(ERR_LEXICAL);
                    }
                }
                break;

            case STATE_ID_KW:
                if (c == '"' && dstr.length == 1 && dstr.str[0] == 's') {
                    token.type = TOKEN_STR_INTERP_QOUTE;
                    interpolated_state = 1;
                    freeString(&dstr);
                    return token;
                } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                           (c >= '0' && c <= '9')) {
                    appendCharCheck(&dstr, (char)c);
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

            case STATE_ZERO:
                if (c == '.') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE;
                } 
                
                else if (c == 'e' || c == 'E') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT;
                } 
                
                else if (c == 'd' || c == 'D') {
                    return finished_double_with_suffix(&dstr, token);
                } 
                
                else if (is_identificator_char(c)) {
                    lexical_error(&dstr);
                } 
                
                else {
                    return finished_int(&dstr, token, c);
                }
                
                break;

            case STATE_DOT:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                } 
                
                else {
                    token.type = TOKEN_DOT;
                    ungetc(c, stdin);
                    freeString(&dstr);
                    return token;
                }

                break;

            case STATE_INT:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                } 
                
                else if (c == '_') {
                    state = STATE_INT_UNDERSCORE;
                } 
                
                else if (c == '.') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE;
                } 
                
                else if (c == 'e' || c == 'E') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT;
                } 
                
                else if (c == 'd' || c == 'D') {
                    return finished_double_with_suffix(&dstr, token);
                } 
                
                else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
                    lexical_error(&dstr);
                } 
                
                else {
                    return finished_int(&dstr, token, c);
                }

                break;
            
            case STATE_INT_UNDERSCORE:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_INT;
                } 
                
                else {
                    lexical_error(&dstr);
                }

                break;

            case STATE_DOUBLE:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                } 
                
                else {
                    lexical_error(&dstr);
                }
                
                break;

            case STATE_DOUBLE_FRACTION:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                } 
                
                else if (c == '_') {
                    state = STATE_DOUBLE_FRACTION_UNDERSCORE;
                } 
                
                else if (c == 'e' || c == 'E') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT;
                } 
                
                else if (c == 'd' || c == 'D') {
                    return finished_double_with_suffix(&dstr, token);
                } 
                
                else if (is_letter(c)) {
                    lexical_error(&dstr);
                } 
                
                else {
                    return finished_double(&dstr, token, c);
                }

                break;

            case STATE_DOUBLE_FRACTION_UNDERSCORE:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                } 
                
                else {
                    lexical_error(&dstr);
                }

                break;

            case STATE_DOUBLE_EXPONENT:
                if (c == '+' || c == '-') {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_SIGN;
                } 
                
                else if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                } 
                
                else {
                    lexical_error(&dstr);
                }

                break;

            case STATE_DOUBLE_EXPONENT_SIGN:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                } 
                
                else {
                    lexical_error(&dstr);
                }

                break;

            case STATE_DOUBLE_EXPONENT_DIGITS:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                } 
                
                else if (c == '_') {
                    state = STATE_DOUBLE_EXPONENT_DIGITS_UNDERSCORE;
                } 
                
                else if (c == 'd' || c == 'D') {
                    return finished_double_with_suffix(&dstr, token);
                } 
                
                else if (is_letter(c)) {
                    lexical_error(&dstr);
                } 
                
                else {
                    return finished_double(&dstr, token, c);
                }

                break;

            case STATE_DOUBLE_EXPONENT_DIGITS_UNDERSCORE:
                if (is_digit(c)) {
                    appendCharCheck(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                } 
                
                else {
                    lexical_error(&dstr);
                }

                break;

            case STATE_ANNOTATION:
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
                    appendCharCheck(&dstr, (char)c);
                } else {
                    if (strcmp(dstr.str, "@main") == 0) {
                        token.type = TOKEN_ANNOT_MAIN;
                    } else {
                        print_error(ERR_LEXICAL);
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
                            print_error(ERR_LEXICAL);
                        }
                    }
                } else if (c == EOF || c == '\n') {
                    print_error(ERR_LEXICAL);
                } else {
                    appendCharCheck(&dstr, (char)c);
                }
                break;

            case STATE_STR_ESCAPE:
                if (c == 'n') {
                    appendCharCheck(&dstr, '\n');
                } else if (c == 't') {
                    appendCharCheck(&dstr, '\t');
                } else if (c == '\\') {
                    appendCharCheck(&dstr, '\\');
                } else if (c == '"') {
                    appendCharCheck(&dstr, '"');
                } else {
                    print_error(ERR_LEXICAL);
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
                    print_error(ERR_LEXICAL);
                }
                break;

            case STATE_OR:
                if (c == '|') {
                    token.type = TOKEN_OR;
                    freeString(&dstr);
                    return token;
                } else {
                    print_error(ERR_LEXICAL);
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
                    dstr.length = 0;
                    dstr.str[0] = '\0';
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
                    dstr.length = 0;
                    dstr.str[0] = '\0';
                    state = STATE_START;
                } else if (c == '*') {
                    state = STATE_BLOCK_COMMENT_END;
                } else {
                    state = STATE_BLOCK_COMMENT;
                }
                break;

            case STATE_INDENT:
                if (c == ' ') {
                    appendCharCheck(&dstr, (char)c);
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
                        while (indent_top > 0 && indent_stack[indent_top] > current_indent) {
                            indent_top--;
                            pending_dedents++;
                        }
                        if (indent_stack[indent_top] != current_indent) {
                            print_error(ERR_LEXICAL);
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