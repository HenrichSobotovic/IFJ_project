/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_02_literals.c
 * @brief End-to-end tests: Int/Double/String literals, escapes, raw strings, Unit literal,
 *        identifiers.
 */

#include "e2e.h"

const E2ETest e2e_02_literals[] = {
    {
        .name = "lit_int_underscores",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1_000_000)\n"
                  "    print(\" \")\n"
                  "    print(1_2_3)\n"
                  "    print(\" \")\n"
                  "    print(0)\n"
                  "    print(\" \")\n"
                  "    print(2147483647)",
        .output = "1000000 123 0 2147483647",
    },
    {
        .name = "lit_int_negative",
        .desc = "negative literal is unary minus applied to literal",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = -5\n"
                  "    val b = -0\n"
                  "    print(a)\n"
                  "    print(\" \")\n"
                  "    print(b)\n"
                  "    print(\" \")\n"
                  "    print(-2147483647)",
        .output = "-5 0 -2147483647",
    },
    {
        .name = "lit_double_forms",
        .desc = "all Double literal forms",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1.5)\n"
                  "    print(\"|\")\n"
                  "    print(.25)\n"
                  "    print(\"|\")\n"
                  "    print(1e3)\n"
                  "    print(\"|\")\n"
                  "    print(1E3)\n"
                  "    print(\"|\")\n"
                  "    print(2.5e2)\n"
                  "    print(\"|\")\n"
                  "    print(1e+2)\n"
                  "    print(\"|\")\n"
                  "    print(5E-1)\n"
                  "    print(\"|\")\n"
                  "    print(1.5d)\n"
                  "    print(\"|\")\n"
                  "    print(1.5D)\n"
                  "    print(\"|\")\n"
                  "    print(0.0)\n"
                  "    print(\"|\")\n"
                  "    print(1_0.2_5)\n"
                  "    print(\"|\")\n"
                  "    print(1_2e1)",
        .output = "0x1.8p+0|0x1p-2|0x1.f4p+9|0x1.f4p+9|0x1.f4p+7|0x1.9p+6|0x1p-1|0x1.8p+0|0x1.8p+0|"
                  "0x0p+0|0x1.48p+3|0x1.ep+6",
    },
    {
        .name = "lit_double_suffix_on_exponent",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1e1d)\n"
                  "    print(\"|\")\n"
                  "    print(.5D)",
        .output = "0x1.4p+3|0x1p-1",
    },
    {
        .name = "lit_string_escapes",
        .desc = "all supported escape sequences",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\\\\b|\")\n"
                  "    print(\"q\\\"q|\")\n"
                  "    print(\"tab\\tX|\")\n"
                  "    print(\"nl\\n\")\n"
                  "    print(strLength(\"c\\rr\"))",
        .output = "a\\b|q\"q|tab\tX|nl\n"
                  "3",
    },
    {
        .name = "lit_string_special_chars",
        .desc = "characters that must be escaped in IFJcode26 (space, #, backslash)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a b  c # d \\\\ e\")\n"
                  "    print(\"\\n\")\n"
                  "    print(\"#\")\n"
                  "    print(\"\\n\")\n"
                  "    print(\"   \")\n"
                  "    print(\"|\\n\")\n"
                  "    print(\"\\\\032 is not escape\")",
        .output = "a b  c # d \\ e\n"
                  "#\n"
                  "   |\n"
                  "\\032 is not escape",
    },
    {
        .name = "lit_string_all_printable",
        .desc = "every printable ASCII character except quote and backslash",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source =
            "import ifj26.*\n"
            "@main def run(): Unit =\n"
            "    "
            "print(\"!#$%&'()*+,-./"
            "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]^_`abcdefghijklmnopqrstuvwxyz{|}~\")",
        .output = "!#$%&'()*+,-./"
                  "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]^_`abcdefghijklmnopqrstuvwxyz{|}~",
    },
    {
        .name = "lit_string_comment_markers_inside",
        .desc = "// and /* inside a string are not comments",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"http://x.y /* not comment */ //\")",
        .output = "http://x.y /* not comment */ //",
    },
    {
        .name = "lit_string_long",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = "
                  "\"012345678901234567890123456789012345678901234567890123456789012345678901234567"
                  "89012345678901234567890123456789012345678901234567890123456789012345678901234567"
                  "89012345678901234567890123456789012345678901234567890123456789\"\n"
                  "    print(strLength(s))",
        .output = "220",
    },
    {
        .name = "lit_raw_string_multiline",
        .desc = "triple-quoted string keeps newlines and does not process escapes",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = \"\"\"A\n"
                  "  hoj s\\nvete\n"
                  "\"\"\"\n"
                  "    print(x)\n"
                  "    print(\"|\")",
        .output = "A\n"
                  "  hoj s\\nvete\n"
                  "|",
    },
    {
        .name = "lit_raw_string_quotes",
        .desc = "raw string may contain single and double quotes",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"\"\"say \"hi\" and \"\"bye\"\" # \\t \\\\ // /* x */\"\"\")",
        .output = "say \"hi\" and \"\"bye\"\" # \\t \\\\ // /* x */",
    },
    {
        .name = "lit_raw_string_empty",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val e = \"\"\"\"\"\"\n"
                  "    print(strLength(e))\n"
                  "    print(\"\"\"\"\"\")",
        .output = "0",
    },
    {
        .name = "lit_raw_string_length",
        .desc = "newline inside raw string counts as one character",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"\"\"ab\n"
                  "cd\"\"\"\n"
                  "    print(strLength(s))",
        .output = "5",
    },
    {
        .name = "lit_unit_literal",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val u = ()\n"
                  "    var v: Unit = ()\n"
                  "    v = u\n"
                  "    print(v)",
        .output = "()",
    },
    {
        .name = "lit_identifier_forms",
        .desc = "identifiers with underscores, digits, upper case, keyword prefixes",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val _x = 1\n"
                  "    val _1 = 2\n"
                  "    val a_b_c = 3\n"
                  "    val x1y2 = 4\n"
                  "    val Upper = 5\n"
                  "    val iff = 6\n"
                  "    val value = 7\n"
                  "    val define = 8\n"
                  "    val whileX = 9\n"
                  "    val doIt = 10\n"
                  "    val thenX = 11\n"
                  "    val elseY = 12\n"
                  "    val Integer = 13\n"
                  "    val Strings = 14\n"
                  "    val returns = 15\n"
                  "    val imports = 16\n"
                  "    val __ = 17\n"
                  "    print(_x + _1 + a_b_c + x1y2 + Upper + iff + value + define + whileX + doIt "
                  "+ thenX + elseY + Integer + Strings + returns + imports + __)",
        .output = "153",
    },
    {
        .name = "lit_case_sensitive_identifiers",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1\n"
                  "    val A = 2\n"
                  "    val aA = 3\n"
                  "    val Aa = 4\n"
                  "    print(a)\n"
                  "    print(A)\n"
                  "    print(aA)\n"
                  "    print(Aa)",
        .output = "1234",
    },
    {
        .name = "lit_long_identifier",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def "
                  "aVeryLongFunctionNameThatKeepsGoingAndGoingAndGoingForeverAndEverAndEver_123("
                  "aVeryLongParameterNameThatIsAlsoQuiteLongIndeed: Int): Int = "
                  "aVeryLongParameterNameThatIsAlsoQuiteLongIndeed + 1\n"
                  "@main def run(): Unit =\n"
                  "    val "
                  "aVeryLongVariableNameThatKeepsGoingAndGoingAndGoingForeverAndEverAndEver = 41\n"
                  "    "
                  "print(aVeryLongFunctionNameThatKeepsGoingAndGoingAndGoingForeverAndEverAndEver_"
                  "123(aVeryLongVariableNameThatKeepsGoingAndGoingAndGoingForeverAndEverAndEver))",
        .output = "42",
    },
};

const size_t e2e_02_literals_count = sizeof(e2e_02_literals) / sizeof(e2e_02_literals[0]);
