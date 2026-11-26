/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_03_expressions.c
 * @brief End-to-end tests: operator precedence, associativity, Int/Double promotion, concatenation,
 *        relations.
 */

#include "e2e.h"

const E2ETest e2e_03_expressions[] = {
    {
        .name = "expr_precedence_int",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(2 + 3 * 4)\n"
                  "    print(\" \")\n"
                  "    print((2 + 3) * 4)\n"
                  "    print(\" \")\n"
                  "    print(2 * 3 + 4 * 5)\n"
                  "    print(\" \")\n"
                  "    print(20 - 2 * 3)\n"
                  "    print(\" \")\n"
                  "    print(20 / 2 * 5)\n"
                  "    print(\" \")\n"
                  "    print(2 * (3 + 4) * 5)",
        .output = "14 20 26 14 50 70",
    },
    {
        .name = "expr_left_associativity",
        .desc = "- and / are left associative",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(10 - 4 - 3)\n"
                  "    print(\" \")\n"
                  "    print(100 / 10 / 5)\n"
                  "    print(\" \")\n"
                  "    print(10 - 2 + 3)\n"
                  "    print(\" \")\n"
                  "    print(64 / 4 * 2)\n"
                  "    print(\" \")\n"
                  "    print(1 - 2 - 3 - 4 - 5)",
        .output = "3 2 11 32 -13",
    },
    {
        .name = "expr_unary_minus",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 5\n"
                  "    print(-x)\n"
                  "    print(\" \")\n"
                  "    print(-x + 1)\n"
                  "    print(\" \")\n"
                  "    print(-2 * -3)\n"
                  "    print(\" \")\n"
                  "    print(2 - -3)\n"
                  "    print(\" \")\n"
                  "    print(-(2 + 3))\n"
                  "    print(\" \")\n"
                  "    print(- -4)\n"
                  "    print(\" \")\n"
                  "    print(-(-x))\n"
                  "    print(\" \")\n"
                  "    print(-1.5)",
        .output = "-5 -4 6 5 -5 4 5 -0x1.8p+0",
    },
    {
        .name = "expr_int_division_truncates",
        .desc = "Int division rounds toward zero",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(7 / 2)\n"
                  "    print(\" \")\n"
                  "    print(-7 / 2)\n"
                  "    print(\" \")\n"
                  "    print(7 / -2)\n"
                  "    print(\" \")\n"
                  "    print(-7 / -2)\n"
                  "    print(\" \")\n"
                  "    print(0 / 5)\n"
                  "    print(\" \")\n"
                  "    print(6 / 3)\n"
                  "    print(\" \")\n"
                  "    print(1 / 2)",
        .output = "3 -3 -3 3 0 2 0",
    },
    {
        .name = "expr_double_arithmetic",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1.5 + 1.0)\n"
                  "    print(\"|\")\n"
                  "    print(3.0 * 1.5)\n"
                  "    print(\"|\")\n"
                  "    print(10.0 - 2.5)\n"
                  "    print(\"|\")\n"
                  "    print(7.0 / 2.0)\n"
                  "    print(\"|\")\n"
                  "    print(1.0 / 3.0)\n"
                  "    print(\"|\")\n"
                  "    print(0.1 + 0.2)",
        .output = "0x1.4p+1|0x1.2p+2|0x1.ep+2|0x1.cp+1|0x1.5555555555555p-2|0x1.3333333333334p-2",
    },
    {
        .name = "expr_int_to_double_promotion_literals",
        .desc = "one Double operand makes the result Double",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1.5 + 1)\n"
                  "    print(\"|\")\n"
                  "    print(1 + 1.5)\n"
                  "    print(\"|\")\n"
                  "    print(5 / 2.0)\n"
                  "    print(\"|\")\n"
                  "    print(1 / 4.0)\n"
                  "    print(\"|\")\n"
                  "    print(3 * 1.5)\n"
                  "    print(\"|\")\n"
                  "    print(10 - 2.5)\n"
                  "    print(\"|\")\n"
                  "    print(7.0 / 2)",
        .output = "0x1.4p+1|0x1.4p+1|0x1.4p+1|0x1p-2|0x1.2p+2|0x1.ep+2|0x1.cp+1",
    },
    {
        .name = "expr_int_to_double_promotion_vars",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = 3\n"
                  "    val d = 1.5\n"
                  "    print(i * d)\n"
                  "    print(\"|\")\n"
                  "    print(d * i)\n"
                  "    print(\"|\")\n"
                  "    print(i / 2)\n"
                  "    print(\"|\")\n"
                  "    print(i / 2.0)\n"
                  "    print(\"|\")\n"
                  "    print(i + d - i)\n"
                  "    print(\"|\")\n"
                  "    val m = i * 2 + d\n"
                  "    print(m)",
        .output = "0x1.2p+2|0x1.2p+2|1|0x1.8p+0|0x1.8p+0|0x1.ep+2",
    },
    {
        .name = "expr_promotion_inside_subexpression",
        .desc = "(7 / 2) is Int division even if later combined with Double",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(7 / 2 * 1.0)\n"
                  "    print(\"|\")\n"
                  "    print(7 / 2.0 * 1)\n"
                  "    print(\"|\")\n"
                  "    print((1 + 2) * 0.5)",
        .output = "0x1.8p+1|0x1.cp+1|0x1.8p+0",
    },
    {
        .name = "expr_string_concat",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = \"Hello\"\n"
                  "    val b = \"World\"\n"
                  "    val s = a + \", \" + b + \"!\"\n"
                  "    print(s)\n"
                  "    print(\"\" + \"\")\n"
                  "    print(\"|\" + \"\" + \"|\")\n"
                  "    print(a + a + a)",
        .output = "Hello, World!||HelloHelloHello",
    },
    {
        .name = "expr_string_concat_escapes",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"a b\" + \"\\n\" + \"#c\\\\\" + \"\\t\" + \"\\\"d\\\"\"\n"
                  "    print(s)",
        .output = "a b\n"
                  "#c\\\t\"d\"",
    },
    {
        .name = "expr_deep_parentheses",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(((((1 + 2))) * (((3)))))\n"
                  "    print(\" \")\n"
                  "    print((((((((((42))))))))))\n"
                  "    print(\" \")\n"
                  "    print(((1 + (2 * (3 + (4 * (5 + 6)))))))",
        .output = "9 42 95",
    },
    {
        .name = "expr_long_chain",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 "
                  "+ 17 + 18 + 19 + 20)\n"
                  "    print(\" \")\n"
                  "    print(1 * 2 * 3 * 4 * 5 * 6 * 7 * 8 * 9 * 10)\n"
                  "    print(\" \")\n"
                  "    print(1 + 2 * 3 - 4 / 2 + 5 * 6 - 7 + 8 * 9 / 3)",
        .output = "210 3628800 52",
    },
    {
        .name = "expr_variables_mixed",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 10\n"
                  "    val b = 3\n"
                  "    var c = a * b - a / b\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    c = (a + b) * (a - b)\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    c = c - c\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    c = a - b * a / b\n"
                  "    print(c)",
        .output = "27 91 0 0",
    },
    {
        .name = "expr_relational_int_blocks",
        .desc = "all relational operators on Int in if conditions",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 3\n"
                  "    val b = 5\n"
                  "    if a < b then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a > b then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a <= 3 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if b >= 6 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a == 3 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a != 3 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a + 2 == b then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if a * 2 > b + 1 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")",
        .output = "TFTFTFTF",
    },
    {
        .name = "expr_relational_double_and_mixed",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 5 == 5.0 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if 2 < 2.5 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if 3.0 >= 3 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if 0.1 + 0.2 == 0.3 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if 0.5 + 0.25 == 0.75 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if -1.5 < -1 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if 2.0 != 2 then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")",
        .output = "TTTFTTF",
    },
    {
        .name = "expr_relational_strings",
        .desc = "lexicographic string comparison",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if \"abc\" < \"abd\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"abc\" < \"ab\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"\" < \"a\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"B\" < \"a\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"abc\" == \"abc\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"abc\" != \"abd\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"zz\" >= \"z\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"a\" <= \"a\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")\n"
                  "    if \"a\" > \"b\" then\n"
                  "        print(\"T\")\n"
                  "    else\n"
                  "        print(\"F\")",
        .output = "TFTTTTTTF",
    },
    {
        .name = "expr_relational_string_vars_concat",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = \"ab\"\n"
                  "    val b = \"c\"\n"
                  "    if a + b == \"abc\" then\n"
                  "        print(\"eq\")\n"
                  "    else\n"
                  "        print(\"ne\")",
        .output = "eq",
    },
    {
        .name = "expr_arith_in_condition_with_parens",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 4\n"
                  "    if (x + 1) * 2 == 10 then\n"
                  "        print(\"yes\")\n"
                  "    else\n"
                  "        print(\"no\")",
        .output = "yes",
    },
    {
        .name = "expr_assign_int_to_double_var",
        .desc = "Int widens to Double on assignment and initialization",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var d: Double = 1\n"
                  "    print(d)\n"
                  "    print(\"|\")\n"
                  "    d = d + 1\n"
                  "    print(d)\n"
                  "    print(\"|\")\n"
                  "    d = 5\n"
                  "    print(d)\n"
                  "    print(\"|\")\n"
                  "    val i = 3\n"
                  "    d = i\n"
                  "    print(d)",
        .output = "0x1p+0|0x1p+1|0x1.4p+2|0x1.8p+1",
    },
    {
        .name = "expr_many_temporaries_in_loop",
        .desc = "expression evaluation inside a loop must not leak stack/temporaries",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    var acc = 0\n"
                  "    while i < 1000 do\n"
                  "        acc = acc + (i * 2 - (i - 1) * 2) / 2 + ((i + 1) - i)\n"
                  "        i = i + 1\n"
                  "    print(acc)",
        .output = "2000",
    },
};

const size_t e2e_03_expressions_count = sizeof(e2e_03_expressions) / sizeof(e2e_03_expressions[0]);
