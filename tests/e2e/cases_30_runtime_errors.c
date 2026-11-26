/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_30_runtime_errors.c
 * @brief End-to-end tests: runtime errors of the generated code (40, 57, 58).
 */

#include "e2e.h"

const E2ETest e2e_30_runtime_errors[] = {
    {
        .name = "rt_int_division_by_zero",
        .desc = "integer division by zero is left to the interpreter (error 57)",
        .compile = {1, {0}},
        .run = {1, {57}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 10\n"
                  "    val b = 0\n"
                  "    print(\"before\")\n"
                  "    print(a / b)\n"
                  "    print(\"after\")",
        .output = "before",
    },
    {
        .name = "rt_double_division_by_zero",
        .desc = "float division by zero behaves like DIV instruction (error 57)",
        .compile = {1, {0}},
        .run = {1, {57}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 1.5\n"
                  "    val b = 0.0\n"
                  "    print(a / b)",
    },
    {
        .name = "rt_division_by_zero_from_input",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {57}},
        .input = "0",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val d = readInt()\n"
                  "    val r = 100 / d\n"
                  "    print(r)",
    },
    {
        .name = "rt_substr_start_negative",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")\n"
                  "    val s = subStr(\"abc\", -1, 2)\n"
                  "    print(s)",
        .output = "x",
    },
    {
        .name = "rt_substr_end_negative",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", 0, -1)",
    },
    {
        .name = "rt_substr_start_greater_than_end",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", 2, 1)",
    },
    {
        .name = "rt_substr_start_equal_length",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", 3, 3)",
    },
    {
        .name = "rt_substr_end_beyond_length",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", 0, 4)",
    },
    {
        .name = "rt_substr_empty_string",
        .desc = "start >= strLength holds for empty string",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"\", 0, 0)",
    },
    {
        .name = "rt_substr_error_in_function",
        .desc = "runtime error inside nested function call still ends with 40",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "def cut(s: String, n: Int): String = subStr(s, 0, n)\n"
                  "def outer(n: Int): String =\n"
                  "    val r = cut(\"hello\", n)\n"
                  "    r\n"
                  "@main def run(): Unit =\n"
                  "    val a = outer(2)\n"
                  "    print(a)\n"
                  "    val b = outer(10)\n"
                  "    print(b)",
        .output = "he",
    },
    {
        .name = "rt_chr_out_of_range_high",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {58}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val c = chr(200)",
    },
    {
        .name = "rt_chr_negative",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {58}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val c = chr(-1)",
    },
    {
        .name = "rt_chr_128",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {58}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val c = chr(128)",
    },
    {
        .name = "rt_for_zero_step_from_input",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {40}},
        .input = "0",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = readInt()\n"
                  "    for i <- 1 to 3 by s do\n"
                  "        print(i)",
    },
    {
        .name = "rt_output_flushed_before_error",
        .desc = "output produced before runtime error must appear",
        .compile = {1, {0}},
        .run = {1, {57}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 3\n"
                  "    while i > -1 do\n"
                  "        print(10 / i)\n"
                  "        print(\",\")\n"
                  "        i = i - 1",
        .output = "3,5,10,",
    },
    {
        .name = "rt_exit_code_zero_on_success",
        .desc = "program ending normally gives interpreter exit 0 (no EXIT with other value)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    return 5\n"
                  "@main def run(): Unit =\n"
                  "    val x = f()\n"
                  "    if x > 0 then\n"
                  "        return\n"
                  "    else\n"
                  "        ()",
    },
};

const size_t e2e_30_runtime_errors_count =
    sizeof(e2e_30_runtime_errors) / sizeof(e2e_30_runtime_errors[0]);
