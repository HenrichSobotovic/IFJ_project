/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_13_ext_extkw.c
 * @brief End-to-end tests: EXTKW - extension methods.
 */

#include "e2e.h"

const E2ETest e2e_13_ext_extkw[] = {
    {
        .name = "extkw_spec_example",
        .desc = "parameterless method, empty-parens method and method with argument",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (value: Int)\n"
                  "    // bezparametricka metoda\n"
                  "    def twice: Int = value * 2\n"
                  "    // metoda s prazdnym seznamem parametru\n"
                  "    def foo(): String = \"foo\" + value.toString\n"
                  "    // metoda s jednim parametrem\n"
                  "    def plus(other: Int): Int = value + other\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int = 6\n"
                  "    val y = x.twice\n"
                  "    val z = x.foo()\n"
                  "    val w = x.plus(12)\n"
                  "    print(y)\n"
                  "    print(\"|\")\n"
                  "    print(z)\n"
                  "    print(\"|\")\n"
                  "    print(w)",
        .output = "12|foo6|18",
    },
    {
        .name = "extkw_defined_after_use",
        .desc = "extension method visible in whole program regardless of order",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abc\"\n"
                  "    print(s.shout)\n"
                  "    print(s.repeat(3))\n"
                  "extension (str: String)\n"
                  "    def shout: String = str + \"!\"\n"
                  "    def repeat(n: Int): String =\n"
                  "        var out = \"\"\n"
                  "        var i = 0\n"
                  "        while i < n do\n"
                  "            out = out + str\n"
                  "            i = i + 1\n"
                  "        out",
        .output = "abc!abcabcabc",
    },
    {
        .name = "extkw_multiple_types_same_name",
        .desc = "same method name for different receiver types is allowed",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def describe: String = \"int \" + v.toString\n"
                  "extension (v: Double)\n"
                  "    def describe: String = \"double \" + v.toString\n"
                  "extension (v: String)\n"
                  "    def describe: String = \"string \" + v\n"
                  "@main def run(): Unit =\n"
                  "    val i = 5\n"
                  "    val d = 2.5\n"
                  "    print(i.describe + \";\")\n"
                  "    print(d.describe + \";\")\n"
                  "    print(\"x\".describe)",
        .output = "int 5;double 2.50;string x",
    },
    {
        .name = "extkw_chaining_and_expressions",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (n: Int)\n"
                  "    def twice: Int = n * 2\n"
                  "    def inc(): Int = n + 1\n"
                  "    def add(a: Int, b: Int): Int = n + a + b\n"
                  "@main def run(): Unit =\n"
                  "    val x = 3\n"
                  "    print(x.twice.twice)\n"
                  "    print(\" \")\n"
                  "    print((x + 1).twice)\n"
                  "    print(\" \")\n"
                  "    print(x.inc().twice)\n"
                  "    print(\" \")\n"
                  "    print(x.add(x.twice, 10) * 2)",
        .output = "12 8 8 38",
    },
    {
        .name = "extkw_recursive_method",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (n: Int)\n"
                  "    def fact: Int =\n"
                  "        if n <= 1 then\n"
                  "            return 1\n"
                  "        else\n"
                  "            return n * (n - 1).fact\n"
                  "@main def run(): Unit =\n"
                  "    val five = 5\n"
                  "    print(five.fact)\n"
                  "    print((3).fact)",
        .output = "1206",
    },
    {
        .name = "extkw_method_calls_function",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def helper(a: Int): Int = a * 100\n"
                  "extension (n: Int)\n"
                  "    def big: Int = helper(n)\n"
                  "@main def run(): Unit =\n"
                  "    val v = 7\n"
                  "    print(v.big)",
        .output = "700",
    },
    {
        .name = "extkw_unit_method",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (s: String)\n"
                  "    def show(): Unit = print(\"<\" + s + \">\")\n"
                  "@main def run(): Unit =\n"
                  "    \"a\".show()\n"
                  "    val t = \"b\"\n"
                  "    t.show()",
        .output = "<a><b>",
    },
    {
        .name = "extkw_boolean_receiver",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (b: Boolean)\n"
                  "    def yesNo: String = if b then \"yes\" else \"no\"\n"
                  "@main def run(): Unit =\n"
                  "    print((1 < 2).yesNo)\n"
                  "    print(false.yesNo)",
        .output = "yesno",
    },
};

const size_t e2e_13_ext_extkw_count = sizeof(e2e_13_ext_extkw) / sizeof(e2e_13_ext_extkw[0]);
