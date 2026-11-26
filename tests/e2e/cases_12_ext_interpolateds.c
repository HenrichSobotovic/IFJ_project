/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_12_ext_interpolateds.c
 * @brief End-to-end tests: INTERPOLATEDS - s-interpolated strings.
 */

#include "e2e.h"

const E2ETest e2e_12_ext_interpolateds[] = {
    {
        .name = "interp_spec_example",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val name = \"IFJ\"\n"
                  "    val n = 26\n"
                  "    print(s\"$name${n + 1} costs $$0\")",
        .output = "IFJ27 costs $0",
    },
    {
        .name = "interp_spec_multiline",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val name = \"IFJ\"\n"
                  "    print(s\"\"\"He said \"hello\", $name.\n"
                  "Second line.\"\"\")",
        .output = "He said \"hello\", IFJ.\n"
                  "Second line.",
    },
    {
        .name = "interp_plain_and_empty",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(s\"\")\n"
                  "    print(s\"no interpolation\")\n"
                  "    val e = s\"\"\n"
                  "    print(e.length)",
        .output = "no interpolation0",
    },
    {
        .name = "interp_value_conversions",
        .desc = "inserted values converted like toStr",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = -5\n"
                  "    val d = 1.2345\n"
                  "    val b = true\n"
                  "    val u = ()\n"
                  "    val s = \"str\"\n"
                  "    print(s\"$i|$d|$b|$u|$s|${2.5}|${i * 2}\")",
        .output = "-5|1.23|true|()|str|2.50|-10",
    },
    {
        .name = "interp_escapes_in_s_string",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 5\n"
                  "    print(s\"\\\"quoted\\\" $x\\ttab\\n\")\n"
                  "    print(s\"back\\\\slash\")",
        .output = "\"quoted\" 5\ttab\n"
                  "back\\slash",
    },
    {
        .name = "interp_adjacent_and_boundaries",
        .desc = "$id ends at first non-identifier character",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = \"A\"\n"
                  "    val b = \"B\"\n"
                  "    val x = 7\n"
                  "    print(s\"$a$b|$x!|($x)|$a-$b|$x.\")",
        .output = "AB|7!|(7)|A-B|7.",
    },
    {
        .name = "interp_expression_with_calls",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sq(n: Int): Int = n * n\n"
                  "@main def run(): Unit =\n"
                  "    val n = 4\n"
                  "    print(s\"sq($n) = ${sq(n)}, len = ${\"abc\".length}, cmp = ${n < 3}\")",
        .output = "sq(4) = 16, len = 3, cmp = false",
    },
    {
        .name = "interp_dollar_escape",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val p = 10\n"
                  "    print(s\"$$$p $$ $$$$\")",
        .output = "$10 $ $$",
    },
    {
        .name = "interp_assign_and_concat",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var out = \"\"\n"
                  "    for i <- 1 to 3 do\n"
                  "        out = out + s\"[$i]\"\n"
                  "    print(out)",
        .output = "[1][2][3]",
    },
    {
        .name = "interp_multiline_with_expr",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 2\n"
                  "    val b = 3\n"
                  "    print(s\"\"\"sum=${a + b}\n"
                  "\"raw\" $$ $a\"\"\")",
        .output = "sum=5\n"
                  "\"raw\" $ 2",
    },
    {
        .name = "interp_special_chars_in_text",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val v = 1\n"
                  "    print(s\"# x \\\\ y $v #\")",
        .output = "# x \\ y 1 #",
    },
};

const size_t e2e_12_ext_interpolateds_count =
    sizeof(e2e_12_ext_interpolateds) / sizeof(e2e_12_ext_interpolateds[0]);
