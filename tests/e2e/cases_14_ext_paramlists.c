/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_14_ext_paramlists.c
 * @brief End-to-end tests: PARAMLISTS - functions without or with multiple parameter lists.
 */

#include "e2e.h"

const E2ETest e2e_14_ext_paramlists[] = {
    {
        .name = "plist_spec_example",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def answer: Int = 42\n"
                  "def answerWithParens(): Int = 42\n"
                  "def add(a: Int)(b: Int)(c: Int): Int = a + b + c\n"
                  "def offset()(value: Int): Int = value + 1\n"
                  "@main def run(): Unit =\n"
                  "    val x = answer\n"
                  "    val y = answerWithParens()\n"
                  "    val sum = add(x)(y)(1)\n"
                  "    val result = offset()(sum)\n"
                  "    print(result)",
        .output = "86",
    },
    {
        .name = "plist_parameterless_reevaluated",
        .desc = "each use of parameterless function evaluates its body again",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def hello: Unit = print(\"hi\")\n"
                  "def tick: Int =\n"
                  "    print(\".\")\n"
                  "    1\n"
                  "@main def run(): Unit =\n"
                  "    hello\n"
                  "    hello\n"
                  "    val a = tick + tick + tick\n"
                  "    print(a)",
        .output = "hihi...3",
    },
    {
        .name = "plist_parameterless_in_expression",
        .desc = "parameterless function usable inside expressions and as argument",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def ten: Int = 10\n"
                  "def pi: Double = 3.5\n"
                  "def id(x: Int): Int = x\n"
                  "@main def run(): Unit =\n"
                  "    print(ten * 2 + 1)\n"
                  "    print(\"|\")\n"
                  "    print(pi * 2)\n"
                  "    print(\"|\")\n"
                  "    print(id(ten))",
        .output = "21|0x1.cp+2|10",
    },
    {
        .name = "plist_argument_evaluation_order",
        .desc = "arguments evaluated left to right, first list to last, then body",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def p(x: Int): Int =\n"
                  "    print(x)\n"
                  "    x\n"
                  "def f(a: Int, b: Int)(c: Int)(d: Int): Int =\n"
                  "    print(\"|body|\")\n"
                  "    a + b + c + d\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(p(1), p(2))(p(3))(p(4))\n"
                  "    print(r)",
        .output = "1234|body|10",
    },
    {
        .name = "plist_mixed_types_lists",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def label(prefix: String)(n: Int, d: Double)(): String =\n"
                  "    prefix + toStr(n) + \"/\" + toStr(d)\n"
                  "@main def run(): Unit =\n"
                  "    print(label(\"v\")(3, 0.5)())",
        .output = "v3/0.50",
    },
    {
        .name = "plist_recursive_multi_list",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def power(base: Int)(exp: Int): Int =\n"
                  "    if exp == 0 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        return base * power(base)(exp - 1)\n"
                  "@main def run(): Unit =\n"
                  "    print(power(2)(10))\n"
                  "    print(\" \")\n"
                  "    print(power(3)(0))",
        .output = "1024 1",
    },
    {
        .name = "plist_parameterless_recursion_not_needed",
        .desc = "parameterless functions calling each other",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a: String = \"a\" + b\n"
                  "def b: String = \"b\" + c\n"
                  "def c: String = \"c\"\n"
                  "@main def run(): Unit =\n"
                  "    print(a)",
        .output = "abc",
    },
    {
        .name = "plist_with_extension",
        .desc = "multiple parameter lists in extension method (EXTKW + PARAMLISTS)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (n: Int)\n"
                  "    def between(lo: Int)(hi: Int): Boolean = n >= lo && n <= hi\n"
                  "@main def run(): Unit =\n"
                  "    val a = 5\n"
                  "    val b = 15\n"
                  "    print(a.between(1)(10))\n"
                  "    print(b.between(1)(10))",
        .output = "truefalse",
    },
    {
        .name = "plist_empty_lists_chain",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def z()()(): Int = 7\n"
                  "@main def run(): Unit =\n"
                  "    print(z()()())",
        .output = "7",
    },
};

const size_t e2e_14_ext_paramlists_count =
    sizeof(e2e_14_ext_paramlists) / sizeof(e2e_14_ext_paramlists[0]);
