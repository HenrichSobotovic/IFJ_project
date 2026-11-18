/**
 * @file test_lexer.c
 * @brief Unit tests for the lexical analyzer (lexer.c / token.c) according to the IFJ26 spec.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/error.h"
#include "../src/lexer.h"
#include "../src/token.h"

#define TEST_FAIL_EXIT 101
#define VALGRIND_ERROR_EXIT 42

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;
static bool valgrind_error_seen = false;

static void record_pass(const char *name) {
    tests_run++;
    tests_passed++;
    printf("  [PASS] %s\n", name);
}

static void record_fail(const char *name, const char *detail) {
    tests_run++;
    tests_failed++;
    if (getenv("IFJ_VALGRIND_SUBPROCESS") == NULL || valgrind_error_seen) {
        fprintf(stderr, "  [FAIL] %s: %s\n", name, detail);
    }
}

#define ASSERT_DIRECT(cond, name, msg) \
    do {                               \
        if (cond) {                    \
            record_pass(name);         \
        } else {                       \
            record_fail(name, msg);    \
        }                              \
    } while (0)

#define CHILD_ASSERT(cond, msg)                                                           \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            fprintf(stderr, "Assertion failed [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
            exit(TEST_FAIL_EXIT);                                                         \
        }                                                                                 \
    } while (0)

#define CHILD_ASSERTF(cond, fmt, ...)                                                  \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            fprintf(stderr, "Assertion failed [%s:%d]: " fmt "\n", __FILE__, __LINE__, \
                    __VA_ARGS__);                                                      \
            exit(TEST_FAIL_EXIT);                                                      \
        }                                                                              \
    } while (0)

/* ========================================================================= */
/*                         STDIN / FORK TEST HARNESS                         */
/* ========================================================================= */

typedef void (*LexerChildFn)(void);

static bool setup_stdin_from_string(const char *input) {
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        return false;
    }

    size_t len = strlen(input);
    size_t written = 0;
    while (written < len) {
        ssize_t w = write(pipefd[1], input + written, len - written);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(pipefd[0]);
            close(pipefd[1]);
            return false;
        }
        written += (size_t)w;
    }
    close(pipefd[1]);

    if (dup2(pipefd[0], STDIN_FILENO) < 0) {
        close(pipefd[0]);
        return false;
    }
    close(pipefd[0]);

    clearerr(stdin);
    setvbuf(stdin, NULL, _IONBF, 0);
    return true;
}

static void run_lexer_ok_fn(const char *name, const char *input, LexerChildFn fn) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        if (!setup_stdin_from_string(input)) {
            exit(TEST_FAIL_EXIT);
        }
        fn();
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "child exited with code %d (expected 0)", WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

static void run_lexer_error(const char *name, const char *input, int expected_error) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        if (!setup_stdin_from_string(input)) {
            exit(TEST_FAIL_EXIT);
        }
        for (;;) {
            Token tok = get_token();
            TokenType type = tok.type;
            free_token(&tok);
            if (type == TOKEN_EOF) {
                break;
            }
        }
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == expected_error) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "expected exit %d, got %d", expected_error, WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

typedef struct {
    TokenType type;
    const char *str_val;
    int int_val;
    double double_val;
    bool bool_val;
    int line;
} ExpectedToken;

static void verify_token_stream(const char *name, const char *input, const ExpectedToken *expected,
                                size_t count, bool check_lines) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        if (!setup_stdin_from_string(input)) {
            exit(TEST_FAIL_EXIT);
        }
        for (size_t i = 0; i < count; i++) {
            Token tok = get_token();
            CHILD_ASSERTF(tok.type == expected[i].type, "token[%zu]: expected %s, got %s (line %d)",
                          i, token_type_to_string(expected[i].type), token_type_to_string(tok.type),
                          tok.line);
            if (check_lines) {
                CHILD_ASSERTF(tok.line == expected[i].line,
                              "token[%zu] (%s): expected line %d, got %d", i,
                              token_type_to_string(tok.type), expected[i].line, tok.line);
            }
            if ((tok.type == TOKEN_IDENTIFIER || tok.type == TOKEN_STRING_LITERAL) &&
                expected[i].str_val != NULL) {
                CHILD_ASSERTF(tok.attribute.string_value != NULL &&
                                  strcmp(tok.attribute.string_value, expected[i].str_val) == 0,
                              "token[%zu]: expected string '%s', got '%s'", i, expected[i].str_val,
                              tok.attribute.string_value ? tok.attribute.string_value : "(null)");
            } else if (tok.type == TOKEN_INT_LITERAL) {
                CHILD_ASSERTF(tok.attribute.int_value == expected[i].int_val,
                              "token[%zu]: expected int %d, got %d", i, expected[i].int_val,
                              tok.attribute.int_value);
            } else if (tok.type == TOKEN_DOUBLE_LITERAL) {
                CHILD_ASSERTF(fabs(tok.attribute.double_value - expected[i].double_val) < 1e-9,
                              "token[%zu]: expected double %g, got %g", i, expected[i].double_val,
                              tok.attribute.double_value);
            } else if (tok.type == TOKEN_BOOL_LITERAL) {
                CHILD_ASSERTF(tok.attribute.bool_value == expected[i].bool_val,
                              "token[%zu]: expected bool %d, got %d", i, expected[i].bool_val,
                              tok.attribute.bool_value);
            }
            free_token(&tok);
        }
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "child exited with code %d (expected 0)", WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

/* ========================================================================= */
/*                  1. TOKEN MANAGEMENT & HELPER FUNCTIONS                   */
/* ========================================================================= */

static void test_token_and_lexer_helpers(void) {
    printf("\n=== 1. Token Management & Lexer Helper Functions ===\n");

    Token tok;
    tok.type = TOKEN_INT_LITERAL;
    tok.attribute.int_value = 99;
    tok.line = 42;
    init_token(&tok);
    ASSERT_DIRECT(tok.type == TOKEN_EOF && tok.attribute.string_value == NULL && tok.line == 0,
                  "init_token_resets_fields", "init_token did not reset all fields");

    // free_token on heap-allocated identifier, string literal, non-string, and NULL
    Token id_tok;
    init_token(&id_tok);
    id_tok.type = TOKEN_IDENTIFIER;
    id_tok.attribute.string_value = malloc(16);
    strcpy(id_tok.attribute.string_value, "myVar");
    free_token(&id_tok);
    ASSERT_DIRECT(id_tok.attribute.string_value == NULL, "free_token_identifier",
                  "free_token did not NULL identifier string");

    Token str_tok;
    init_token(&str_tok);
    str_tok.type = TOKEN_STRING_LITERAL;
    str_tok.attribute.string_value = malloc(16);
    strcpy(str_tok.attribute.string_value, "hello");
    free_token(&str_tok);
    ASSERT_DIRECT(str_tok.attribute.string_value == NULL, "free_token_string_literal",
                  "free_token did not NULL string literal");

    Token num_tok;
    init_token(&num_tok);
    num_tok.type = TOKEN_INT_LITERAL;
    num_tok.attribute.int_value = 123;
    free_token(&num_tok);
    free_token(NULL);
    ASSERT_DIRECT(num_tok.attribute.int_value == 123, "free_token_non_string_and_null",
                  "free_token modified non-string token or failed on NULL");

    // free_string on DynamicString
    DynamicString ds;
    ds.str = malloc(10);
    strcpy(ds.str, "abc");
    ds.length = 3;
    ds.capacity = 10;
    free_string(&ds);
    ASSERT_DIRECT(ds.str == NULL && ds.length == 0 && ds.capacity == 0, "free_string_resets_dstr",
                  "free_string did not reset DynamicString fields");
    free_string(&ds);  // second free must be safe

    // token_type_to_string coverage
    bool tok_str_ok =
        strcmp(token_type_to_string(TOKEN_KW_DEF), "TOKEN_KW_DEF") == 0 &&
        strcmp(token_type_to_string(TOKEN_KW_IMPORT), "TOKEN_KW_IMPORT") == 0 &&
        strcmp(token_type_to_string(TOKEN_KW_EXT), "TOKEN_KW_EXT") == 0 &&
        strcmp(token_type_to_string(TOKEN_KW_FOR), "TOKEN_KW_FOR") == 0 &&
        strcmp(token_type_to_string(TOKEN_KW_BOOLEAN), "TOKEN_KW_BOOLEAN") == 0 &&
        strcmp(token_type_to_string(TOKEN_ANNOT_MAIN), "TOKEN_ANNOT_MAIN") == 0 &&
        strcmp(token_type_to_string(TOKEN_STR_INTERP_QUOTE), "TOKEN_STR_INTERP_QUOTE") == 0 &&
        strcmp(token_type_to_string(TOKEN_STR_INTERP_VAR), "TOKEN_STR_INTERP_VAR") == 0 &&
        strcmp(token_type_to_string(TOKEN_STR_INTERP_EXPR_START), "TOKEN_STR_INTERP_EXPR_START") ==
            0 &&
        strcmp(token_type_to_string(TOKEN_STR_INTERP_EXPR_END), "TOKEN_STR_INTERP_EXPR_END") == 0 &&
        strcmp(token_type_to_string(TOKEN_LARROW), "TOKEN_LARROW") == 0 &&
        strcmp(token_type_to_string(TOKEN_AND), "TOKEN_AND") == 0 &&
        strcmp(token_type_to_string(TOKEN_OR), "TOKEN_OR") == 0 &&
        strcmp(token_type_to_string(TOKEN_NOT), "TOKEN_NOT") == 0 &&
        strcmp(token_type_to_string(TOKEN_INDENT), "TOKEN_INDENT") == 0 &&
        strcmp(token_type_to_string(TOKEN_DEDENT), "TOKEN_DEDENT") == 0 &&
        strcmp(token_type_to_string(TOKEN_UNKNOWN), "UNKNOWN_TOKEN") == 0;
    ASSERT_DIRECT(tok_str_ok, "token_type_to_string_mapping",
                  "token_type_to_string returned unexpected label");

    // keyword_check for all 22 IFJ26 keywords and non-keywords (case sensitivity)
    struct {
        const char *word;
        TokenType expected;
    } kw_cases[] = {
        {"def", TOKEN_KW_DEF},       {"do", TOKEN_KW_DO},          {"Double", TOKEN_KW_DOUBLE},
        {"else", TOKEN_KW_ELSE},     {"if", TOKEN_KW_IF},          {"import", TOKEN_KW_IMPORT},
        {"Int", TOKEN_KW_INT},       {"return", TOKEN_KW_RETURN},  {"String", TOKEN_KW_STRING},
        {"then", TOKEN_KW_THEN},     {"Unit", TOKEN_KW_UNIT},      {"val", TOKEN_KW_VAL},
        {"var", TOKEN_KW_VAR},       {"while", TOKEN_KW_WHILE},    {"Boolean", TOKEN_KW_BOOLEAN},
        {"case", TOKEN_KW_CASE},     {"class", TOKEN_KW_CLASS},    {"extension", TOKEN_KW_EXT},
        {"for", TOKEN_KW_FOR},       {"List", TOKEN_KW_LIST},      {"match", TOKEN_KW_MATCH},
        {"type", TOKEN_KW_TYPE},     {"Def", TOKEN_IDENTIFIER},    {"IF", TOKEN_IDENTIFIER},
        {"int", TOKEN_IDENTIFIER},   {"string", TOKEN_IDENTIFIER}, {"boolean", TOKEN_IDENTIFIER},
        {"true", TOKEN_IDENTIFIER},  {"false", TOKEN_IDENTIFIER},  {"to", TOKEN_IDENTIFIER},
        {"until", TOKEN_IDENTIFIER}, {"by", TOKEN_IDENTIFIER},     {"_var", TOKEN_IDENTIFIER},
    };
    bool kw_ok = true;
    for (size_t i = 0; i < sizeof(kw_cases) / sizeof(kw_cases[0]); i++) {
        if (keyword_check(kw_cases[i].word) != kw_cases[i].expected) {
            kw_ok = false;
        }
    }
    ASSERT_DIRECT(kw_ok, "keyword_check_all_22_and_case_sensitivity",
                  "keyword_check failed on one or more keywords or identifiers");
}

/* ========================================================================= */
/*                 2. IDENTIFIERS, KEYWORDS, BOOLS, ANNOTS                   */
/* ========================================================================= */

static void test_identifiers_keywords_annotations(void) {
    printf("\n=== 2. Identifiers, Keywords, Booleans & Annotations ===\n");

    static const ExpectedToken valid_ids[] = {
        {.type = TOKEN_IDENTIFIER, .str_val = "x", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "_a", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "__", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "foo_123_BAR", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "s", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "s1", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "to", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "until", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "by", .line = 1},
        {.type = TOKEN_BOOL_LITERAL, .bool_val = true, .line = 1},
        {.type = TOKEN_BOOL_LITERAL, .bool_val = false, .line = 1},
        {.type = TOKEN_ANNOT_MAIN, .line = 1},
        {.type = TOKEN_EOL, .line = 1},
        {.type = TOKEN_EOF, .line = 2},
    };
    verify_token_stream("valid_identifiers_bools_and_main_annot",
                        "x _a __ foo_123_BAR s s1 to until by true false @main\n", valid_ids,
                        sizeof(valid_ids) / sizeof(valid_ids[0]), true);

    static const ExpectedToken kw_stream[] = {
        {.type = TOKEN_KW_IMPORT},  {.type = TOKEN_IDENTIFIER, .str_val = "ifj26"},
        {.type = TOKEN_DOT},        {.type = TOKEN_MUL},
        {.type = TOKEN_EOL},        {.type = TOKEN_KW_DEF},
        {.type = TOKEN_KW_VAL},     {.type = TOKEN_KW_VAR},
        {.type = TOKEN_KW_IF},      {.type = TOKEN_KW_THEN},
        {.type = TOKEN_KW_ELSE},    {.type = TOKEN_KW_WHILE},
        {.type = TOKEN_KW_DO},      {.type = TOKEN_KW_RETURN},
        {.type = TOKEN_KW_INT},     {.type = TOKEN_KW_DOUBLE},
        {.type = TOKEN_KW_STRING},  {.type = TOKEN_KW_UNIT},
        {.type = TOKEN_KW_BOOLEAN}, {.type = TOKEN_KW_EXT},
        {.type = TOKEN_KW_FOR},     {.type = TOKEN_KW_CASE},
        {.type = TOKEN_KW_CLASS},   {.type = TOKEN_KW_LIST},
        {.type = TOKEN_KW_MATCH},   {.type = TOKEN_KW_TYPE},
        {.type = TOKEN_EOL},        {.type = TOKEN_EOF},
    };
    verify_token_stream(
        "keywords_stream",
        "import ifj26.*\ndef val var if then else while do return Int Double String Unit Boolean "
        "extension for case class List match type\n",
        kw_stream, sizeof(kw_stream) / sizeof(kw_stream[0]), false);

    // Lexical errors for lone '_' and invalid '@' annotations
    run_lexer_error("err_lone_underscore", "val _ = 1\n", ERR_LEXICAL);
    run_lexer_error("err_lone_underscore_eof", "_", ERR_LEXICAL);
    run_lexer_error("err_annot_empty", "@\n", ERR_LEXICAL);
    run_lexer_error("err_annot_unknown", "@foo\n", ERR_LEXICAL);
    run_lexer_error("err_annot_case", "@Main\n", ERR_LEXICAL);
    run_lexer_error("err_annot_digit", "@main2\n", ERR_LEXICAL);
    run_lexer_error("err_annot_space", "@ main\n", ERR_LEXICAL);
}

/* ========================================================================= */
/*                    3. INTEGER AND DOUBLE LITERALS                         */
/* ========================================================================= */

static void test_numeric_literals(void) {
    printf("\n=== 3. Integer & Double Literals ===\n");

    static const ExpectedToken ints[] = {
        {.type = TOKEN_INT_LITERAL, .int_val = 0},
        {.type = TOKEN_INT_LITERAL, .int_val = 1},
        {.type = TOKEN_INT_LITERAL, .int_val = 42},
        {.type = TOKEN_INT_LITERAL, .int_val = 1000000},
        {.type = TOKEN_INT_LITERAL, .int_val = 1234},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("valid_int_literals_with_underscores", "0 1 42 1_000_000 1_2_3_4\n", ints,
                        sizeof(ints) / sizeof(ints[0]), false);

    static const ExpectedToken doubles[] = {
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 0.0},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 3.14},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 0.5},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 12500.0},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 1e5},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 1e5},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 1e-5},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 0.0},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 2.5e-3},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 1000.25e2},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 0.0},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 42.0},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 3.14},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 1e5},
        {.type = TOKEN_DOUBLE_LITERAL, .double_val = 0.5},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream(
        "valid_double_literals_all_forms",
        "0.0 3.14 .5 1.25e4 1e5 1E+5 1e-5 0e0 2.5e-3 1_000.2_5e0_2 0d 42D 3.14d 1e5D .5d\n",
        doubles, sizeof(doubles) / sizeof(doubles[0]), false);

    // Invalid integer literals
    run_lexer_error("err_int_leading_zero_00", "00\n", ERR_LEXICAL);
    run_lexer_error("err_int_leading_zero_01", "01\n", ERR_LEXICAL);
    run_lexer_error("err_int_leading_zero_underscore", "0_1\n", ERR_LEXICAL);
    run_lexer_error("err_int_trailing_underscore", "1_\n", ERR_LEXICAL);
    run_lexer_error("err_int_double_underscore", "1__0\n", ERR_LEXICAL);
    run_lexer_error("err_int_letter_suffix", "123a\n", ERR_LEXICAL);
    run_lexer_error("err_int_long_suffix_L", "42L\n", ERR_LEXICAL);
    run_lexer_error("err_int_hex_0x10", "0x10\n", ERR_LEXICAL);

    // Invalid double literals
    run_lexer_error("err_double_trailing_dot", "1.\n", ERR_LEXICAL);
    run_lexer_error("err_double_dot_exponent", "1.e5\n", ERR_LEXICAL);
    run_lexer_error("err_double_dot_suffix_d", "1.d\n", ERR_LEXICAL);
    run_lexer_error("err_double_underscore_after_dot", "1._5\n", ERR_LEXICAL);
    run_lexer_error("err_double_trailing_frac_underscore", "1.5_\n", ERR_LEXICAL);
    run_lexer_error("err_double_double_frac_underscore", "1.5__2\n", ERR_LEXICAL);
    run_lexer_error("err_double_incomplete_exp", "1e\n", ERR_LEXICAL);
    run_lexer_error("err_double_incomplete_exp_sign", "1e+\n", ERR_LEXICAL);
    run_lexer_error("err_double_underscore_after_exp", "1e_5\n", ERR_LEXICAL);
    run_lexer_error("err_double_trailing_exp_underscore", "1e5_\n", ERR_LEXICAL);
    run_lexer_error("err_double_suffix_f", "1.5f\n", ERR_LEXICAL);
    run_lexer_error("err_double_suffix_F", "1.5F\n", ERR_LEXICAL);
    run_lexer_error("err_double_suffix_d_followed_by_digit", "1.5d2\n", ERR_LEXICAL);
    run_lexer_error("err_double_suffix_d_followed_by_letter", "1.5da\n", ERR_LEXICAL);
    run_lexer_error("err_double_suffix_d_followed_by_underscore", "1d_\n", ERR_LEXICAL);
}

/* ========================================================================= */
/*                4. STRING AND INTERPOLATED STRING LITERALS                 */
/* ========================================================================= */

static void test_strings_and_interpolation(void) {
    printf("\n=== 4. String Literals & String Interpolation ===\n");

    static const ExpectedToken single_strs[] = {
        {.type = TOKEN_STRING_LITERAL, .str_val = ""},
        {.type = TOKEN_STRING_LITERAL, .str_val = "hello world"},
        {.type = TOKEN_STRING_LITERAL, .str_val = "a\nb\rc\td\\e\"f"},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("valid_single_line_strings_and_escapes",
                        "\"\" \"hello world\" \"a\\nb\\rc\\td\\\\e\\\"f\"\n", single_strs,
                        sizeof(single_strs) / sizeof(single_strs[0]), false);

    // Spec section 1.1 multiline string example: literal newlines and literal \n
    static const ExpectedToken multi_str[] = {
        {.type = TOKEN_STRING_LITERAL, .str_val = "A\nhoj s\\nvete\n\"one\"\"two\n"},
        {.type = TOKEN_STRING_LITERAL, .str_val = ""},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("valid_multiline_raw_strings",
                        "\"\"\"A\nhoj s\\nvete\n\"one\"\"two\n\"\"\" \"\"\"\"\"\"\n", multi_str,
                        sizeof(multi_str) / sizeof(multi_str[0]), false);

    // Interpolated strings (5.6 INTERPOLATEDS)
    static const ExpectedToken interp_empty[] = {
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("interp_string_empty", "s\"\"\n", interp_empty,
                        sizeof(interp_empty) / sizeof(interp_empty[0]), false);

    static const ExpectedToken interp_complex[] = {
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_STR_INTERP_VAR},
        {.type = TOKEN_IDENTIFIER, .str_val = "name"},
        {.type = TOKEN_STR_INTERP_EXPR_START},
        {.type = TOKEN_IDENTIFIER, .str_val = "n"},
        {.type = TOKEN_PLUS},
        {.type = TOKEN_INT_LITERAL, .int_val = 1},
        {.type = TOKEN_STR_INTERP_EXPR_END},
        {.type = TOKEN_STRING_LITERAL, .str_val = " costs "},
        {.type = TOKEN_STRING_LITERAL, .str_val = "$0 \"hi\"\n"},
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("interp_string_var_expr_dollar_escape",
                        "s\"$name${n + 1} costs $$0 \\\"hi\\\"\\n\"\n", interp_complex,
                        sizeof(interp_complex) / sizeof(interp_complex[0]), false);

    // Consecutive interpolated variables and $s edge case (s inside interp is an identifier, not
    // new s"")
    static const ExpectedToken interp_consec[] = {
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_STR_INTERP_VAR},
        {.type = TOKEN_IDENTIFIER, .str_val = "a"},
        {.type = TOKEN_STR_INTERP_VAR},
        {.type = TOKEN_IDENTIFIER, .str_val = "s"},
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("interp_string_consecutive_vars", "s\"$a$s\"\n", interp_consec,
                        sizeof(interp_consec) / sizeof(interp_consec[0]), false);

    // Multiline interpolated string with embedded quotes, $id, ${expr}, and $$
    static const ExpectedToken interp_multi[] = {
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_STRING_LITERAL, .str_val = "He said \"hello\", "},
        {.type = TOKEN_STR_INTERP_VAR},
        {.type = TOKEN_IDENTIFIER, .str_val = "name"},
        {.type = TOKEN_STRING_LITERAL, .str_val = ".\nSecond line "},
        {.type = TOKEN_STRING_LITERAL, .str_val = "$"},
        {.type = TOKEN_STR_INTERP_EXPR_START},
        {.type = TOKEN_INT_LITERAL, .int_val = 1},
        {.type = TOKEN_PLUS},
        {.type = TOKEN_INT_LITERAL, .int_val = 2},
        {.type = TOKEN_STR_INTERP_EXPR_END},
        {.type = TOKEN_STRING_LITERAL, .str_val = "\\n"},
        {.type = TOKEN_STR_INTERP_QUOTE},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("interp_multiline_string",
                        "s\"\"\"He said \"hello\", $name.\nSecond line $$${1 + 2}\\n\"\"\"\n",
                        interp_multi, sizeof(interp_multi) / sizeof(interp_multi[0]), false);

    // String & interpolation lexical errors
    run_lexer_error("err_str_invalid_escape_a", "\"\\a\"\n", ERR_LEXICAL);
    run_lexer_error("err_str_invalid_escape_0", "\"\\0\"\n", ERR_LEXICAL);
    run_lexer_error("err_str_invalid_escape_quote", "\"\\'\"\n", ERR_LEXICAL);
    run_lexer_error("err_str_invalid_escape_hex", "\"\\x41\"\n", ERR_LEXICAL);
    run_lexer_error("err_str_newline_inside", "\"hello\nworld\"\n", ERR_LEXICAL);
    run_lexer_error("err_str_unclosed_eof", "\"hello", ERR_LEXICAL);
    run_lexer_error("err_str_multi_unclosed_eof", "\"\"\"hello\n\"\"", ERR_LEXICAL);
    run_lexer_error("err_interp_dollar_digit", "s\"$1\"\n", ERR_LEXICAL);
    run_lexer_error("err_interp_dollar_space", "s\"$ \"\n", ERR_LEXICAL);
    run_lexer_error("err_interp_dollar_end", "s\"$\"\n", ERR_LEXICAL);
    run_lexer_error("err_interp_multi_dollar_digit", "s\"\"\"$1\"\"\"\n", ERR_LEXICAL);
    run_lexer_error("err_stray_rbrace", "}\n", ERR_LEXICAL);
}

/* ========================================================================= */
/*                        5. OPERATORS AND SEPARATORS                        */
/* ========================================================================= */

static void test_operators_and_separators(void) {
    printf("\n=== 5. Operators & Separators ===\n");

    static const ExpectedToken ops[] = {
        {.type = TOKEN_PLUS},      {.type = TOKEN_MINUS},  {.type = TOKEN_MUL},
        {.type = TOKEN_DIV},       {.type = TOKEN_ASSIGN}, {.type = TOKEN_EQ},
        {.type = TOKEN_NEQ},       {.type = TOKEN_LT},     {.type = TOKEN_GT},
        {.type = TOKEN_LTE},       {.type = TOKEN_GTE},    {.type = TOKEN_LARROW},
        {.type = TOKEN_AND},       {.type = TOKEN_OR},     {.type = TOKEN_NOT},
        {.type = TOKEN_LPAREN},    {.type = TOKEN_RPAREN}, {.type = TOKEN_COLON},
        {.type = TOKEN_SEMICOLON}, {.type = TOKEN_COMMA},  {.type = TOKEN_DOT},
        {.type = TOKEN_EOL},       {.type = TOKEN_EOF},
    };
    verify_token_stream("all_operators_and_separators",
                        "+ - * / = == != < > <= >= <- && || ! ( ) : ; , .\n", ops,
                        sizeof(ops) / sizeof(ops[0]), false);

    // Unit literal () tokenizes as LPAREN RPAREN
    static const ExpectedToken unit_toks[] = {
        {.type = TOKEN_LPAREN},
        {.type = TOKEN_RPAREN},
        {.type = TOKEN_EOL},
        {.type = TOKEN_EOF},
    };
    verify_token_stream("unit_literal_tokens", "()\n", unit_toks,
                        sizeof(unit_toks) / sizeof(unit_toks[0]), false);

    run_lexer_error("err_single_ampersand", "a & b\n", ERR_LEXICAL);
    run_lexer_error("err_single_pipe", "a | b\n", ERR_LEXICAL);
    run_lexer_error("err_unknown_char_hash", "#comment\n", ERR_LEXICAL);
    run_lexer_error("err_unknown_char_question", "?\n", ERR_LEXICAL);
    run_lexer_error("err_unknown_char_tilde", "~\n", ERR_LEXICAL);
    run_lexer_error("err_unknown_char_backtick", "`id`\n", ERR_LEXICAL);
}

/* ========================================================================= */
/*                               6. COMMENTS                                 */
/* ========================================================================= */

static void test_comments(void) {
    printf("\n=== 6. Line & Nested Block Comments ===\n");

    static const ExpectedToken line_comments[] = {
        {.type = TOKEN_IDENTIFIER, .str_val = "a", .line = 1},
        {.type = TOKEN_EOL, .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "b", .line = 3},
        {.type = TOKEN_EOL, .line = 3},
        {.type = TOKEN_EOF, .line = 3},
    };
    verify_token_stream("line_comments_skip_and_preserve_eol",
                        "a // trailing comment\n// full line comment\nb // eof comment",
                        line_comments, sizeof(line_comments) / sizeof(line_comments[0]), true);

    // Inline block comment (no newline) acts as whitespace separating tokens
    static const ExpectedToken inline_block[] = {
        {.type = TOKEN_IDENTIFIER, .str_val = "val1", .line = 1},
        {.type = TOKEN_IDENTIFIER, .str_val = "val2", .line = 1},
        {.type = TOKEN_EOL, .line = 1},
        {.type = TOKEN_EOF, .line = 2},
    };
    verify_token_stream("inline_nested_block_comment_separates_tokens",
                        "val1/* outer /* inner */ outer */val2\n", inline_block,
                        sizeof(inline_block) / sizeof(inline_block[0]), true);

    // Multiline block comment after token acts as EOL; on blank line resets indent cleanly
    static const ExpectedToken multiline_block[] = {
        {.type = TOKEN_IDENTIFIER, .str_val = "a", .line = 1},
        {.type = TOKEN_EOL, .line = 3},
        {.type = TOKEN_IDENTIFIER, .str_val = "b", .line = 6},
        {.type = TOKEN_EOL, .line = 6},
        {.type = TOKEN_EOF, .line = 7},
    };
    verify_token_stream("multiline_block_comment_eol_and_blank_line",
                        "a /* line 1\nline 2\n*/   \n   /* blank line\ncomment */\nb\n",
                        multiline_block, sizeof(multiline_block) / sizeof(multiline_block[0]),
                        true);

    // Lexical errors for comments
    run_lexer_error("err_token_after_multiline_block_comment", "a /* c\n*/ b\n", ERR_LEXICAL);
    run_lexer_error("err_unclosed_block_comment", "/* unclosed\n", ERR_LEXICAL);
    run_lexer_error("err_unclosed_nested_block_comment", "/* outer /* inner */ still open\n",
                    ERR_LEXICAL);
}

/* ========================================================================= */
/*          7. INDENTATION, DEDENTS, PAREN CONTINUATION & LINE NUMBERS       */
/* ========================================================================= */

static void test_indentation_and_parens(void) {
    printf("\n=== 7. Indentation, Dedents & Parentheses Continuation ===\n");

    // Nested INDENT / multiple DEDENT / trailing DEDENT at EOF
    static const ExpectedToken indent_nested[] = {
        {.type = TOKEN_IDENTIFIER, .str_val = "a", .line = 1},
        {.type = TOKEN_EOL, .line = 1},
        {.type = TOKEN_INDENT, .line = 2},
        {.type = TOKEN_IDENTIFIER, .str_val = "b", .line = 2},
        {.type = TOKEN_EOL, .line = 2},
        {.type = TOKEN_INDENT, .line = 4},
        {.type = TOKEN_IDENTIFIER, .str_val = "c", .line = 4},
        {.type = TOKEN_EOL, .line = 4},
        {.type = TOKEN_DEDENT, .line = 6},
        {.type = TOKEN_DEDENT, .line = 6},
        {.type = TOKEN_IDENTIFIER, .str_val = "d", .line = 6},
        {.type = TOKEN_EOL, .line = 6},
        {.type = TOKEN_INDENT, .line = 7},
        {.type = TOKEN_IDENTIFIER, .str_val = "e", .line = 7},
        {.type = TOKEN_EOL, .line = 7},
        {.type = TOKEN_DEDENT, .line = 8},
        {.type = TOKEN_EOF, .line = 8},
    };
    verify_token_stream("nested_indent_dedent_and_blank_lines", "a\n  b\n\n    c\n\t   \nd\n  e\n",
                        indent_nested, sizeof(indent_nested) / sizeof(indent_nested[0]), true);

    // Line continuation inside parentheses suppresses EOL and checks indent > logical_indent
    static const ExpectedToken paren_cont[] = {
        {.type = TOKEN_INDENT, .line = 1}, {.type = TOKEN_IDENTIFIER, .str_val = "foo", .line = 1},
        {.type = TOKEN_LPAREN, .line = 1}, {.type = TOKEN_INT_LITERAL, .int_val = 1, .line = 1},
        {.type = TOKEN_COMMA, .line = 1},  {.type = TOKEN_INT_LITERAL, .int_val = 2, .line = 2},
        {.type = TOKEN_COMMA, .line = 2},  {.type = TOKEN_INT_LITERAL, .int_val = 3, .line = 4},
        {.type = TOKEN_RPAREN, .line = 4}, {.type = TOKEN_EOL, .line = 4},
        {.type = TOKEN_DEDENT, .line = 5}, {.type = TOKEN_EOF, .line = 5},
    };
    verify_token_stream("parens_suppress_eol_with_deeper_indent",
                        "  foo(1,\n    2,\n// comment inside parens\n   3)\n", paren_cont,
                        sizeof(paren_cont) / sizeof(paren_cont[0]), true);

    // Indentation & tab errors
    run_lexer_error("err_tab_in_indent", "\tval x = 1\n", ERR_LEXICAL);
    run_lexer_error("err_space_then_tab_in_indent", "  \tval x = 1\n", ERR_LEXICAL);
    run_lexer_error("err_misaligned_dedent", "a\n    b\n  c\n", ERR_LEXICAL);
    run_lexer_error("err_paren_continuation_equal_indent", "  foo(1,\n  2)\n", ERR_LEXICAL);
    run_lexer_error("err_paren_continuation_less_indent", "    foo(1,\n  2)\n", ERR_LEXICAL);
    run_lexer_error("err_paren_continuation_tab_indent", "  foo(1,\n\t2)\n", ERR_LEXICAL);
}

static void child_crlf_and_standalone_cr(void) {
    Token t1 = get_token();
    CHILD_ASSERT(
        t1.type == TOKEN_IDENTIFIER && strcmp(t1.attribute.string_value, "a") == 0 && t1.line == 1,
        "expected 'a' on line 1");
    free_token(&t1);

    Token eol1 = get_token();
    CHILD_ASSERT(eol1.type == TOKEN_EOL && eol1.line == 1, "expected EOL on line 1");

    Token t2 = get_token();
    CHILD_ASSERT(
        t2.type == TOKEN_IDENTIFIER && strcmp(t2.attribute.string_value, "b") == 0 && t2.line == 2,
        "expected 'b' on line 2");
    free_token(&t2);

    Token eol2 = get_token();
    CHILD_ASSERT(eol2.type == TOKEN_EOL && eol2.line == 2, "expected EOL on line 2");

    Token t3 = get_token();
    CHILD_ASSERT(
        t3.type == TOKEN_IDENTIFIER && strcmp(t3.attribute.string_value, "c") == 0 && t3.line == 3,
        "expected 'c' on line 3");
    free_token(&t3);

    Token eol3 = get_token();
    CHILD_ASSERT(eol3.type == TOKEN_EOL && eol3.line == 3, "expected EOL on line 3");

    Token eof = get_token();
    CHILD_ASSERT(eof.type == TOKEN_EOF && eof.line == 4, "expected EOF on line 4");
}

static void test_line_endings_and_reset(void) {
    printf("\n=== 8. Line Endings & EOF Reset ===\n");
    run_lexer_ok_fn("crlf_and_cr_line_counting", "a\r\nb\rc\n", child_crlf_and_standalone_cr);

    // Verify reading a second stream after TOKEN_EOF in the same process works cleanly
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail("lexer_resets_after_eof", "fork failed");
        return;
    }
    if (pid == 0) {
        if (!setup_stdin_from_string("x\n")) {
            exit(TEST_FAIL_EXIT);
        }
        Token t = get_token();
        CHILD_ASSERT(t.type == TOKEN_IDENTIFIER, "first stream id");
        free_token(&t);
        CHILD_ASSERT(get_token().type == TOKEN_EOL, "first stream eol");
        CHILD_ASSERT(get_token().type == TOKEN_EOF, "first stream eof");

        if (!setup_stdin_from_string("y\n")) {
            exit(TEST_FAIL_EXIT);
        }
        Token t2 = get_token();
        CHILD_ASSERT(t2.type == TOKEN_IDENTIFIER && strcmp(t2.attribute.string_value, "y") == 0 &&
                         t2.line == 1,
                     "second stream id on reset line 1");
        free_token(&t2);
        CHILD_ASSERT(get_token().type == TOKEN_EOL, "second stream eol");
        CHILD_ASSERT(get_token().type == TOKEN_EOF, "second stream eof");
        exit(0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
        valgrind_error_seen = true;
    }
    ASSERT_DIRECT(WIFEXITED(status) && WEXITSTATUS(status) == 0, "lexer_resets_after_eof",
                  "lexer did not reset cleanly after EOF");
}

static bool is_running_under_valgrind(void) {
    if (getenv("IFJ_IN_VALGRIND") != NULL) {
        return true;
    }
    const char *ld_preload = getenv("LD_PRELOAD");
    return ld_preload != NULL &&
           (strstr(ld_preload, "valgrind") != NULL || strstr(ld_preload, "vgpreload") != NULL);
}

static void run_valgrind_self_check(const char *prog_path) {
    printf("\n=== 9. Valgrind Memory Check ===\n");
    if (prog_path == NULL) {
        record_fail("valgrind_memory_check", "missing argv[0]");
        return;
    }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail("valgrind_memory_check", "fork failed");
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            close(devnull);
        }
        setenv("IFJ_IN_VALGRIND", "1", 1);
        setenv("IFJ_VALGRIND_SUBPROCESS", "1", 1);
        execlp("valgrind", "valgrind", "-q", "--leak-check=full", "--show-leak-kinds=all",
               "--errors-for-leak-kinds=all", "--error-exitcode=42", prog_path, (char *)NULL);
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) != VALGRIND_ERROR_EXIT &&
        WEXITSTATUS(status) != 127) {
        record_pass("valgrind_memory_check");
    } else if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        record_fail("valgrind_memory_check", "failed to execute valgrind");
    } else if (WIFEXITED(status)) {
        char msg[128];
        snprintf(msg, sizeof(msg), "valgrind reported memory leaks/errors (exit %d)",
                 WEXITSTATUS(status));
        record_fail("valgrind_memory_check", msg);
    } else {
        record_fail("valgrind_memory_check", "valgrind terminated abnormally");
    }
}

int main(int argc, char **argv) {
    (void)argc;
    printf("==================================================\n");
    printf("   IFJ26 LEXER MODULE UNIT TESTS\n");
    printf("==================================================\n");

    test_token_and_lexer_helpers();
    test_identifiers_keywords_annotations();
    test_numeric_literals();
    test_strings_and_interpolation();
    test_operators_and_separators();
    test_comments();
    test_indentation_and_parens();
    test_line_endings_and_reset();

    if (!is_running_under_valgrind()) {
        run_valgrind_self_check(argv[0]);
    }

    printf("\n==================================================\n");
    printf("Lexer Tests Summary: %d run, %d passed, %d failed\n", tests_run, tests_passed,
           tests_failed);
    printf("==================================================\n");

    if (valgrind_error_seen) {
        return VALGRIND_ERROR_EXIT;
    }
    return tests_failed > 0 ? 1 : 0;
}
