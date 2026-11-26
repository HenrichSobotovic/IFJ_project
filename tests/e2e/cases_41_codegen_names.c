/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_41_codegen_names.c
 * @brief End-to-end tests: identifiers that could clash with names used in generated IFJcode26.
 */

#include "e2e.h"

const E2ETest e2e_41_codegen_names[] = {
    {
        .name = "names_look_like_frames_and_types",
        .desc = "user identifiers equal to IFJcode26 frame/type words must not clash",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val LF = 1\n"
                  "    val GF = 2\n"
                  "    val TF = 3\n"
                  "    val nil = 4\n"
                  "    val int = 5\n"
                  "    val string = 6\n"
                  "    val float = 7\n"
                  "    val bool = 8\n"
                  "    print(LF + GF + TF + nil + int + string + float + bool)",
        .output = "36",
    },
    {
        .name = "names_look_like_generated_temps",
        .desc = "user names that resemble typical generated temporaries/labels",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fn_run(): Int = 1\n"
                  "def if_else_1(): Int = 2\n"
                  "def while_1(): Int = 3\n"
                  "def builtin_subStr(): Int = 4\n"
                  "def end(): Int = 5\n"
                  "def retval(): Int = 6\n"
                  "@main def run(): Unit =\n"
                  "    val t0 = 10\n"
                  "    val t1 = 20\n"
                  "    val tmp = 30\n"
                  "    val arg0 = 40\n"
                  "    val result = 50\n"
                  "    val a = fn_run()\n"
                  "    val b = if_else_1()\n"
                  "    val c = while_1()\n"
                  "    val d = builtin_subStr()\n"
                  "    val e = end()\n"
                  "    val f = retval()\n"
                  "    print(t0 + t1 + tmp + arg0 + result + a + b + c + d + e + f)",
        .output = "171",
    },
    {
        .name = "names_contextual_for_words",
        .desc = "to/until/by are not keywords and may be used as identifiers",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def range(from: Int, to: Int, by: Int): Int = (to - from) / by\n"
                  "@main def run(): Unit =\n"
                  "    val until = 3\n"
                  "    val to = 10\n"
                  "    val r = range(0, to, 2)\n"
                  "    print(r + until)",
        .output = "8",
    },
    {
        .name = "names_same_local_in_caller_and_callee",
        .desc = "locals with the same name in caller and recursive callee are separate",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def g(x: Int): Int =\n"
                  "    val y = x * 2\n"
                  "    y + 1\n"
                  "def f(x: Int): Int =\n"
                  "    val y = g(x)\n"
                  "    val z = g(y)\n"
                  "    y + z\n"
                  "@main def run(): Unit =\n"
                  "    val y = 100\n"
                  "    val x = f(3)\n"
                  "    print(x)\n"
                  "    print(\" \")\n"
                  "    print(y)",
        .output = "22 100",
    },
    {
        .name = "names_function_named_like_builtin_prefix",
        .desc = "names close to builtins but different",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def printLn(s: String): Unit = print(s + \"\\n\")\n"
                  "def toStr2(x: Int): String = \"#\" + toStr(x)\n"
                  "def readIntx(): Int = 7\n"
                  "@main def run(): Unit =\n"
                  "    printLn(toStr2(readIntx()))",
        .output = "#7\n",
    },
    {
        .name = "names_underscores",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def _helper(_a: Int, __b: Int): Int = _a - __b\n"
                  "@main def run(): Unit =\n"
                  "    val _x_ = 9\n"
                  "    val ___ = 4\n"
                  "    print(_helper(_x_, ___))",
        .output = "5",
    },
    {
        .name = "names_many_functions",
        .desc = "many small functions and labels",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f1(x: Int): Int = x + 1\n"
                  "def f2(x: Int): Int = f1(x) + 1\n"
                  "def f3(x: Int): Int = f2(x) + 1\n"
                  "def f4(x: Int): Int = f3(x) + 1\n"
                  "def f5(x: Int): Int = f4(x) + 1\n"
                  "def f6(x: Int): Int = f5(x) + 1\n"
                  "def f7(x: Int): Int = f6(x) + 1\n"
                  "def f8(x: Int): Int = f7(x) + 1\n"
                  "def f9(x: Int): Int = f8(x) + 1\n"
                  "def f10(x: Int): Int = f9(x) + 1\n"
                  "@main def run(): Unit =\n"
                  "    print(f10(0))",
        .output = "10",
    },
    {
        .name = "names_many_ifs_and_loops_labels",
        .desc = "many control structures need unique labels",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a(x: Int): Int =\n"
                  "    var r = 0\n"
                  "    if x > 0 then\n"
                  "        r = r + 1\n"
                  "    else\n"
                  "        r = r - 1\n"
                  "    while r < 3 do\n"
                  "        r = r + 1\n"
                  "    if x > 5 then\n"
                  "        r = r * 2\n"
                  "    else\n"
                  "        r = r * 3\n"
                  "    r\n"
                  "def b(x: Int): Int =\n"
                  "    var r = 0\n"
                  "    if x > 0 then\n"
                  "        r = r + 10\n"
                  "    else\n"
                  "        r = r - 10\n"
                  "    while r < 30 do\n"
                  "        r = r + 10\n"
                  "    if x > 5 then\n"
                  "        r = r * 2\n"
                  "    else\n"
                  "        r = r * 3\n"
                  "    r\n"
                  "@main def run(): Unit =\n"
                  "    print(a(1))\n"
                  "    print(\",\")\n"
                  "    print(b(1))\n"
                  "    print(\",\")\n"
                  "    print(a(10))\n"
                  "    print(\",\")\n"
                  "    print(b(10))",
        .output = "9,90,6,60",
    },
};

const size_t e2e_41_codegen_names_count =
    sizeof(e2e_41_codegen_names) / sizeof(e2e_41_codegen_names[0]);
