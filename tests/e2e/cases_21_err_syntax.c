/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_21_err_syntax.c
 * @brief End-to-end tests: syntax and indentation errors (exit code 2).
 */

#include "e2e.h"

const E2ETest e2e_21_err_syntax[] = {
    {
        .name = "syn_err_missing_prolog",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_prolog_twice",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_prolog_wrong_package",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj25.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_prolog_missing_star",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_prolog_after_function",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "def f(): Int = 1\n"
                  "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_empty_program",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "",
    },
    {
        .name = "syn_err_statement_at_top_level",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "val x = 5\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_missing_then",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "syn_err_missing_do",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 2\n"
                  "        i = i + 1",
    },
    {
        .name = "syn_err_missing_def_equals",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_missing_function_body",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_empty_block_at_eof",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =",
    },
    {
        .name = "syn_err_empty_then_block",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "    else\n"
                  "        print(\"x\")",
    },
    {
        .name = "syn_err_else_misaligned",
        .desc = "else must be aligned with if (dedent to unknown level may be reported as lexical)",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "        print(\"a\")\n"
                  "      else\n"
                  "        print(\"b\")",
    },
    {
        .name = "syn_err_else_more_indented",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "        print(\"a\")\n"
                  "        else\n"
                  "        print(\"b\")",
    },
    {
        .name = "syn_err_block_not_indented",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "print(\"x\")",
    },
    {
        .name = "syn_err_inconsistent_indentation_in_block",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\")\n"
                  "      print(\"b\")",
    },
    {
        .name = "syn_err_dedent_to_unknown_level",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "        print(\"a\")\n"
                  "      print(\"b\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "syn_err_val_without_init",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_var_without_init",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x",
    },
    {
        .name = "syn_err_two_statements_no_separator",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1 val b = 2",
    },
    {
        .name = "syn_err_unbalanced_parens_open",
        .desc = "next line inside open paren is not indented more, then EOF",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = (1 + 2\n"
                  "    print(a)",
    },
    {
        .name = "syn_err_unbalanced_parens_close",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = (1 + 2))",
    },
    {
        .name = "syn_err_missing_operand",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1 +",
    },
    {
        .name = "syn_err_double_binary_operator",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1 * / 2",
    },
    {
        .name = "syn_err_line_starts_with_operator",
        .desc = "unfinished expression cannot continue on the next logical line",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "        + 2\n"
                  "    print(x)",
    },
    {
        .name = "syn_err_chained_relational",
        .desc = "relational operators are non-associative",
        .compile = {2, {2, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 < 3 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "syn_err_chained_equality",
        .desc = "",
        .compile = {2, {2, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 == 1 == 1 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "syn_err_braces_block",
        .desc = "braces cannot delimit blocks",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit = {\n"
                  "    print(\"x\")\n"
                  "}",
    },
    {
        .name = "syn_err_keyword_as_variable",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val while = 1",
    },
    {
        .name = "syn_err_type_keyword_as_variable",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val Int = 1",
    },
    {
        .name = "syn_err_keyword_as_function",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def then(): Int = 1\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_reserved_ext_keyword_as_variable",
        .desc = "reserved extension keywords should not be accepted as identifiers",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val match = 1",
    },
    {
        .name = "syn_err_lone_underscore_identifier",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val _ = 1",
    },
    {
        .name = "syn_err_case_sensitive_keyword",
        .desc = "Val is an identifier, not a keyword",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    Val x = 1",
    },
    {
        .name = "syn_err_param_without_type",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x): Int = 1\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_param_missing_comma",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int y: Int): Int = 1\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_trailing_comma_same_line_args",
        .desc = "trailing comma allowed only when followed by newline",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int = x\n"
                  "@main def run(): Unit =\n"
                  "    print(f(1,))",
    },
    {
        .name = "syn_err_trailing_comma_same_line_params",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int,): Int = x\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_empty_argument",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int, y: Int): Int = x\n"
                  "@main def run(): Unit =\n"
                  "    print(f(1, , 2))",
    },
    {
        .name = "syn_err_main_annotation_space",
        .desc = "no character allowed between @ and main",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@ main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_main_annotation_wrong_name",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@mainx def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_assign_to_literal",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    5 = 3",
    },
    {
        .name = "syn_err_assignment_as_expression",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var a = 1\n"
                  "    var b = 2\n"
                  "    a = b = 3",
    },
    {
        .name = "syn_err_nested_function_def",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    def inner(): Int = 1\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_multiline_comment_followed_by_token",
        .desc = "after multi-line block comment end only whitespace may follow on the line",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1 /* a\n"
                  "    b */ print(x)",
    },
    {
        .name = "syn_err_paren_continuation_not_indented",
        .desc = "line inside parentheses must be indented more than the logical line",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = (1 +\n"
                  "2)\n"
                  "    print(x)",
    },
    {
        .name = "syn_err_else_without_if",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\")\n"
                  "    else\n"
                  "        print(\"b\")",
    },
    {
        .name = "syn_err_return_type_missing_after_colon",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): = 1\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "syn_err_unknown_type_name_is_syntax_or_undefined",
        .desc = "unknown type name",
        .compile = {2, {2, 3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: Integer = 1",
    },
    {
        .name = "syn_err_semicolon_leading",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    ; print(\"x\")",
    },
    {
        .name = "syn_err_block_starting_in_parentheses",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int = x\n"
                  "@main def run(): Unit =\n"
                  "    print(f(\n"
                  "        val y = 1\n"
                  "        y))",
    },
    {
        .name = "syn_err_for_missing_arrow",
        .desc = "",
        .compile = {1, {2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i 1 to 3 do\n"
                  "        print(i)",
    },
    {
        .name = "syn_err_interpolation_unclosed_brace",
        .desc = "",
        .compile = {2, {1, 2}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    print(s\"${x + 1\")",
    },
};

const size_t e2e_21_err_syntax_count = sizeof(e2e_21_err_syntax) / sizeof(e2e_21_err_syntax[0]);
