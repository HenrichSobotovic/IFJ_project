/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_07_builtins.c
 * @brief End-to-end tests: toStr, toInt, strLength, subStr, ord, chr, print,
 *        readInt/readDouble/readLine.
 */

#include "e2e.h"

const E2ETest e2e_07_builtins[] = {
    {
        .name = "bi_tostr_int",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = toStr(42)\n"
                  "    val b = toStr(-5)\n"
                  "    val c = toStr(0)\n"
                  "    print(a + \"|\" + b + \"|\" + c)",
        .output = "42|-5|0",
    },
    {
        .name = "bi_tostr_double_two_decimals",
        .desc = "toStr of Double with non-zero fraction uses %.2f",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = toStr(1.2345)\n"
                  "    val b = toStr(2.5)\n"
                  "    val c = toStr(-3.14159)\n"
                  "    val d = toStr(0.125)\n"
                  "    val e = toStr(1.999)\n"
                  "    print(a + \"|\" + b + \"|\" + c + \"|\" + d + \"|\" + e)",
        .output = "1.23|2.50|-3.14|0.12|2.00",
    },
    {
        .name = "bi_tostr_string_and_unit",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = toStr(\"text\")\n"
                  "    val b = toStr(())\n"
                  "    val e = toStr(\"\")\n"
                  "    print(a + \"|\" + b + \"|\" + e + \"|\")",
        .output = "text|()||",
    },
    {
        .name = "bi_tostr_variable",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val n = 123\n"
                  "    val d = 0.5\n"
                  "    val s = toStr(n)\n"
                  "    val t = toStr(d)\n"
                  "    print(s + t)\n"
                  "    print(strLength(s))",
        .output = "1230.503",
    },
    {
        .name = "bi_toint",
        .desc = "toInt truncates toward zero",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = toInt(2.7)\n"
                  "    val b = toInt(-2.7)\n"
                  "    val c = toInt(0.0)\n"
                  "    val d = toInt(1e3)\n"
                  "    val x = 9.99\n"
                  "    val e = toInt(x)\n"
                  "    print(a)\n"
                  "    print(\" \")\n"
                  "    print(b)\n"
                  "    print(\" \")\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    print(d)\n"
                  "    print(\" \")\n"
                  "    print(e)",
        .output = "2 -2 0 1000 9",
    },
    {
        .name = "bi_strlength",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = strLength(\"\")\n"
                  "    val b = strLength(\"hello\")\n"
                  "    val c = strLength(\"a\\nb\")\n"
                  "    val d = strLength(\"\\\\\\\"\")\n"
                  "    val e = strLength(\"   \")\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)\n"
                  "    print(d)\n"
                  "    print(e)",
        .output = "05323",
    },
    {
        .name = "bi_substr_valid",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abcdef\"\n"
                  "    val a = subStr(s, 1, 4)\n"
                  "    val b = subStr(s, 0, 6)\n"
                  "    val c = subStr(s, 2, 2)\n"
                  "    val d = subStr(s, 5, 6)\n"
                  "    val e = subStr(s, 0, 1)\n"
                  "    print(a + \"|\" + b + \"|\" + c + \"|\" + d + \"|\" + e)",
        .output = "bcd|abcdef||f|a",
    },
    {
        .name = "bi_substr_with_variables",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"Hello, World\"\n"
                  "    var i = 0\n"
                  "    while i < 12 do\n"
                  "        val j = i + 1\n"
                  "        val ch = subStr(s, i, j)\n"
                  "        print(ch)\n"
                  "        print(\".\")\n"
                  "        i = i + 3",
        .output = "H.l. .r.",
    },
    {
        .name = "bi_ord",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = ord(\"ABC\", 0)\n"
                  "    val b = ord(\"ABC\", 2)\n"
                  "    val c = ord(\"ABC\", 3)\n"
                  "    val d = ord(\"\", 0)\n"
                  "    val e = ord(\"A\", -1)\n"
                  "    val f = ord(\" \", 0)\n"
                  "    print(a)\n"
                  "    print(\" \")\n"
                  "    print(b)\n"
                  "    print(\" \")\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    print(d)\n"
                  "    print(\" \")\n"
                  "    print(e)\n"
                  "    print(\" \")\n"
                  "    print(f)",
        .output = "65 67 -1 -1 -1 32",
    },
    {
        .name = "bi_chr",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = chr(65)\n"
                  "    val b = chr(97)\n"
                  "    val c = chr(32)\n"
                  "    val d = chr(48)\n"
                  "    val e = chr(10)\n"
                  "    val f = chr(35)\n"
                  "    val g = chr(92)\n"
                  "    print(a + b + c + d + e + f + g)",
        .output = "Aa 0\n"
                  "#\\",
    },
    {
        .name = "bi_chr_ord_roundtrip",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 33\n"
                  "    var ok = 0\n"
                  "    while i < 127 do\n"
                  "        val c = chr(i)\n"
                  "        val o = ord(c, 0)\n"
                  "        if o == i then\n"
                  "            ok = ok + 1\n"
                  "        else\n"
                  "            print(i)\n"
                  "        i = i + 1\n"
                  "    print(ok)",
        .output = "94",
    },
    {
        .name = "bi_print_all_types",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1)\n"
                  "    print(2.0)\n"
                  "    print(\"s\")\n"
                  "    print(())",
        .output = "10x1p+1s()",
    },
    {
        .name = "bi_print_returns_unit",
        .desc = "print itself has type Unit",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val r = print(\"x\")\n"
                  "    print(r)",
        .output = "x()",
    },
    {
        .name = "bi_readint_valid_and_invalid",
        .desc = "readInt returns 0 for EOF, bad format, surrounding spaces or underscores",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "42\n"
                 "-7\n"
                 " 5\n"
                 "abc\n"
                 "3.5\n"
                 "1_000\n"
                 "5 \n",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 9 do\n"
                  "        val v = readInt()\n"
                  "        print(v)\n"
                  "        print(\",\")\n"
                  "        i = i + 1",
        .output = "42,-7,0,0,0,0,0,0,0,",
    },
    {
        .name = "bi_readdouble",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "2.5\n"
                 "abc\n"
                 "1e2\n"
                 "5\n"
                 "-0.5",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 6 do\n"
                  "        val v = readDouble()\n"
                  "        print(v)\n"
                  "        print(\",\")\n"
                  "        i = i + 1",
        .output = "0x1.4p+1,0x0p+0,0x1.9p+6,0x1.4p+2,-0x1p-1,0x0p+0,",
    },
    {
        .name = "bi_readline_includes_newline",
        .desc = "readLine returns the line including LF, last line without LF, then empty string",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "hello\n"
                 "\n"
                 "end",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = readLine()\n"
                  "    val b = readLine()\n"
                  "    val c = readLine()\n"
                  "    val d = readLine()\n"
                  "    print(\"[\" + a + \"]\")\n"
                  "    print(\"[\" + b + \"]\")\n"
                  "    print(\"[\" + c + \"]\")\n"
                  "    print(\"[\" + d + \"]\")\n"
                  "    print(strLength(a))",
        .output = "[hello\n"
                  "][\n"
                  "][end][]6",
    },
    {
        .name = "bi_readline_until_eof",
        .desc = "count lines and characters until EOF",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "first line\n"
                 "second\n"
                 "third one here",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var lines = 0\n"
                  "    var chars = 0\n"
                  "    var line = readLine()\n"
                  "    while line != \"\" do\n"
                  "        lines = lines + 1\n"
                  "        val n = strLength(line)\n"
                  "        chars = chars + n\n"
                  "        line = readLine()\n"
                  "    print(lines)\n"
                  "    print(\" \")\n"
                  "    print(chars)",
        .output = "3 32",
    },
    {
        .name = "bi_read_mixed_types",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "3\n"
                 "1.5\n"
                 "name",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = readInt()\n"
                  "    val d = readDouble()\n"
                  "    val s = readLine()\n"
                  "    val r = i * d\n"
                  "    print(r)\n"
                  "    print(\"|\")\n"
                  "    print(s)",
        .output = "0x1.2p+2|name",
    },
    {
        .name = "bi_readint_empty_stdin",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = readInt()\n"
                  "    val b = readDouble()\n"
                  "    val c = readLine()\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(\"[\" + c + \"]\")",
        .output = "00x0p+0[]",
    },
    {
        .name = "bi_readint_sum_loop",
        .desc = "read numbers until 0",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "10\n"
                 "20\n"
                 "30\n"
                 "-5\n"
                 "0\n"
                 "99",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var sum = 0\n"
                  "    var x = readInt()\n"
                  "    while x != 0 do\n"
                  "        sum = sum + x\n"
                  "        x = readInt()\n"
                  "    print(sum)",
        .output = "55",
    },
    {
        .name = "bi_user_shadows_nothing_builtin_in_function",
        .desc = "builtins callable from inside user functions",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def describe(s: String): String =\n"
                  "    val n = strLength(s)\n"
                  "    val t = toStr(n)\n"
                  "    s + \":\" + t\n"
                  "@main def run(): Unit =\n"
                  "    val r = describe(\"abc\")\n"
                  "    print(r)",
        .output = "abc:3",
    },
};

const size_t e2e_07_builtins_count = sizeof(e2e_07_builtins) / sizeof(e2e_07_builtins[0]);
