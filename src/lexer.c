/**
 * @file lexer.c
 * @brief Implementation of the lexical analyzer.
 *
 * @author Matej Sedliak (xsedlim00)
 * @date 4.10.2026
 */

#include "lexer.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "token.h"

/**
 * @brief Initial capacity of a dynamic string (in bytes).
 */
#define INITIAL_CAPACITY 8

/**
 * @brief initial capacity of the indentation stack.
 */
#define INITIAL_INDENT_CAPACITY 16

/**
 * @brief frees the indentation stack and resets it to the empty state.
 */
static void indent_free(void);

/**
 * @brief inicialization of empty dynamic string.
 * @param dstr pointer to the dynamic string structure to initialize.
 * @return true on success, false if malloc fails.
 */
static bool init_string(DynamicString *dstr) {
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
static bool append_char(DynamicString *dstr, char c) {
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
static void append_char_check(DynamicString *dstr, char c) {
    if (!append_char(dstr, c)) {
        print_error(ERR_INTERNAL);
    }
}

void free_string(DynamicString *dstr) {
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
    // initial state, handles whitespace, new lines, indentation and the first character of a token
    STATE_START,

    // identifier, keyword, true/false or the s prefix of an interpolated string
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

    // after '@', reads the letters and accepts only @main
    STATE_ANNOTATION,

    // content of a one-line string
    STATE_STR_START,
    // content of a multi-line string between """ and """
    STATE_STR_MULTI,
    // after '\', checks the escape sequence
    STATE_STR_ESCAPE,

    // all states connected to operators
    STATE_ASSIGN,
    STATE_LESS_THAN,
    STATE_GREATER_THAN,
    STATE_NOT,

    // all states connected to logical operators
    STATE_AND,
    STATE_OR,

    // all states connected to comments
    STATE_COMMENT,
    STATE_LINE_COMMENT,
    STATE_BLOCK_COMMENT,
    STATE_BLOCK_COMMENT_NEST,
    STATE_BLOCK_COMMENT_END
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

TokenType keyword_check(const char *str) {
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
 * @brief true when a dot after an integer literal belongs to member access and must be returned
 * as TOKEN_DOT in the next get_token() call.
 */
static bool pending_dot = false;

/**
 * @brief first character of a member name read after '.' following an integer literal, or EOF.
 */
static int saved_char = EOF;

/**
 * @brief frees the dynamic string and ends the program with a lexical error.
 * @param dstr pointer to the dynamic string structure to free.
 */
static void lexical_error(DynamicString *dstr) {
    pending_dot = false;
    saved_char = EOF;
    free_string(dstr);
    indent_free();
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
    token.attribute.int_value = atoi(dstr->str);
    ungetc(c, stdin);
    free_string(dstr);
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
    token.attribute.double_value = atof(dstr->str);
    ungetc(c, stdin);
    free_string(dstr);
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
    int next_c = fgetc(stdin);

    if (is_identificator_char(next_c)) {
        lexical_error(dstr);
    }

    ungetc(next_c, stdin);
    token.type = TOKEN_DOUBLE_LITERAL;
    token.attribute.double_value = atof(dstr->str);
    free_string(dstr);
    return token;
}

/**
 * @brief checks if the character after '/' starts a comment.
 * The next character is only peeked, it is returned back to stdin.
 * @return true if the next character is '/' or '*', otherwise false.
 */
static bool is_comment(void) {
    int next_c = fgetc(stdin);
    ungetc(next_c, stdin);
    return (next_c == '/' || next_c == '*');
}

/**
 * @brief stack of indentation levels, the top is the current level.
 */
static int *indent_stack = NULL;

/**
 * @brief allocated size of the indentation stack.
 */
static int indent_capacity = 0;

/**
 * @brief index of the top of the indentation stack, -1 if the stack is empty.
 */
static int indent_top = -1;

/**
 * @brief pushes a new indentation level on the stack and reallocs it if it is full.
 * @param level number of spaces of the new level.
 */
static void indent_push(int level) {
    static bool cleanup_registered = false;
    if (!cleanup_registered) {
        atexit(indent_free);
        cleanup_registered = true;
    }

    if (indent_top + 1 >= indent_capacity) {
        int new_capacity;
        if (indent_capacity == 0) {
            new_capacity = INITIAL_INDENT_CAPACITY;
        } else {
            new_capacity = indent_capacity * 2;
        }
        int *new_stack = (int *)realloc(indent_stack, new_capacity * sizeof(int));
        if (new_stack == NULL) {
            print_error(ERR_INTERNAL);
        }
        indent_stack = new_stack;
        indent_capacity = new_capacity;
    }
    indent_stack[++indent_top] = level;
}

/**
 * @brief gets the current indentation level.
 * @return number of spaces of the level on the top of the stack.
 */
static int indent_level(void) {
    return (indent_stack[indent_top]);
}

static void indent_free(void) {
    free(indent_stack);
    indent_stack = NULL;
    indent_capacity = 0;
    indent_top = -1;
}

/**
 * @brief checks that only whitespace follows on the line after a block comment with a new line.
 * Spaces and tabs are skipped, the first other character is returned back to stdin.
 * @return true if a new line or EOF follows, otherwise false.
 */
static bool rest_of_line_is_empty(void) {
    int c = fgetc(stdin);
    while (c == ' ' || c == '\t') {
        c = fgetc(stdin);
    }
    ungetc(c, stdin);
    return (c == '\n' || c == '\r' || c == EOF);
}

/**
 * @brief Increments the line counter on '\n', or on standalone '\r' not followed by '\n'.
 * @param c Current character read from stdin.
 * @param line Pointer to the current line counter.
 */
static void count_newline(int c, int *line) {
    if (c == '\n') {
        (*line)++;
    } else if (c == '\r') {
        int next_c = fgetc(stdin);
        if (next_c != EOF) {
            ungetc(next_c, stdin);
        }
        if (next_c != '\n') {
            (*line)++;
        }
    }
}

Token get_token(void) {
    // number of DEDENT tokens that still have to be returned
    static int pending_dedents = 0;

    // depth of nested parentheses, new lines inside them are ignored
    static int paren_depth = 0;
    static int line = 1;

    // true if no token was read yet on the current line (spaces count as indentation)
    static bool is_start_of_line = true;

    // state of string interpolation:
    // 0 - not inside an interpolated string
    // 1 - text part of s"..."
    // 2 - variable name after $ in s"..."
    // 3 - expression inside ${...} in s"..."
    // 4 - text part of s"""..."""
    // 5 - variable name after $ in s"""..."""
    // 6 - expression inside ${...} in s"""..."""
    // 7 - closing quote of s"""...""" will be returned in the next call
    static int interpolated_state = 0;

    // variables for comment sections
    int number_of_comment_levels = 0;
    bool comment_has_newline = false;
    int quote_count = 0;

    int line_indent = 0;
    bool tab_in_indent = false;
    bool comment_on_blank_line = false;
    bool comment_after_indent = false;

    // indentation of the first physical line of the current logical line
    static int logical_indent = 0;

    // true while the leading whitespace of a line inside parentheses is being measured
    static bool paren_line_start = false;

    // number of leading spaces of the current line inside parentheses
    static int paren_indent = 0;

    // true if the leading whitespace of the line inside parentheses contains a tab
    static bool paren_tab = false;

    Token token;
    init_token(&token);
    token.line = line;

    // dedent tokens waiting from the previous call are returned first
    if (pending_dedents > 0) {
        pending_dedents--;
        token.type = TOKEN_DEDENT;
        return token;
    }

    // dot token waiting after an integer literal followed by a member access
    if (pending_dot) {
        pending_dot = false;
        token.type = TOKEN_DOT;
        return token;
    }

    // text of a multi-line interpolated string was returned, now return its closing quote
    if (interpolated_state == 7) {
        interpolated_state = 0;
        token.type = TOKEN_STR_INTERP_QUOTE;
        return token;
    }

    DynamicString dstr;
    if (!init_string(&dstr)) {
        print_error(ERR_INTERNAL);
    }

    LexerState state = STATE_START;

    // the first call starts with indentation level 0
    if (indent_top < 0) {
        indent_push(0);
    }

    // continue in the string, the previous call stopped in the middle of an interpolated string
    if (interpolated_state == 1) {
        state = STATE_STR_START;
    } else if (interpolated_state == 4) {
        state = STATE_STR_MULTI;
    }

    while (true) {
        int c;
        if (saved_char != EOF) {
            c = saved_char;
            saved_char = EOF;
        } else {
            c = fgetc(stdin);
        }
        token.line = line;
        switch (state) {
            // Initial state. Skips whitespace, handles new lines, EOF and indentation
            // (INDENT/DEDENT), and by the first character of a token it chooses the next state or
            // returns a token.
            case STATE_START:
                if (c == EOF) {
                    if (!is_start_of_line) {
                        is_start_of_line = true;
                        token.type = TOKEN_EOL;
                        free_string(&dstr);
                        return token;
                    }
                    if (indent_top > 0) {
                        indent_top--;
                        token.type = TOKEN_DEDENT;
                        free_string(&dstr);
                        return token;
                    }
                    token.type = TOKEN_EOF;
                    token.line = line;
                    free_string(&dstr);
                    indent_free();
                    pending_dot = false;
                    saved_char = EOF;
                    paren_depth = 0;
                    paren_line_start = false;
                    line = 1;
                    return token;
                }

                else if (c == '\n' || c == '\r') {
                    if (paren_depth > 0) {
                        count_newline(c, &line);
                        paren_line_start = true;
                        paren_indent = 0;
                        paren_tab = false;
                        comment_after_indent = false;
                        continue;
                    }

                    if (is_start_of_line) {
                        token.line = line;
                        count_newline(c, &line);
                        line_indent = 0;
                        tab_in_indent = false;
                        comment_after_indent = false;
                        continue;
                    }

                    is_start_of_line = true;
                    token.type = TOKEN_EOL;
                    token.line = line;
                    count_newline(c, &line);
                    free_string(&dstr);
                    return token;
                }

                else if (paren_line_start && !comment_after_indent && c == ' ') {
                    paren_indent++;
                }

                else if (paren_line_start && !comment_after_indent && c == '\t') {
                    paren_tab = true;
                }

                else if (paren_line_start && (c == ' ' || c == '\t')) {
                    continue;
                }

                else if (paren_line_start && c == '/' && is_comment()) {
                    comment_after_indent = true;
                    append_char_check(&dstr, (char)c);
                    state = STATE_COMMENT;
                }

                else if (paren_line_start) {
                    paren_line_start = false;
                    comment_after_indent = false;
                    if (paren_tab || (paren_indent <= logical_indent)) {
                        lexical_error(&dstr);
                    }
                    ungetc(c, stdin);
                }

                else if (c == ' ' && is_start_of_line && !comment_after_indent) {
                    line_indent++;
                }

                else if (c == '\t' && is_start_of_line && !comment_after_indent) {
                    tab_in_indent = true;
                }

                else if (c == ' ' || c == '\t') {
                    continue;
                }

                else if (c == '/' && is_start_of_line && is_comment()) {
                    comment_after_indent = true;
                    append_char_check(&dstr, (char)c);
                    state = STATE_COMMENT;
                }

                else if (is_start_of_line) {
                    ungetc(c, stdin);
                    is_start_of_line = false;
                    logical_indent = line_indent;

                    if (tab_in_indent) {
                        lexical_error(&dstr);
                    }

                    int previous_indent = indent_level();
                    if (line_indent > previous_indent) {
                        indent_push(line_indent);
                        token.type = TOKEN_INDENT;
                        free_string(&dstr);
                        return token;
                    } else if (line_indent < previous_indent) {
                        while (indent_top > 0 && indent_stack[indent_top] > line_indent) {
                            indent_top--;
                            pending_dedents++;
                        }
                        if (indent_stack[indent_top] != line_indent) {
                            lexical_error(&dstr);
                        }
                        pending_dedents--;
                        token.type = TOKEN_DEDENT;
                        free_string(&dstr);
                        return token;
                    }
                }

                else {
                    is_start_of_line = false;

                    if (c >= '1' && c <= '9') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_INT;
                    }

                    else if (c == '0') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_ZERO;
                    }

                    else if (is_letter(c) || (c == '_')) {
                        append_char_check(&dstr, (char)c);
                        state = STATE_ID_KW;
                    }

                    else if (c == '+') {
                        token.type = TOKEN_PLUS;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == '-') {
                        token.type = TOKEN_MINUS;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == '*') {
                        token.type = TOKEN_MUL;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == '/') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_COMMENT;
                    }

                    else if (c == '=') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_ASSIGN;
                    }

                    else if (c == '<') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_LESS_THAN;
                    }

                    else if (c == '>') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_GREATER_THAN;
                    }

                    else if (c == '!') {
                        append_char_check(&dstr, (char)c);
                        state = STATE_NOT;
                    }

                    else if (c == '(') {
                        paren_depth++;
                        token.type = TOKEN_LPAREN;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == ')') {
                        if (paren_depth > 0) {
                            paren_depth--;
                        }
                        token.type = TOKEN_RPAREN;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == ':') {
                        token.type = TOKEN_COLON;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == ';') {
                        token.type = TOKEN_SEMICOLON;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == ',') {
                        token.type = TOKEN_COMMA;
                        free_string(&dstr);
                        return token;
                    }

                    else if (c == '.') {
                        append_char_check(&dstr, (char)c);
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
                        append_char_check(&dstr, (char)c);
                        state = STATE_ANNOTATION;
                    }

                    else if (c == '}') {
                        if (interpolated_state == 3) {
                            interpolated_state = 1;
                            token.type = TOKEN_STR_INTERP_EXPR_END;
                            free_string(&dstr);
                            return token;
                        } else if (interpolated_state == 6) {
                            interpolated_state = 4;
                            token.type = TOKEN_STR_INTERP_EXPR_END;
                            free_string(&dstr);
                            return token;
                        } else {
                            lexical_error(&dstr);
                        }
                    }

                    else {
                        lexical_error(&dstr);
                    }
                }
                break;

            // Reads the name of an identifier. Ends on the first character which is not a letter,
            // digit or '_' and returns a keyword, true/false literal or an identifier. A lone '_'
            // is an error. The prefix "s" directly followed by '"' starts an interpolated string.
            case STATE_ID_KW:
                if (c == '"' && dstr.length == 1 && dstr.str[0] == 's' && interpolated_state != 2 &&
                    interpolated_state != 5) {
                    token.type = TOKEN_STR_INTERP_QUOTE;
                    interpolated_state = 1;
                    free_string(&dstr);
                    return token;
                } else if (is_identificator_char(c)) {
                    append_char_check(&dstr, (char)c);
                } else {
                    if (interpolated_state == 2) {
                        interpolated_state = 1;
                    } else if (interpolated_state == 5) {
                        interpolated_state = 4;
                    }

                    if (strcmp(dstr.str, "true") == 0) {
                        token.type = TOKEN_BOOL_LITERAL;
                        token.attribute.bool_value = true;
                        free_string(&dstr);
                    } else if (strcmp(dstr.str, "false") == 0) {
                        token.type = TOKEN_BOOL_LITERAL;
                        token.attribute.bool_value = false;
                        free_string(&dstr);
                    } else {
                        TokenType kw_type = keyword_check(dstr.str);
                        if (kw_type != TOKEN_IDENTIFIER) {
                            token.type = kw_type;
                            free_string(&dstr);
                        } else {
                            if (strcmp(dstr.str, "_") == 0) {
                                lexical_error(&dstr);
                            } else {
                                token.type = TOKEN_IDENTIFIER;
                                token.attribute.string_value = dstr.str;
                            }
                        }
                    }
                    ungetc(c, stdin);
                    return token;
                }
                break;

            // A number starting with 0. Only 0, 0.x, 0e and 0d are allowed (no leading zeros).
            // Any other letter, digit or '_' is a lexical error.
            case STATE_ZERO:
                if (c == '.') {
                    int next_c = fgetc(stdin);
                    if (is_digit(next_c)) {
                        append_char_check(&dstr, '.');
                        append_char_check(&dstr, (char)next_c);
                        state = STATE_DOUBLE_FRACTION;
                    } else if (is_letter(next_c)) {
                        int after_c = fgetc(stdin);
                        if (after_c != EOF) {
                            ungetc(after_c, stdin);
                        }
                        bool bad_double_suffix =
                            ((next_c == 'd' || next_c == 'D') && !is_identificator_char(after_c)) ||
                            ((next_c == 'e' || next_c == 'E') &&
                             (is_digit(after_c) || after_c == '+' || after_c == '-'));
                        if (bad_double_suffix) {
                            lexical_error(&dstr);
                        }
                        pending_dot = true;
                        saved_char = next_c;
                        token.type = TOKEN_INT_LITERAL;
                        token.attribute.int_value = atoi(dstr.str);
                        free_string(&dstr);
                        return token;
                    } else {
                        lexical_error(&dstr);
                    }
                }

                else if (c == 'e' || c == 'E') {
                    append_char_check(&dstr, (char)c);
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

            // After '.'. A digit starts a double (.5), otherwise it is TOKEN_DOT.
            case STATE_DOT:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                }

                else {
                    token.type = TOKEN_DOT;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }

                break;

            // Digits of an integer. '_' can be used as a separator, '.' or e/E turns it into a
            // double, d/D is a double suffix. A letter right after the number is a lexical error.
            case STATE_INT:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                }

                else if (c == '_') {
                    state = STATE_INT_UNDERSCORE;
                }

                else if (c == '.') {
                    int next_c = fgetc(stdin);
                    if (is_digit(next_c)) {
                        append_char_check(&dstr, '.');
                        append_char_check(&dstr, (char)next_c);
                        state = STATE_DOUBLE_FRACTION;
                    } else if (is_letter(next_c)) {
                        int after_c = fgetc(stdin);
                        if (after_c != EOF) {
                            ungetc(after_c, stdin);
                        }
                        bool bad_double_suffix =
                            ((next_c == 'd' || next_c == 'D') && !is_identificator_char(after_c)) ||
                            ((next_c == 'e' || next_c == 'E') &&
                             (is_digit(after_c) || after_c == '+' || after_c == '-'));
                        if (bad_double_suffix) {
                            lexical_error(&dstr);
                        }
                        pending_dot = true;
                        saved_char = next_c;
                        token.type = TOKEN_INT_LITERAL;
                        token.attribute.int_value = atoi(dstr.str);
                        free_string(&dstr);
                        return token;
                    } else {
                        lexical_error(&dstr);
                    }
                }

                else if (c == 'e' || c == 'E') {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT;
                }

                else if (c == 'd' || c == 'D') {
                    return finished_double_with_suffix(&dstr, token);
                }

                else if (is_letter(c)) {
                    lexical_error(&dstr);
                }

                else {
                    return finished_int(&dstr, token, c);
                }

                break;

            // After '_' in an integer, a digit must follow.
            case STATE_INT_UNDERSCORE:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_INT;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // After the decimal point, at least one digit must follow (1. is not valid).
            case STATE_DOUBLE:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // Digits of the fractional part. Can continue with '_', an exponent or a suffix d/D.
            case STATE_DOUBLE_FRACTION:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                }

                else if (c == '_') {
                    state = STATE_DOUBLE_FRACTION_UNDERSCORE;
                }

                else if (c == 'e' || c == 'E') {
                    append_char_check(&dstr, (char)c);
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

            // After '_' in the fractional part, a digit must follow.
            case STATE_DOUBLE_FRACTION_UNDERSCORE:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_FRACTION;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // After e or E. A sign or a digit must follow.
            case STATE_DOUBLE_EXPONENT:
                if (c == '+' || c == '-') {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_SIGN;
                }

                else if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // After the sign of the exponent, a digit must follow.
            case STATE_DOUBLE_EXPONENT_SIGN:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // Digits of the exponent. Can continue with '_' or a suffix d/D, otherwise the double
            // ends.
            case STATE_DOUBLE_EXPONENT_DIGITS:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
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

            // After '_' in the exponent, a digit must follow.
            case STATE_DOUBLE_EXPONENT_DIGITS_UNDERSCORE:
                if (is_digit(c)) {
                    append_char_check(&dstr, (char)c);
                    state = STATE_DOUBLE_EXPONENT_DIGITS;
                }

                else {
                    lexical_error(&dstr);
                }

                break;

            // After '@'. Reads the letters and accepts only @main, anything else is a lexical
            // error.
            case STATE_ANNOTATION:
                if (is_identificator_char(c)) {
                    append_char_check(&dstr, (char)c);
                } else {
                    if (strcmp(dstr.str, "@main") == 0) {
                        token.type = TOKEN_ANNOT_MAIN;
                    } else {
                        lexical_error(&dstr);
                    }
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // Content of a one-line string and of the text parts of an interpolated string.
            // '"' ends the string (or starts """ if it follows right after the opening quote),
            // '\' starts an escape sequence, '$' in an interpolated string starts $id, ${expr} or
            // $$. A new line or EOF inside the string is a lexical error.
            case STATE_STR_START:
                if (c == '"') {
                    if (dstr.length == 0) {
                        int next_c = fgetc(stdin);
                        if (next_c == '"') {
                            quote_count = 0;

                            if (interpolated_state == 1) {
                                interpolated_state = 4;
                            }

                            state = STATE_STR_MULTI;
                            break;
                        }
                        ungetc(next_c, stdin);
                    }

                    if (interpolated_state == 1) {
                        if (dstr.length > 0) {
                            token.type = TOKEN_STRING_LITERAL;
                            token.attribute.string_value = dstr.str;
                            ungetc(c, stdin);
                            return token;
                        }
                        token.type = TOKEN_STR_INTERP_QUOTE;
                        interpolated_state = 0;
                        free_string(&dstr);
                        return token;
                    }
                    token.type = TOKEN_STRING_LITERAL;
                    token.attribute.string_value = dstr.str;
                    return token;
                } else if (c == '\\') {
                    state = STATE_STR_ESCAPE;
                } else if (c == '$' && interpolated_state == 1) {
                    if (dstr.length > 0) {
                        token.type = TOKEN_STRING_LITERAL;
                        token.attribute.string_value = dstr.str;
                        ungetc(c, stdin);
                        return token;
                    } else {
                        int next_c = fgetc(stdin);
                        if (next_c == '$') {
                            append_char_check(&dstr, '$');
                        } else if (next_c == '{') {
                            token.type = TOKEN_STR_INTERP_EXPR_START;
                            interpolated_state = 3;
                            free_string(&dstr);
                            return token;
                        } else if (is_letter(next_c) || next_c == '_') {
                            token.type = TOKEN_STR_INTERP_VAR;
                            interpolated_state = 2;
                            ungetc(next_c, stdin);
                            free_string(&dstr);
                            return token;
                        } else {
                            lexical_error(&dstr);
                        }
                    }
                } else if (c == EOF || c == '\n' || c == '\r') {
                    count_newline(c, &line);
                    lexical_error(&dstr);
                } else {
                    append_char_check(&dstr, (char)c);
                }
                break;

            // Content of a multi-line string between """ and """. Counts the quotes in a row,
            // three of them end the string. One or two quotes are a part of the text.
            // Escape sequences are not evaluated. In an interpolated string '$' works as in
            // STATE_STR_START.
            case STATE_STR_MULTI:
                if (c == '"') {
                    quote_count++;
                    if (quote_count == 3) {
                        if (interpolated_state == 4) {
                            if (dstr.length > 0) {
                                interpolated_state = 7;
                                token.type = TOKEN_STRING_LITERAL;
                                token.attribute.string_value = dstr.str;
                                return token;
                            }
                            interpolated_state = 0;
                            token.type = TOKEN_STR_INTERP_QUOTE;
                            free_string(&dstr);
                            return token;
                        }
                        token.type = TOKEN_STRING_LITERAL;
                        token.attribute.string_value = dstr.str;
                        return token;
                    }
                } else if (c == EOF) {
                    lexical_error(&dstr);
                } else if (c == '$' && interpolated_state == 4) {
                    while (quote_count > 0) {
                        append_char_check(&dstr, '"');
                        quote_count--;
                    }

                    if (dstr.length > 0) {
                        token.type = TOKEN_STRING_LITERAL;
                        token.attribute.string_value = dstr.str;
                        ungetc(c, stdin);
                        return token;
                    } else {
                        int next_c = fgetc(stdin);
                        if (next_c == '$') {
                            append_char_check(&dstr, '$');
                        } else if (is_letter(next_c) || next_c == '_') {
                            token.type = TOKEN_STR_INTERP_VAR;
                            interpolated_state = 5;
                            ungetc(next_c, stdin);
                            free_string(&dstr);
                            return token;
                        } else if (next_c == '{') {
                            token.type = TOKEN_STR_INTERP_EXPR_START;
                            interpolated_state = 6;
                            free_string(&dstr);
                            return token;
                        } else {
                            lexical_error(&dstr);
                        }
                    }
                } else {
                    while (quote_count > 0) {
                        append_char_check(&dstr, '"');
                        quote_count--;
                    }
                    count_newline(c, &line);
                    append_char_check(&dstr, (char)c);
                }
                break;

            // After '\' in a one-line string. Accepts \n, \r, \t, \\ and \", anything else is an
            // error.
            case STATE_STR_ESCAPE:
                if (c == 'n') {
                    append_char_check(&dstr, '\n');
                } else if (c == 'r') {
                    append_char_check(&dstr, '\r');
                } else if (c == 't') {
                    append_char_check(&dstr, '\t');
                } else if (c == '\\') {
                    append_char_check(&dstr, '\\');
                } else if (c == '"') {
                    append_char_check(&dstr, '"');
                } else {
                    lexical_error(&dstr);
                }
                state = STATE_STR_START;
                break;

            // After '='. Next '=' makes ==, otherwise it is the assignment.
            case STATE_ASSIGN:
                if (c == '=') {
                    token.type = TOKEN_EQ;
                    free_string(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_ASSIGN;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // After '<'. Next '=' makes <=, '-' makes <-, otherwise it is <.
            case STATE_LESS_THAN:
                if (c == '=') {
                    token.type = TOKEN_LTE;
                    free_string(&dstr);
                    return token;
                } else if (c == '-') {
                    token.type = TOKEN_LARROW;
                    free_string(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_LT;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // After '>'. Next '=' makes >=, otherwise it is >.
            case STATE_GREATER_THAN:
                if (c == '=') {
                    token.type = TOKEN_GTE;
                    free_string(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_GT;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // After '!'. Next '=' makes !=, otherwise it is the negation.
            case STATE_NOT:
                if (c == '=') {
                    token.type = TOKEN_NEQ;
                    free_string(&dstr);
                    return token;
                } else {
                    token.type = TOKEN_NOT;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // After the first '&'. The second '&' must follow, otherwise it is a lexical error.
            case STATE_AND:
                if (c == '&') {
                    token.type = TOKEN_AND;
                    free_string(&dstr);
                    return token;
                } else {
                    lexical_error(&dstr);
                }
                break;

            // After the first '|'. The second '|' must follow, otherwise it is a lexical error.
            case STATE_OR:
                if (c == '|') {
                    token.type = TOKEN_OR;
                    free_string(&dstr);
                    return token;
                } else {
                    lexical_error(&dstr);
                }
                break;

            // After '/'. Next '/' starts a line comment, '*' starts a block comment,
            // otherwise it is the division.
            case STATE_COMMENT:
                if (c == '/') {
                    state = STATE_LINE_COMMENT;
                } else if (c == '*') {
                    number_of_comment_levels = 1;
                    comment_has_newline = false;
                    comment_on_blank_line = is_start_of_line;
                    state = STATE_BLOCK_COMMENT;
                } else {
                    token.type = TOKEN_DIV;
                    ungetc(c, stdin);
                    free_string(&dstr);
                    return token;
                }
                break;

            // Skips everything until the end of the line. The new line is returned back,
            // so STATE_START handles it as the end of the line.
            case STATE_LINE_COMMENT:
                if (c == '\n' || c == '\r' || c == EOF) {
                    ungetc(c, stdin);
                    dstr.length = 0;
                    dstr.str[0] = '\0';
                    state = STATE_START;
                }
                break;

            // Inside a block comment. Skips characters and remembers if the comment contains a new
            // line.
            // '*' can be the start of the end, '/' can be the start of a nested comment. EOF is an
            // error.
            case STATE_BLOCK_COMMENT:
                if (c == '*') {
                    state = STATE_BLOCK_COMMENT_END;
                } else if (c == '/') {
                    state = STATE_BLOCK_COMMENT_NEST;
                } else if (c == '\n' || c == '\r') {
                    count_newline(c, &line);
                    comment_has_newline = true;
                } else if (c == EOF) {
                    lexical_error(&dstr);
                }
                break;

            // After '/' inside a block comment. '*' opens a nested comment (level + 1).
            case STATE_BLOCK_COMMENT_NEST:
                if (c == '*') {
                    number_of_comment_levels++;
                    state = STATE_BLOCK_COMMENT;
                } else if (c == '/') {
                    state = STATE_BLOCK_COMMENT_NEST;
                } else if (c == EOF) {
                    lexical_error(&dstr);
                } else {
                    if (c == '\n' || c == '\r') {
                        count_newline(c, &line);
                        comment_has_newline = true;
                    }
                    state = STATE_BLOCK_COMMENT;
                }
                break;

            // After '*' inside a block comment. '/' closes one level of the comment.
            // If it was the last level and the comment contained a new line (outside of
            // parentheses), it acts as the end of the line, on a blank line it only resets the
            // indentation. Without a new line it acts as a whitespace.
            case STATE_BLOCK_COMMENT_END:
                if (c == '/') {
                    number_of_comment_levels--;
                    if (number_of_comment_levels == 0) {
                        dstr.length = 0;
                        dstr.str[0] = '\0';
                        if (comment_has_newline && paren_depth == 0) {
                            if (!rest_of_line_is_empty()) {
                                lexical_error(&dstr);
                            }

                            is_start_of_line = true;
                            if (comment_on_blank_line) {
                                line_indent = 0;
                                tab_in_indent = false;
                                comment_after_indent = false;
                                state = STATE_START;
                            } else {
                                token.type = TOKEN_EOL;
                                free_string(&dstr);
                                return token;
                            }
                        } else if (comment_has_newline && paren_depth > 0) {
                            paren_line_start = true;
                            paren_indent = 0;
                            paren_tab = false;
                            comment_after_indent = false;
                            state = STATE_START;
                        } else {
                            state = STATE_START;
                        }
                    } else {
                        state = STATE_BLOCK_COMMENT;
                    }
                } else if (c == '*') {
                    state = STATE_BLOCK_COMMENT_END;
                } else if (c == EOF) {
                    lexical_error(&dstr);
                } else {
                    if (c == '\n' || c == '\r') {
                        count_newline(c, &line);
                        comment_has_newline = true;
                    }
                    state = STATE_BLOCK_COMMENT;
                }
                break;
        }
    }
}