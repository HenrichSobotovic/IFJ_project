/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_09_ext_boolthen.c
 * @brief End-to-end tests: BOOLTHEN - Boolean type, logical operators, short-circuit, else if,
 *        readBoolean.
 */

#include "e2e.h"

const E2ETest e2e_09_ext_boolthen[] = {
    {
        .name = "bool_literals_print",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(true)\n"
                  "    print(\" \")\n"
                  "    print(false)\n"
                  "    print(\" \")\n"
                  "    print(toStr(true) + toStr(false))",
        .output = "true false truefalse",
    },
    {
        .name = "bool_variables_and_types",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a: Boolean = true\n"
                  "    val b = 1 < 2\n"
                  "    var c = false\n"
                  "    c = a\n"
                  "    val d: Boolean = 3 == 4\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)\n"
                  "    print(d)",
        .output = "truetruetruefalse",
    },
    {
        .name = "bool_relational_values",
        .desc = "result of every relational operator printed directly",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(1 < 2)\n"
                  "    print(1 > 2)\n"
                  "    print(2 <= 2)\n"
                  "    print(2 >= 3)\n"
                  "    print(1 == 1)\n"
                  "    print(1 != 1)\n"
                  "    print(\"a\" < \"b\")\n"
                  "    print(1.5 == 1.5)\n"
                  "    print(2 == 2.0)",
        .output = "truefalsetruefalsetruefalsetruetruetrue",
    },
    {
        .name = "bool_not_and_or",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val t = true\n"
                  "    val f = false\n"
                  "    print(!t)\n"
                  "    print(!f)\n"
                  "    print(t && f)\n"
                  "    print(t && t)\n"
                  "    print(f || f)\n"
                  "    print(f || t)\n"
                  "    print(!!t)",
        .output = "falsetruefalsetruefalsetruetrue",
    },
    {
        .name = "bool_precedence",
        .desc = "! > relational > && > ||",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(true || false && false)\n"
                  "    print(\",\")\n"
                  "    print((true || false) && false)\n"
                  "    print(\",\")\n"
                  "    print(!true || true)\n"
                  "    print(\",\")\n"
                  "    print(!(true || true))\n"
                  "    print(\",\")\n"
                  "    print(1 < 2 && 3 > 4)\n"
                  "    print(\",\")\n"
                  "    print(1 < 2 || 3 > 4 && 5 > 6)\n"
                  "    print(\",\")\n"
                  "    print(1 < 2 == true)\n"
                  "    print(\",\")\n"
                  "    print(false == 1 > 2)\n"
                  "    print(\",\")\n"
                  "    print(!(1 < 2) == false)",
        .output = "true,false,true,false,false,true,true,true,true",
    },
    {
        .name = "bool_equality",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = true\n"
                  "    val b = false\n"
                  "    print(a == b)\n"
                  "    print(a != b)\n"
                  "    print(a == true)\n"
                  "    print(b == false)\n"
                  "    print((1 < 2) == (2 < 3))",
        .output = "falsetruetruetruetrue",
    },
    {
        .name = "bool_short_circuit",
        .desc = "&& and || do not evaluate right operand when not needed",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def side(name: String, v: Boolean): Boolean =\n"
                  "    print(name)\n"
                  "    v\n"
                  "@main def run(): Unit =\n"
                  "    val a = side(\"A\", false) && side(\"B\", true)\n"
                  "    print(\"|\")\n"
                  "    val b = side(\"C\", true) || side(\"D\", true)\n"
                  "    print(\"|\")\n"
                  "    val c = side(\"E\", true) && side(\"F\", false)\n"
                  "    print(\"|\")\n"
                  "    val d = side(\"G\", false) || side(\"H\", true)\n"
                  "    print(\"|\")\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)\n"
                  "    print(d)",
        .output = "A|C|EF|GH|falsetruefalsetrue",
    },
    {
        .name = "bool_short_circuit_protects_runtime_error",
        .desc = "right operand that would fail at runtime is not evaluated",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val zero = 0\n"
                  "    if zero != 0 && 10 / zero > 1 then\n"
                  "        print(\"bad\")\n"
                  "    else\n"
                  "        print(\"safe\")\n"
                  "    if zero == 0 || 10 / zero > 1 then\n"
                  "        print(\"safe\")\n"
                  "    else\n"
                  "        print(\"bad\")",
        .output = "safesafe",
    },
    {
        .name = "bool_function_params_and_returns",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def isPos(x: Int): Boolean = x > 0\n"
                  "def both(a: Boolean, b: Boolean): Boolean = a && b\n"
                  "def neg(b: Boolean): Boolean =\n"
                  "    return !b\n"
                  "@main def run(): Unit =\n"
                  "    print(isPos(5))\n"
                  "    print(isPos(-5))\n"
                  "    print(both(isPos(1), isPos(2)))\n"
                  "    print(neg(true))\n"
                  "    if isPos(3) then\n"
                  "        print(\"!\")\n"
                  "    else\n"
                  "        print(\"?\")",
        .output = "truefalsetruefalse!",
    },
    {
        .name = "bool_condition_any_boolean_expression",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var running = true\n"
                  "    var n = 0\n"
                  "    while running do\n"
                  "        n = n + 1\n"
                  "        if n == 5 then\n"
                  "            running = false\n"
                  "        else\n"
                  "            ()\n"
                  "    print(n)\n"
                  "    val flag = n > 3\n"
                  "    if flag then\n"
                  "        print(\"big\")\n"
                  "    else\n"
                  "        print(\"small\")",
        .output = "5big",
    },
    {
        .name = "bool_if_without_else",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 3\n"
                  "    if x > 0 then\n"
                  "        print(\"pos\")\n"
                  "    if x < 0 then\n"
                  "        print(\"neg\")\n"
                  "    print(\"|end\")",
        .output = "pos|end",
    },
    {
        .name = "bool_else_if_chain",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def cls(x: Int): Unit =\n"
                  "    if x < 0 then\n"
                  "        print(\"negative\")\n"
                  "    else if x == 0 then\n"
                  "        print(\"zero\")\n"
                  "    else if x < 10 then\n"
                  "        print(\"small\")\n"
                  "    else\n"
                  "        print(\"large\")\n"
                  "@main def run(): Unit =\n"
                  "    cls(-1)\n"
                  "    print(\",\")\n"
                  "    cls(0)\n"
                  "    print(\",\")\n"
                  "    cls(5)\n"
                  "    print(\",\")\n"
                  "    cls(50)",
        .output = "negative,zero,small,large",
    },
    {
        .name = "bool_else_if_without_final_else",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def cls(x: Int): Unit =\n"
                  "    if x < 0 then\n"
                  "        print(\"negative\")\n"
                  "    else if x == 0 then\n"
                  "        print(\"zero\")\n"
                  "@main def run(): Unit =\n"
                  "    cls(-1)\n"
                  "    cls(1)\n"
                  "    cls(0)",
        .output = "negativezero",
    },
    {
        .name = "bool_if_without_else_in_loop",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 10 do\n"
                  "        if i / 3 * 3 == i then\n"
                  "            print(i)\n"
                  "        i = i + 1",
        .output = "0369",
    },
    {
        .name = "bool_if_without_else_as_last_statement",
        .desc = "missing else counts as () branch; function inferred Unit",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def maybe(x: Int) =\n"
                  "    if x > 0 then\n"
                  "        print(\"p\")\n"
                  "@main def run(): Unit =\n"
                  "    val r = maybe(1)\n"
                  "    print(r)\n"
                  "    val s = maybe(0)\n"
                  "    print(s)",
        .output = "p()()",
    },
    {
        .name = "bool_read_boolean",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "true\n"
                 "false\n"
                 "xyz",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = readBoolean()\n"
                  "    val b = readBoolean()\n"
                  "    val c = readBoolean()\n"
                  "    val d = readBoolean()\n"
                  "    print(a)\n"
                  "    print(b)\n"
                  "    print(c)\n"
                  "    print(d)",
        .output = "truefalsefalsefalse",
    },
    {
        .name = "bool_complex_condition",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def isLeap(y: Int): Boolean =\n"
                  "    val m4 = y - y / 4 * 4\n"
                  "    val m100 = y - y / 100 * 100\n"
                  "    val m400 = y - y / 400 * 400\n"
                  "    (m4 == 0 && m100 != 0) || m400 == 0\n"
                  "@main def run(): Unit =\n"
                  "    print(isLeap(1900))\n"
                  "    print(isLeap(2000))\n"
                  "    print(isLeap(2024))\n"
                  "    print(isLeap(2023))",
        .output = "falsetruetruefalse",
    },
    {
        .name = "bool_not_binds_tighter_than_mult",
        .desc = "! applied to boolean variable inside relational/logic mix",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = false\n"
                  "    val x = 2\n"
                  "    print(!b && x * 2 == 4)\n"
                  "    print(!b == true)",
        .output = "truetrue",
    },
};

const size_t e2e_09_ext_boolthen_count =
    sizeof(e2e_09_ext_boolthen) / sizeof(e2e_09_ext_boolthen[0]);
