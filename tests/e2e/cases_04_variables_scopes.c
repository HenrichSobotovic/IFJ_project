/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_04_variables_scopes.c
 * @brief End-to-end tests: val/var, typed and inferred variables, shadowing, definitions inside
 *        loops.
 */

#include "e2e.h"

const E2ETest e2e_04_variables_scopes[] = {
    {
        .name = "var_typed_declarations",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a: Int = 1\n"
                  "    val s: String = \"x\"\n"
                  "    val d: Double = 2.5\n"
                  "    var u: Unit = ()\n"
                  "    var b: Int = a + 1\n"
                  "    print(a)\n"
                  "    print(s)\n"
                  "    print(d)\n"
                  "    print(u)\n"
                  "    print(b)",
        .output = "1x0x1.4p+1()2",
    },
    {
        .name = "var_inferred_types",
        .desc = "types inferred from initializer are used for later operations",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = 7\n"
                  "    val d = 7.0\n"
                  "    val s = \"7\"\n"
                  "    print(i / 2)\n"
                  "    print(\"|\")\n"
                  "    print(d / 2)\n"
                  "    print(\"|\")\n"
                  "    print(s + s)",
        .output = "3|0x1.cp+1|77",
    },
    {
        .name = "var_reassign_many_times",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    x = 2\n"
                  "    x = x + x\n"
                  "    x = x * x\n"
                  "    print(x)\n"
                  "    var s = \"a\"\n"
                  "    s = s + \"b\"\n"
                  "    s = s + s\n"
                  "    print(s)",
        .output = "16abab",
    },
    {
        .name = "var_shadowing_in_if_branch",
        .desc = "shadowing in sub-block, outer value visible again after the block",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    if x == 1 then\n"
                  "        val x = \"inner\"\n"
                  "        print(x)\n"
                  "    else\n"
                  "        val x = 2.5\n"
                  "        print(x)\n"
                  "    print(x)",
        .output = "inner1",
    },
    {
        .name = "var_shadowing_else_branch_other_type",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    if x != 1 then\n"
                  "        val x = \"inner\"\n"
                  "        print(x)\n"
                  "    else\n"
                  "        val x = 2.5\n"
                  "        print(x)\n"
                  "    print(x)",
        .output = "0x1.4p+11",
    },
    {
        .name = "var_shadowing_multi_level",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val v = 1\n"
                  "    print(v)\n"
                  "    if v < 10 then\n"
                  "        val v = 2\n"
                  "        print(v)\n"
                  "        if v < 10 then\n"
                  "            val v = 3\n"
                  "            print(v)\n"
                  "            if v < 10 then\n"
                  "                val v = \"four\"\n"
                  "                print(v)\n"
                  "            else\n"
                  "                ()\n"
                  "            print(v)\n"
                  "        else\n"
                  "            ()\n"
                  "        print(v)\n"
                  "    else\n"
                  "        ()\n"
                  "    print(v)",
        .output = "123four321",
    },
    {
        .name = "var_shadowing_inner_var_not_affect_outer",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    if x == 1 then\n"
                  "        var x = 5\n"
                  "        x = 6\n"
                  "        print(x)\n"
                  "    else\n"
                  "        ()\n"
                  "    print(x)",
        .output = "61",
    },
    {
        .name = "var_outer_modified_in_inner_block",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var c = 0\n"
                  "    if c == 0 then\n"
                  "        c = c + 1\n"
                  "        if c == 1 then\n"
                  "            c = c + 10\n"
                  "        else\n"
                  "            ()\n"
                  "    else\n"
                  "        ()\n"
                  "    print(c)",
        .output = "11",
    },
    {
        .name = "var_defined_in_loop_body",
        .desc = "variable definition executed in every iteration (DEFVAR must not be repeated)",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 5 do\n"
                  "        val t = i * 2\n"
                  "        var u = t + 1\n"
                  "        u = u * 10\n"
                  "        print(u)\n"
                  "        print(\",\")\n"
                  "        i = i + 1",
        .output = "10,30,50,70,90,",
    },
    {
        .name = "var_defined_in_nested_loops",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 3 do\n"
                  "        val row = i * 10\n"
                  "        var j = 0\n"
                  "        while j < 3 do\n"
                  "            val cell = row + j\n"
                  "            print(cell)\n"
                  "            print(\",\")\n"
                  "            j = j + 1\n"
                  "        i = i + 1",
        .output = "0,1,2,10,11,12,20,21,22,",
    },
    {
        .name = "var_defined_in_if_inside_loop",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 6 do\n"
                  "        if i / 2 * 2 == i then\n"
                  "            val kind = \"e\"\n"
                  "            print(kind)\n"
                  "        else\n"
                  "            val kind = \"o\"\n"
                  "            print(kind)\n"
                  "        i = i + 1",
        .output = "eoeoeo",
    },
    {
        .name = "var_shadow_in_loop_body",
        .desc = "shadowing an outer variable inside a loop body",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 100\n"
                  "    var i = 0\n"
                  "    while i < 3 do\n"
                  "        val x = i\n"
                  "        print(x)\n"
                  "        i = i + 1\n"
                  "    print(x)",
        .output = "012100",
    },
    {
        .name = "var_shadow_parameter_in_subblock",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int =\n"
                  "    if x > 0 then\n"
                  "        val x = 10\n"
                  "        print(x)\n"
                  "    else\n"
                  "        print(x)\n"
                  "    x\n"
                  "@main def run(): Unit =\n"
                  "    print(f(5))\n"
                  "    print(f(-1))",
        .output = "105-1-1",
    },
    {
        .name = "var_same_names_in_different_functions",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a(): Int =\n"
                  "    val x = 1\n"
                  "    val y = 2\n"
                  "    x + y\n"
                  "def b(): Int =\n"
                  "    val x = 10\n"
                  "    val y = 20\n"
                  "    x + y\n"
                  "def c(x: Int, y: Int): Int = x * y\n"
                  "@main def run(): Unit =\n"
                  "    val x = a()\n"
                  "    val y = b()\n"
                  "    print(c(x, y))",
        .output = "90",
    },
    {
        .name = "var_many_locals",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val v01 = 1\n"
                  "    val v02 = v01 + 1\n"
                  "    val v03 = v02 + 1\n"
                  "    val v04 = v03 + 1\n"
                  "    val v05 = v04 + 1\n"
                  "    val v06 = v05 + 1\n"
                  "    val v07 = v06 + 1\n"
                  "    val v08 = v07 + 1\n"
                  "    val v09 = v08 + 1\n"
                  "    val v10 = v09 + 1\n"
                  "    val v11 = v10 + 1\n"
                  "    val v12 = v11 + 1\n"
                  "    val v13 = v12 + 1\n"
                  "    val v14 = v13 + 1\n"
                  "    val v15 = v14 + 1\n"
                  "    val v16 = v15 + 1\n"
                  "    val v17 = v16 + 1\n"
                  "    val v18 = v17 + 1\n"
                  "    val v19 = v18 + 1\n"
                  "    val v20 = v19 + 1\n"
                  "    var total = v01 + v02 + v03 + v04 + v05 + v06 + v07 + v08 + v09 + v10\n"
                  "    total = total + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20\n"
                  "    print(total)",
        .output = "210",
    },
    {
        .name = "var_init_from_function_call",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def five(): Int = 5\n"
                  "def greet(n: String): String = \"hi \" + n\n"
                  "@main def run(): Unit =\n"
                  "    val a = five()\n"
                  "    var b: Int = five()\n"
                  "    b = five()\n"
                  "    val s = greet(\"bob\")\n"
                  "    var t = greet(s)\n"
                  "    t = greet(\"x\")\n"
                  "    print(a + b)\n"
                  "    print(s)\n"
                  "    print(t)",
        .output = "10hi bobhi x",
    },
    {
        .name = "var_unit_from_unit_function",
        .desc = "variable initialized by call of a Unit function holds ()",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def nothing(): Unit =\n"
                  "    print(\"side\")\n"
                  "@main def run(): Unit =\n"
                  "    val r = nothing()\n"
                  "    print(r)",
        .output = "side()",
    },
    {
        .name = "var_while_scope_new_each_time",
        .desc = "shadowing var inside loop starts fresh each iteration",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 3 do\n"
                  "        var acc = 0\n"
                  "        acc = acc + i\n"
                  "        print(acc)\n"
                  "        i = i + 1",
        .output = "012",
    },
};

const size_t e2e_04_variables_scopes_count =
    sizeof(e2e_04_variables_scopes) / sizeof(e2e_04_variables_scopes[0]);
