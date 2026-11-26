/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_20_err_lexical.c
 * @brief End-to-end tests: lexical errors (exit code 1).
 */

#include "e2e.h"

const E2ETest e2e_20_err_lexical[] = {
    {
        .name = "lex_err_tab_indentation",
        .desc = "tab at start of non-empty line is lexical error",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "\tprint(\"x\")",
    },
    {
        .name = "lex_err_unknown_char_hash",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1 # 2",
    },
    {
        .name = "lex_err_unknown_char_tilde",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = ~1",
    },
    {
        .name = "lex_err_unknown_char_question",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1 ? 2",
    },
    {
        .name = "lex_err_unknown_char_dollar_outside_string",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val $x = 1",
    },
    {
        .name = "lex_err_unknown_char_backtick",
        .desc = "backtick identifiers are not supported",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val `x` = 1",
    },
    {
        .name = "lex_err_leading_zero",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 007",
    },
    {
        .name = "lex_err_leading_zero_01",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(01)",
    },
    {
        .name = "lex_err_int_trailing_underscore",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1_",
    },
    {
        .name = "lex_err_double_exponent_without_digits",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1e",
    },
    {
        .name = "lex_err_double_exponent_sign_without_digits",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1.5e+",
    },
    {
        .name = "lex_err_double_suffix_f",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1.5f",
    },
    {
        .name = "lex_err_hex_literal",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 0x10",
    },
    {
        .name = "lex_err_long_suffix",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 10L",
    },
    {
        .name = "lex_err_bad_escape",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\\qb\")",
    },
    {
        .name = "lex_err_bad_escape_hex",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"\\x41\")",
    },
    {
        .name = "lex_err_bad_escape_unicode",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"\\u0041\")",
    },
    {
        .name = "lex_err_unterminated_string",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"abc)",
    },
    {
        .name = "lex_err_newline_in_string",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"abc\n"
                  "def\")",
    },
    {
        .name = "lex_err_unterminated_string_eof",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"abc",
    },
    {
        .name = "lex_err_unterminated_raw_string",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"\"\"abc\n"
                  "def\")",
    },
    {
        .name = "lex_err_unterminated_block_comment",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\") /* never closed",
    },
    {
        .name = "lex_err_unterminated_nested_comment",
        .desc = "nested comment closed only once",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\") /* outer /* inner */ still open",
    },
    {
        .name = "lex_err_escape_at_eof",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"abc\\",
    },
    {
        .name = "lex_err_lone_ampersand",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true & false",
    },
    {
        .name = "lex_err_lone_pipe",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true | false",
    },
    {
        .name = "lex_err_tab_in_block_indentation_later",
        .desc = "tab used for indentation in a nested block",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    if x < 2 then\n"
                  "\t    print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "lex_err_double_trailing_dot",
        .desc = "Double literal must have digits after the dot",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1.",
    },
    {
        .name = "lex_err_double_underscore_before_dot",
        .desc = "",
        .compile = {1, {1}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1_.5",
    },
};

const size_t e2e_20_err_lexical_count = sizeof(e2e_20_err_lexical) / sizeof(e2e_20_err_lexical[0]);
