/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_08_ext_funexp.c
 * @brief End-to-end tests: FUNEXP - calls inside expressions, evaluation order.
 */

#include "e2e.h"

const E2ETest e2e_08_ext_funexp[] = {
    {
        .name = "funexp_spec_example",
        .desc = "example from FUNEXP specification",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "4",
        .source = "import ifj26.*\n"
                  "def factorial(n: Int): Int =\n"
                  "    var result = 1\n"
                  "    var i = n\n"
                  "    while i > 1 do\n"
                  "        result = result * i\n"
                  "        i = i - 1\n"
                  "    result\n"
                  "@main def run(): Unit =\n"
                  "    val result = 2 * factorial(readInt() + 1)\n"
                  "    print(toStr(result + strLength(subStr(\"abcd\", 1, 3))))",
        .output = "242",
    },
    {
        .name = "funexp_nested_calls",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int = x + 1\n"
                  "def g(x: Int): Int = x * 2\n"
                  "def h(x: Int): Int = x - 3\n"
                  "@main def run(): Unit =\n"
                  "    print(f(g(h(10))))\n"
                  "    print(\" \")\n"
                  "    print(h(g(f(10))))\n"
                  "    print(\" \")\n"
                  "    print(f(f(f(f(f(0))))))",
        .output = "15 19 5",
    },
    {
        .name = "funexp_recursion_in_expression",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fact(n: Int): Int =\n"
                  "    if n <= 1 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        return n * fact(n - 1)\n"
                  "def fib(n: Int): Int =\n"
                  "    if n < 2 then\n"
                  "        return n\n"
                  "    else\n"
                  "        return fib(n - 1) + fib(n - 2)\n"
                  "@main def run(): Unit =\n"
                  "    print(fact(10))\n"
                  "    print(\" \")\n"
                  "    print(fib(15))",
        .output = "3628800 610",
    },
    {
        .name = "funexp_left_operand_survives_call",
        .desc = "value computed before a recursive call in the same expression must survive it",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sumA(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 0\n"
                  "    else\n"
                  "        return n + sumA(n - 1)\n"
                  "def sumB(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 0\n"
                  "    else\n"
                  "        return sumB(n - 1) + n\n"
                  "def mix(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        val local = n * 10\n"
                  "        return local + mix(n - 1) * 2 + local\n"
                  "@main def run(): Unit =\n"
                  "    print(sumA(100))\n"
                  "    print(\" \")\n"
                  "    print(sumB(100))\n"
                  "    print(\" \")\n"
                  "    print(mix(3))",
        .output = "5050 5050 228",
    },
    {
        .name = "funexp_argument_evaluation_order",
        .desc = "arguments evaluated left to right",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def p(x: Int): Int =\n"
                  "    print(x)\n"
                  "    x\n"
                  "def sum3(a: Int, b: Int, c: Int): Int = a * 100 + b * 10 + c\n"
                  "@main def run(): Unit =\n"
                  "    val r = sum3(p(1), p(2), p(3))\n"
                  "    print(\"=\")\n"
                  "    print(r)",
        .output = "123=123",
    },
    {
        .name = "funexp_operand_evaluation_order",
        .desc = "operands evaluated left to right regardless of precedence",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def p(x: Int): Int =\n"
                  "    print(x)\n"
                  "    x\n"
                  "@main def run(): Unit =\n"
                  "    val r = p(1) + p(2) * p(3)\n"
                  "    print(\"=\")\n"
                  "    print(r)\n"
                  "    print(\" \")\n"
                  "    val q = (p(4) - p(5)) * p(6)\n"
                  "    print(\"=\")\n"
                  "    print(q)",
        .output = "123=7 456=-6",
    },
    {
        .name = "funexp_call_in_condition",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sq(x: Int): Int = x * x\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while sq(i) < 50 do\n"
                  "        i = i + 1\n"
                  "    print(i)\n"
                  "    if sq(3) == 9 then\n"
                  "        print(\"y\")\n"
                  "    else\n"
                  "        print(\"n\")",
        .output = "8y",
    },
    {
        .name = "funexp_expression_args_with_widening",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def half(x: Double): Double = x / 2\n"
                  "@main def run(): Unit =\n"
                  "    print(half(2 + 3))\n"
                  "    print(\"|\")\n"
                  "    print(half(1.5 * 2))",
        .output = "0x1.4p+1|0x1.8p+0",
    },
    {
        .name = "funexp_builtins_in_expressions",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abcdef\"\n"
                  "    print(strLength(s) * 2)\n"
                  "    print(\" \")\n"
                  "    print(ord(s, 1 + 1))\n"
                  "    print(\" \")\n"
                  "    print(chr(65 + 2) + chr(ord(\"a\", 0) + 1))\n"
                  "    print(\" \")\n"
                  "    print(subStr(s, strLength(s) - 2, strLength(s)))\n"
                  "    print(\" \")\n"
                  "    print(toStr(toInt(toInt(3.7) * 1.5)))",
        .output = "12 99 Cb ef 4",
    },
    {
        .name = "funexp_string_reverse",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def reverse(s: String): String =\n"
                  "    var out = \"\"\n"
                  "    var i = strLength(s) - 1\n"
                  "    while i >= 0 do\n"
                  "        out = out + subStr(s, i, i + 1)\n"
                  "        i = i - 1\n"
                  "    out\n"
                  "@main def run(): Unit =\n"
                  "    print(reverse(\"Hello, World!\"))\n"
                  "    print(\"|\")\n"
                  "    print(reverse(\"\"))\n"
                  "    print(\"|\")\n"
                  "    print(reverse(reverse(\"abc\")))",
        .output = "!dlroW ,olleH||abc",
    },
    {
        .name = "funexp_print_of_print",
        .desc = "Unit value of inner call printed as ()",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(print(\"x\"))",
        .output = "x()",
    },
    {
        .name = "funexp_return_expression_with_call",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def g(x: Int): Int = x * 3\n"
                  "def f(x: Int): Int =\n"
                  "    return g(x) + g(x + 1) - 1\n"
                  "@main def run(): Unit =\n"
                  "    print(f(2))",
        .output = "14",
    },
    {
        .name = "funexp_call_in_assignment_and_concat",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def name(i: Int): String = \"n\" + toStr(i)\n"
                  "@main def run(): Unit =\n"
                  "    var s = \"\"\n"
                  "    var i = 0\n"
                  "    while i < 4 do\n"
                  "        s = s + name(i) + \";\"\n"
                  "        i = i + 1\n"
                  "    print(s)",
        .output = "n0;n1;n2;n3;",
    },
    {
        .name = "funexp_gcd_recursive",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def mod(a: Int, b: Int): Int = a - a / b * b\n"
                  "def gcd(a: Int, b: Int): Int =\n"
                  "    if b == 0 then\n"
                  "        return a\n"
                  "    else\n"
                  "        return gcd(b, mod(a, b))\n"
                  "@main def run(): Unit =\n"
                  "    print(gcd(48, 18))\n"
                  "    print(\" \")\n"
                  "    print(gcd(17, 5))\n"
                  "    print(\" \")\n"
                  "    print(gcd(100, 75))",
        .output = "6 1 25",
    },
    {
        .name = "funexp_unary_minus_on_call",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def five(): Int = 5\n"
                  "@main def run(): Unit =\n"
                  "    print(-five())\n"
                  "    print(\" \")\n"
                  "    print(-five() * -five())\n"
                  "    print(\" \")\n"
                  "    print(10 - -five())",
        .output = "-5 25 15",
    },
};

const size_t e2e_08_ext_funexp_count = sizeof(e2e_08_ext_funexp) / sizeof(e2e_08_ext_funexp[0]);
