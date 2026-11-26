/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_01_basics.c
 * @brief End-to-end tests: program structure, prolog, @main, comments, separators, line breaks.
 */

#include "e2e.h"

const E2ETest e2e_01_basics[] = {
    {
        .name = "basic_hello_world",
        .desc = "smallest useful program",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "\n"
                  "@main def run(): Unit =\n"
                  "    print(\"Hello, World!\\n\")",
        .output = "Hello, World!\n",
    },
    {
        .name = "basic_empty_main_unit_literal",
        .desc = "main body consisting only of ()",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    ()",
    },
    {
        .name = "basic_main_oneline_body",
        .desc = "one-line main body",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit = print(\"one\")",
        .output = "one",
    },
    {
        .name = "basic_main_annotation_own_line",
        .desc = "@main on its own line, entry name is arbitrary",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "\n"
                  "@main\n"
                  "def entryPoint(): Unit =\n"
                  "    print(\"ok\")",
        .output = "ok",
    },
    {
        .name = "basic_main_named_main",
        .desc = "entry function literally named main",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def main(): Unit =\n"
                  "    print(\"main\")",
        .output = "main",
    },
    {
        .name = "basic_main_not_first",
        .desc = "main defined first, helpers after it",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    helper()\n"
                  "    print(\"|\")\n"
                  "    other()\n"
                  "def helper(): Unit =\n"
                  "    print(\"helper\")\n"
                  "def other(): Unit =\n"
                  "    print(\"other\")",
        .output = "helper|other",
    },
    {
        .name = "basic_comments_before_prolog",
        .desc = "comments and blank lines before prolog",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "// line comment\n"
                  "/* block\n"
                  "   comment */\n"
                  "\n"
                  "   /* indented block comment */\n"
                  "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
        .output = "x",
    },
    {
        .name = "basic_prolog_spaces",
        .desc = "arbitrary whitespace between prolog tokens",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import   ifj26 . *\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
        .output = "x",
    },
    {
        .name = "basic_print_int",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(42)\n"
                  "    print(\" \")\n"
                  "    print(0)\n"
                  "    print(\" \")\n"
                  "    print(-17)",
        .output = "42 0 -17",
    },
    {
        .name = "basic_print_double_hex",
        .desc = "print of Double uses %a format of WRITE",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1.5)\n"
                  "    print(\"|\")\n"
                  "    print(0.1)\n"
                  "    print(\"|\")\n"
                  "    print(0.0)\n"
                  "    print(\"|\")\n"
                  "    print(-2.75)\n"
                  "    print(\"|\")\n"
                  "    print(1000.0)",
        .output = "0x1.8p+0|0x1.999999999999ap-4|0x0p+0|-0x1.6p+1|0x1.f4p+9",
    },
    {
        .name = "basic_print_unit",
        .desc = "print of () writes the string ()",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(())\n"
                  "    val u = ()\n"
                  "    print(u)\n"
                  "    val w: Unit = ()\n"
                  "    print(w)",
        .output = "()()()",
    },
    {
        .name = "basic_print_string_variable",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abc\"\n"
                  "    print(s)\n"
                  "    print(s)",
        .output = "abcabc",
    },
    {
        .name = "basic_print_empty_string",
        .desc = "empty string must produce no output at all",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"\")\n"
                  "    print(\"a\")\n"
                  "    print(\"\")",
        .output = "a",
    },
    {
        .name = "basic_no_extra_output",
        .desc = "program without print must not write anything",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int = x * 2\n"
                  "@main def run(): Unit =\n"
                  "    val a = f(3)\n"
                  "    var b = a + 1\n"
                  "    b = b * 2\n"
                  "    a + b",
    },
    {
        .name = "basic_comments_everywhere",
        .desc = "line and block comments in many positions",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.* // prolog comment\n"
                  "// comment between functions\n"
                  "def /* inline */ add(a: Int, /* c */ b: Int): Int = // trailing\n"
                  "    // comment line inside body\n"
                  "    a + b /* trailing block */\n"
                  "        // over-indented comment line is ignored\n"
                  "  // under-indented comment line is ignored\n"
                  "@main def run(): Unit =\n"
                  "    val x = /* nested /* block */ comment */ add(1, 2)\n"
                  "    print(x) // after statement\n"
                  "    /*\n"
                  "       multi-line comment acting as end of line\n"
                  "    */\n"
                  "    print(\"!\")",
        .output = "3!",
    },
    {
        .name = "basic_block_comment_at_line_start",
        .desc =
            "single-line block comment before first token of an indented line acts as whitespace",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    /* c */ val x = 1\n"
                  "    print(x)\n"
                  "    /* nested /* block */ comment */ print(x)\n"
                  "    print(x)",
        .output = "111",
    },
    {
        .name = "basic_blank_lines_whitespace_lines",
        .desc = "empty and whitespace-only lines inside blocks do not change indentation",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "\n"
                  "@main def run(): Unit =\n"
                  "\n"
                  "    print(\"a\")\n"
                  "\n"
                  "    print(\"b\")\n"
                  "\n"
                  "\n"
                  "    print(\"c\")\n",
        .output = "abc",
    },
    {
        .name = "basic_semicolon_separator",
        .desc = "several statements on one logical line separated by ;",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1; val b = 2; print(a); print(b)\n"
                  "    var c = 0; c = a + b; print(c)",
        .output = "123",
    },
    {
        .name = "basic_standalone_expression_statement",
        .desc = "standalone expression is a valid statement and prints nothing",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 5\n"
                  "    x + 1\n"
                  "    x * x\n"
                  "    \"abc\"\n"
                  "    print(x)",
        .output = "5",
    },
    {
        .name = "basic_deeper_indentation_levels",
        .desc = "blocks indented by different amounts in different places",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int =\n"
                  "  if x < 0 then\n"
                  "         0 - x\n"
                  "  else\n"
                  "   x\n"
                  "@main def run(): Unit =\n"
                  "        print(f(-3))\n"
                  "        print(f(4))",
        .output = "34",
    },
    {
        .name = "basic_crlf_free_eof_no_newline",
        .desc = "source ends without trailing newline",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"eof\")",
        .output = "eof",
    },
    {
        .name = "basic_newline_in_parentheses",
        .desc = "LF inside parentheses is whitespace (needs deeper indentation)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def add3(a: Int,\n"
                  "         b: Int,\n"
                  "         c: Int): Int = a + b + c\n"
                  "@main def run(): Unit =\n"
                  "    val x = (1 +\n"
                  "        2 +\n"
                  "        3)\n"
                  "    val y = add3(\n"
                  "        x,\n"
                  "        2,\n"
                  "        3\n"
                  "        )\n"
                  "    print(y)",
        .output = "11",
    },
    {
        .name = "basic_trailing_comma_params_args",
        .desc = "trailing comma allowed only before ) on next line",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def add(\n"
                  "    a: Int,\n"
                  "    b: Int,\n"
                  "  ): Int = a + b\n"
                  "@main def run(): Unit =\n"
                  "    val r = add(\n"
                  "        40,\n"
                  "        2,\n"
                  "      )\n"
                  "    print(r)",
        .output = "42",
    },
    {
        .name = "basic_trailing_comma_with_comment",
        .desc = "only whitespace and comments may be between trailing comma and )",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def id(a: Int,  // comment\n"
                  "  ): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    print(id(7, /* c */\n"
                  "        ))",
        .output = "7",
    },
};

const size_t e2e_01_basics_count = sizeof(e2e_01_basics) / sizeof(e2e_01_basics[0]);
