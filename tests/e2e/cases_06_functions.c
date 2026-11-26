/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_06_functions.c
 * @brief End-to-end tests: calls, recursion, mutual recursion, return rules, Unit semantics,
 *        inferred types.
 */

#include "e2e.h"

const E2ETest e2e_06_functions[] = {
    {
        .name = "fn_spec_factorial_iterative",
        .desc = "example program from the specification",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "5",
        .source = "import ifj26.*\n"
                  "def factorial(n: Int): Int =\n"
                  "    var result = 1\n"
                  "    var i: Int = n // uvedeni typu je nepovinne\n"
                  "    while i > 1 do\n"
                  "        result = result * i\n"
                  "        i = i - 1\n"
                  "    result // posledni vyraz v tele funkce urci navratovou hodnotu\n"
                  "@main def runFoo(): Unit =\n"
                  "    val n = readInt()\n"
                  "    val result = factorial(n)\n"
                  "    print(result)\n"
                  "    print(\"\\n\")",
        .output = "120\n",
    },
    {
        .name = "fn_factorial_recursive_base",
        .desc = "recursion with only terms as arguments (base assignment)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fact(n: Int): Int =\n"
                  "    if n < 2 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        val m = n - 1\n"
                  "        val r = fact(m)\n"
                  "        return n * r\n"
                  "@main def run(): Unit =\n"
                  "    val a = fact(0)\n"
                  "    val b = fact(1)\n"
                  "    val c = fact(5)\n"
                  "    val d = fact(10)\n"
                  "    print(a)\n"
                  "    print(\" \")\n"
                  "    print(b)\n"
                  "    print(\" \")\n"
                  "    print(c)\n"
                  "    print(\" \")\n"
                  "    print(d)",
        .output = "1 1 120 3628800",
    },
    {
        .name = "fn_fibonacci_recursive",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fib(n: Int): Int =\n"
                  "    if n < 2 then\n"
                  "        return n\n"
                  "    else\n"
                  "        val a = n - 1\n"
                  "        val b = n - 2\n"
                  "        val x = fib(a)\n"
                  "        val y = fib(b)\n"
                  "        return x + y\n"
                  "@main def run(): Unit =\n"
                  "    val r = fib(20)\n"
                  "    print(r)",
        .output = "6765",
    },
    {
        .name = "fn_mutual_recursion",
        .desc = "mutual recursion, called before definition",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = isEven(10)\n"
                  "    val b = isOdd(7)\n"
                  "    val c = isEven(7)\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)\n"
                  "def isEven(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        val m = n - 1\n"
                  "        return isOdd(m)\n"
                  "def isOdd(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 0\n"
                  "    else\n"
                  "        val m = n - 1\n"
                  "        return isEven(m)",
        .output = "110",
    },
    {
        .name = "fn_ackermann",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def ack(m: Int, n: Int): Int =\n"
                  "    if m == 0 then\n"
                  "        return n + 1\n"
                  "    else\n"
                  "        ()\n"
                  "    val m1 = m - 1\n"
                  "    if n == 0 then\n"
                  "        return ack(m1, 1)\n"
                  "    else\n"
                  "        ()\n"
                  "    val n1 = n - 1\n"
                  "    val inner = ack(m, n1)\n"
                  "    return ack(m1, inner)\n"
                  "@main def run(): Unit =\n"
                  "    val r = ack(2, 3)\n"
                  "    print(r)",
        .output = "9",
    },
    {
        .name = "fn_deep_recursion",
        .desc = "2000 nested calls, each with its own frame",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sumTo(n: Int): Int =\n"
                  "    if n == 0 then\n"
                  "        return 0\n"
                  "    else\n"
                  "        val m = n - 1\n"
                  "        val rest = sumTo(m)\n"
                  "        return n + rest\n"
                  "@main def run(): Unit =\n"
                  "    val r = sumTo(2000)\n"
                  "    print(r)",
        .output = "2001000",
    },
    {
        .name = "fn_locals_preserved_across_recursion",
        .desc = "locals of caller must survive recursive calls",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def walk(n: Int): Unit =\n"
                  "    val before = n * 10\n"
                  "    if n > 0 then\n"
                  "        val m = n - 1\n"
                  "        walk(m)\n"
                  "    else\n"
                  "        ()\n"
                  "    print(before)\n"
                  "    print(\",\")\n"
                  "@main def run(): Unit =\n"
                  "    walk(3)",
        .output = "0,10,20,30,",
    },
    {
        .name = "fn_many_params",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source =
            "import ifj26.*\n"
            "def sum8(a: Int, b: Int, c: Int, d: Int, e: Int, f: Int, g: Int, h: Int): Int =\n"
            "    a * 1 + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8\n"
            "@main def run(): Unit =\n"
            "    val r = sum8(1, 1, 1, 1, 1, 1, 1, 1)\n"
            "    val q = sum8(8, 7, 6, 5, 4, 3, 2, 1)\n"
            "    print(r)\n"
            "    print(\" \")\n"
            "    print(q)",
        .output = "36 120",
    },
    {
        .name = "fn_param_order",
        .desc = "arguments bound to parameters in correct order",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sub(a: Int, b: Int): Int = a - b\n"
                  "def cat3(x: String, y: String, z: String): String = x + y + z\n"
                  "@main def run(): Unit =\n"
                  "    val r = sub(10, 3)\n"
                  "    print(r)\n"
                  "    val s = cat3(\"a\", \"b\", \"c\")\n"
                  "    print(s)",
        .output = "7abc",
    },
    {
        .name = "fn_mixed_type_params",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def describe(name: String, age: Int, h: Double, u: Unit): Unit =\n"
                  "    print(name)\n"
                  "    print(age)\n"
                  "    print(h)\n"
                  "    print(u)\n"
                  "@main def run(): Unit =\n"
                  "    describe(\"x\", 3, 2.5, ())",
        .output = "x30x1.4p+1()",
    },
    {
        .name = "fn_int_arg_to_double_param",
        .desc = "Int argument implicitly widened to Double parameter",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def half(x: Double): Double = x / 2\n"
                  "@main def run(): Unit =\n"
                  "    val a = half(5)\n"
                  "    val i = 3\n"
                  "    val b = half(i)\n"
                  "    print(a)\n"
                  "    print(\"|\")\n"
                  "    print(b)",
        .output = "0x1.4p+1|0x1.8p+0",
    },
    {
        .name = "fn_int_value_for_double_return",
        .desc = "Int result widened to declared Double return type (implicit and return)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Double = 5\n"
                  "def g(): Double =\n"
                  "    return 3\n"
                  "def h(x: Int): Double =\n"
                  "    x\n"
                  "@main def run(): Unit =\n"
                  "    val a = f()\n"
                  "    val b = g()\n"
                  "    val c = h(4)\n"
                  "    print(a)\n"
                  "    print(\"|\")\n"
                  "    print(b)\n"
                  "    print(\"|\")\n"
                  "    print(c)",
        .output = "0x1.4p+2|0x1.8p+1|0x1p+2",
    },
    {
        .name = "fn_inferred_return_types",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def i() = 5\n"
                  "def s() = \"str\"\n"
                  "def d(x: Int) = x * 2.0\n"
                  "def u() =\n"
                  "    print(\"u\")\n"
                  "@main def run(): Unit =\n"
                  "    val a = i()\n"
                  "    val b = s()\n"
                  "    val c = d(3)\n"
                  "    val e = u()\n"
                  "    print(a / 2)\n"
                  "    print(b + b)\n"
                  "    print(c)\n"
                  "    print(e)",
        .output = "u2strstr0x1.8p+2()",
    },
    {
        .name = "fn_unit_return_discards_value",
        .desc = "explicit Unit return type discards the body value, also for return",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Unit = 42\n"
                  "def g(): Unit =\n"
                  "    return 5\n"
                  "def h(): Unit =\n"
                  "    print(\"h\")\n"
                  "    \"ignored\"\n"
                  "@main def run(): Unit =\n"
                  "    val a = f()\n"
                  "    val b = g()\n"
                  "    val c = h()\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)",
        .output = "h()()()",
    },
    {
        .name = "fn_block_ending_with_definition_is_unit",
        .desc = "block ending with var definition, assignment or loop yields ()",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a() =\n"
                  "    val x = 5\n"
                  "def b() =\n"
                  "    var y = 1\n"
                  "    y = 2\n"
                  "def c() =\n"
                  "    var i = 0\n"
                  "    while i < 2 do\n"
                  "        i = i + 1\n"
                  "@main def run(): Unit =\n"
                  "    val x = a()\n"
                  "    val y = b()\n"
                  "    val z = c()\n"
                  "    print(x)\n"
                  "    print(y)\n"
                  "    print(z)",
        .output = "()()()",
    },
    {
        .name = "fn_if_all_unit_branches_infers_unit",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def show(x: Int) =\n"
                  "    if x < 0 then\n"
                  "        print(\"neg\")\n"
                  "    else\n"
                  "        print(\"pos\")\n"
                  "@main def run(): Unit =\n"
                  "    val r = show(-1)\n"
                  "    print(r)",
        .output = "neg()",
    },
    {
        .name = "fn_if_all_branches_return",
        .desc = "function body ends with if whose all branches end with return",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sign(x: Int): Int =\n"
                  "    if x < 0 then\n"
                  "        return -1\n"
                  "    else\n"
                  "        if x == 0 then\n"
                  "            return 0\n"
                  "        else\n"
                  "            return 1\n"
                  "@main def run(): Unit =\n"
                  "    val a = sign(-5)\n"
                  "    val b = sign(0)\n"
                  "    val c = sign(5)\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)",
        .output = "-101",
    },
    {
        .name = "fn_last_call_is_return_value",
        .desc = "call as last statement of block gives the return value",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def inner(x: Int): Int = x * 3\n"
                  "def outer(x: Int): Int =\n"
                  "    print(\"o\")\n"
                  "    inner(x)\n"
                  "def oneLine(x: Int): Int = inner(x)\n"
                  "@main def run(): Unit =\n"
                  "    val r = outer(4)\n"
                  "    val q = oneLine(5)\n"
                  "    print(r)\n"
                  "    print(q)",
        .output = "o1215",
    },
    {
        .name = "fn_return_value_from_call",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def twice(x: Int): Int = x * 2\n"
                  "def f(x: Int): Int =\n"
                  "    return twice(x)\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(21)\n"
                  "    print(r)",
        .output = "42",
    },
    {
        .name = "fn_call_statement_ignores_result",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def loud(x: Int): Int =\n"
                  "    print(x)\n"
                  "    x * 100\n"
                  "@main def run(): Unit =\n"
                  "    loud(1)\n"
                  "    loud(2)\n"
                  "    print(\"|\")",
        .output = "12|",
    },
    {
        .name = "fn_unit_param",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def u(x: Unit): Unit = print(x)\n"
                  "@main def run(): Unit =\n"
                  "    u(())\n"
                  "    val v = ()\n"
                  "    u(v)",
        .output = "()()",
    },
    {
        .name = "fn_string_function_chain",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def wrap(s: String): String = \"[\" + s + \"]\"\n"
                  "@main def run(): Unit =\n"
                  "    val a = wrap(\"x\")\n"
                  "    val b = wrap(a)\n"
                  "    val c = wrap(b)\n"
                  "    print(c)",
        .output = "[[[x]]]",
    },
    {
        .name = "fn_parameters_by_value",
        .desc = "callee works on copies; caller variables unchanged",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def addOne(x: Int): Int =\n"
                  "    var y = x\n"
                  "    y = y + 1\n"
                  "    y\n"
                  "@main def run(): Unit =\n"
                  "    var x = 5\n"
                  "    val r = addOne(x)\n"
                  "    print(x)\n"
                  "    print(r)",
        .output = "56",
    },
    {
        .name = "fn_unused_function",
        .desc = "function never called is compiled but not executed",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def neverCalled(): Unit =\n"
                  "    print(\"NEVER\")\n"
                  "@main def run(): Unit =\n"
                  "    print(\"ok\")",
        .output = "ok",
    },
    {
        .name = "fn_unreachable_code_after_return",
        .desc = "statements after return are not executed",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    return 1\n"
                  "    print(\"dead\")\n"
                  "    2\n"
                  "@main def run(): Unit =\n"
                  "    val r = f()\n"
                  "    print(r)",
        .output = "1",
    },
    {
        .name = "fn_unit_function_without_type_call_chain",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a(): Unit =\n"
                  "    print(\"a\")\n"
                  "    b()\n"
                  "def b(): Unit =\n"
                  "    print(\"b\")\n"
                  "    c()\n"
                  "def c(): Unit =\n"
                  "    print(\"c\")\n"
                  "@main def run(): Unit =\n"
                  "    a()\n"
                  "    c()",
        .output = "abcc",
    },
    {
        .name = "fn_recursive_unit_with_explicit_type",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def countdown(n: Int): Unit =\n"
                  "    print(n)\n"
                  "    if n > 0 then\n"
                  "        val m = n - 1\n"
                  "        countdown(m)\n"
                  "    else\n"
                  "        print(\"!\")\n"
                  "@main def run(): Unit =\n"
                  "    countdown(5)",
        .output = "543210!",
    },
};

const size_t e2e_06_functions_count = sizeof(e2e_06_functions) / sizeof(e2e_06_functions[0]);
