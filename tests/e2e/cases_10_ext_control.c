/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_10_ext_control.c
 * @brief End-to-end tests: CONTROL - if as expression, for loops with ranges, steps and guards.
 */

#include "e2e.h"

const E2ETest e2e_10_ext_control[] = {
    {
        .name = "control_if_expression_oneline",
        .desc = "spec example for if as expression",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = -5\n"
                  "    val absolute = if x < 0 then 0 - x else x\n"
                  "    print(absolute)\n"
                  "    x = 7\n"
                  "    val abs2 = if x < 0 then\n"
                  "        0 - x\n"
                  "    else\n"
                  "        x\n"
                  "    print(abs2)\n"
                  "    x = -9\n"
                  "    val abs3 = if x < 0 then 0 - x else\n"
                  "        x\n"
                  "    print(abs3)",
        .output = "579",
    },
    {
        .name = "control_if_expression_types_widen",
        .desc = "Int and Double branches give Double",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val c = 1 < 2\n"
                  "    val a = if c then 1 else 2.5\n"
                  "    val b = if !c then 1 else 2.5\n"
                  "    print(a)\n"
                  "    print(\"|\")\n"
                  "    print(b)",
        .output = "0x1p+0|0x1.4p+1",
    },
    {
        .name = "control_if_expression_strings",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def plural(n: Int): String = if n == 1 then \"item\" else \"items\"\n"
                  "@main def run(): Unit =\n"
                  "    print(toStr(1) + \" \" + plural(1) + \", \" + toStr(3) + \" \" + plural(3))",
        .output = "1 item, 3 items",
    },
    {
        .name = "control_if_expression_else_if",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sign(x: Int): Int =\n"
                  "    if x < 0 then\n"
                  "        -1\n"
                  "    else if x == 0 then\n"
                  "        0\n"
                  "    else\n"
                  "        1\n"
                  "def sign2(x: Int): Int = if x < 0 then -1 else if x == 0 then 0 else 1\n"
                  "@main def run(): Unit =\n"
                  "    print(sign(-4))\n"
                  "    print(sign(0))\n"
                  "    print(sign(4))\n"
                  "    print(sign2(-4))\n"
                  "    print(sign2(0))\n"
                  "    print(sign2(4))",
        .output = "-101-101",
    },
    {
        .name = "control_if_expression_in_arithmetic",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 3\n"
                  "    val y = 10 + (if x > 2 then 100 else 200) * 2\n"
                  "    print(y)",
        .output = "210",
    },
    {
        .name = "control_if_expression_as_argument",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def twice(n: Int): Int = n * 2\n"
                  "@main def run(): Unit =\n"
                  "    val x = 4\n"
                  "    print(twice(if x > 3 then x else 0))\n"
                  "    print(if x == 4 then \"four\" else \"other\")",
        .output = "8four",
    },
    {
        .name = "control_if_expression_block_branches",
        .desc = "branches are blocks with local definitions; last expression is the value",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val n = 5\n"
                  "    val r = if n > 3 then\n"
                  "        val t = n * 10\n"
                  "        t + 1\n"
                  "    else\n"
                  "        val t = n * 100\n"
                  "        t + 2\n"
                  "    print(r)",
        .output = "51",
    },
    {
        .name = "control_recursive_if_expression",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fact(n: Int): Int = if n <= 1 then 1 else n * fact(n - 1)\n"
                  "def fib(n: Int): Int = if n < 2 then n else fib(n - 1) + fib(n - 2)\n"
                  "@main def run(): Unit =\n"
                  "    print(fact(6))\n"
                  "    print(\" \")\n"
                  "    print(fib(10))",
        .output = "720 55",
    },
    {
        .name = "control_oneline_if_statement_bodies",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 3\n"
                  "    if x > 0 then print(\"pos\") else print(\"neg\")\n"
                  "    if x > 5 then print(\"big\") else print(\"|small\")\n"
                  "    if x == 3 then print(\"|three\")",
        .output = "pos|small|three",
    },
    {
        .name = "control_for_to",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 5 do\n"
                  "        print(i)",
        .output = "12345",
    },
    {
        .name = "control_for_until",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 0 until 5 do\n"
                  "        print(i)\n"
                  "    print(\"|\")\n"
                  "    for i <- 1 until 1 do\n"
                  "        print(\"never\")\n"
                  "    print(\"|\")\n"
                  "    for i <- 3 to 3 do\n"
                  "        print(i)",
        .output = "01234||3",
    },
    {
        .name = "control_for_by_positive",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 10 by 2 do\n"
                  "        print(i)\n"
                  "    print(\"|\")\n"
                  "    for i <- 1 to 10 by 3 do\n"
                  "        print(i)",
        .output = "13579|14710",
    },
    {
        .name = "control_for_by_negative",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 10 to 1 by -3 do\n"
                  "        print(i)\n"
                  "        print(\",\")\n"
                  "    print(\"|\")\n"
                  "    for i <- 5 to 1 by -1 do\n"
                  "        print(i)\n"
                  "    print(\"|\")\n"
                  "    for i <- 1 to 5 by -1 do\n"
                  "        print(\"never\")",
        .output = "10,7,4,1,|54321|",
    },
    {
        .name = "control_for_empty_range",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 5 to 1 do\n"
                  "        print(\"never\")\n"
                  "    print(\"ok\")",
        .output = "ok",
    },
    {
        .name = "control_for_oneline_body",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 3 do print(i)\n"
                  "    print(\"|\")\n"
                  "    for i <- 1 to 10 by 2 do print(i)",
        .output = "123|13579",
    },
    {
        .name = "control_for_guards_multiline",
        .desc = "spec example of multi-line for with guards",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val limit = 10\n"
                  "    for\n"
                  "        i <- 0 until limit\n"
                  "        if i != 3\n"
                  "        if i < 8\n"
                  "    do\n"
                  "        print(i)",
        .output = "0124567",
    },
    {
        .name = "control_for_guard_oneline",
        .desc = "one-line for with guards (for i <- a to b if cond do body), valid Scala 3 syntax",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 20 if i / 2 * 2 == i if i > 10 do\n"
                  "        print(i)\n"
                  "        print(\",\")",
        .output = "12,14,16,18,20,",
    },
    {
        .name = "control_for_guard_boolean_function",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def isPrime(n: Int): Boolean =\n"
                  "    if n < 2 then\n"
                  "        return false\n"
                  "    var d = 2\n"
                  "    while d * d <= n do\n"
                  "        if n / d * d == n then\n"
                  "            return false\n"
                  "        d = d + 1\n"
                  "    return true\n"
                  "@main def run(): Unit =\n"
                  "    for\n"
                  "        i <- 1 to 30\n"
                  "        if isPrime(i)\n"
                  "    do\n"
                  "        print(i)\n"
                  "        print(\" \")\n"
                  "    print(\"|\")",
        .output = "2 3 5 7 11 13 17 19 23 29 |",
    },
    {
        .name = "control_for_bounds_evaluated_once",
        .desc = "changing bound variable inside body does not change iteration count",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def noisy(x: Int): Int =\n"
                  "    print(\"e\")\n"
                  "    x\n"
                  "@main def run(): Unit =\n"
                  "    var n = 3\n"
                  "    for i <- 1 to n do\n"
                  "        n = n + 1\n"
                  "        print(i)\n"
                  "    print(\"|\")\n"
                  "    print(n)\n"
                  "    print(\"|\")\n"
                  "    for i <- noisy(1) to noisy(3) by noisy(1) do\n"
                  "        print(i)",
        .output = "123|6|eee123",
    },
    {
        .name = "control_for_expression_bounds",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 2\n"
                  "    val b = 4\n"
                  "    for i <- a * 2 to b * 2 + 1 by a do\n"
                  "        print(i)",
        .output = "468",
    },
    {
        .name = "control_for_nested",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 3 do\n"
                  "        for j <- 1 to i do\n"
                  "            print(j)\n"
                  "        print(\";\")",
        .output = "1;12;123;",
    },
    {
        .name = "control_for_shadowing_outer_variable",
        .desc = "loop variable is new; outer variable of the same name untouched",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = 100\n"
                  "    for i <- 1 to 3 do\n"
                  "        print(i)\n"
                  "    print(\"|\")\n"
                  "    print(i)",
        .output = "123|100",
    },
    {
        .name = "control_for_defs_in_body",
        .desc = "variables defined in for body each iteration",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var total = 0\n"
                  "    for i <- 1 to 4 do\n"
                  "        val sq = i * i\n"
                  "        var tmp = sq\n"
                  "        tmp = tmp + 1\n"
                  "        total = total + tmp\n"
                  "    print(total)",
        .output = "34",
    },
    {
        .name = "control_for_return_inside",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def firstMultiple(k: Int): Int =\n"
                  "    for i <- 1 to 100 do\n"
                  "        if i / k * k == i && i > 10 then\n"
                  "            return i\n"
                  "    return -1\n"
                  "@main def run(): Unit =\n"
                  "    print(firstMultiple(7))\n"
                  "    print(\" \")\n"
                  "    print(firstMultiple(1000))",
        .output = "14 -1",
    },
    {
        .name = "control_for_negative_bounds",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- -2 to 2 do\n"
                  "        print(i)\n"
                  "        print(\",\")",
        .output = "-2,-1,0,1,2,",
    },
    {
        .name = "control_for_runtime_step_zero",
        .desc = "non-literal zero step must end with runtime error 40",
        .compile = {1, {0}},
        .run = {1, {40}},
        .source = "import ifj26.*\n"
                  "def loop(s: Int): Unit =\n"
                  "    for i <- 1 to 5 by s do\n"
                  "        print(i)\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\")\n"
                  "    loop(0)\n"
                  "    print(\"b\")",
        .output = "a",
    },
    {
        .name = "control_while_with_for_inside",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var k = 0\n"
                  "    while k < 2 do\n"
                  "        for i <- 0 until 3 do\n"
                  "            print(k * 10 + i)\n"
                  "            print(\" \")\n"
                  "        k = k + 1\n"
                  "    print(\"|\")",
        .output = "0 1 2 10 11 12 |",
    },
};

const size_t e2e_10_ext_control_count = sizeof(e2e_10_ext_control) / sizeof(e2e_10_ext_control[0]);
