/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_23_err_types.c
 * @brief End-to-end tests: semantic errors 6 (types), 7 (immutable), 10 (other).
 */

#include "e2e.h"

const E2ETest e2e_23_err_types[] = {
    {
        .name = "type6_main_returns_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Int =\n"
                  "    1",
    },
    {
        .name = "type6_string_plus_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"a\" + 1",
    },
    {
        .name = "type6_int_plus_string",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = 1 + \"a\"",
    },
    {
        .name = "type6_string_minus",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abc\" - \"c\"",
    },
    {
        .name = "type6_string_multiply",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"ab\" * 2",
    },
    {
        .name = "type6_unary_minus_string",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = -\"abc\"",
    },
    {
        .name = "type6_unit_in_arithmetic",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = () + 1",
    },
    {
        .name = "type6_compare_string_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if \"1\" == 1 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "type6_relational_string_double",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if \"1\" < 1.5 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "type6_condition_not_boolean_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "type6_condition_not_boolean_string",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"a\"\n"
                  "    while s do\n"
                  "        print(\"x\")",
    },
    {
        .name = "type6_val_typed_double_to_int",
        .desc = "no implicit Double to Int conversion",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int = 1.5",
    },
    {
        .name = "type6_val_typed_string_to_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int = \"1\"",
    },
    {
        .name = "type6_val_typed_int_to_string",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: String = 1",
    },
    {
        .name = "type6_assign_other_type",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    x = \"s\"",
    },
    {
        .name = "type6_assign_double_to_int_var",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    x = 2.5",
    },
    {
        .name = "type6_assign_call_result_wrong_type",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def s(): String = \"a\"\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    x = s()",
    },
    {
        .name = "type6_init_typed_from_call",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def s(): String = \"a\"\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int = s()",
    },
    {
        .name = "type6_return_type_mismatch",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int = \"s\"\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_return_statement_mismatch",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    return \"s\"\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_return_double_for_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int = 5.0\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_recursion_without_return_type",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(n: Int) =\n"
                  "    if n < 1 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        f(n - 1)\n"
                  "@main def run(): Unit =\n"
                  "    f(3)",
    },
    {
        .name = "type6_indirect_recursion_without_return_type",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def a(n: Int) =\n"
                  "    b(n)\n"
                  "def b(n: Int) =\n"
                  "    a(n)\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_return_without_explicit_type",
        .desc = "any return in body requires explicit return type",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f() =\n"
                  "    return 5\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_bare_return_in_int_function",
        .desc = "bare return only allowed with explicit Unit type",
        .compile = {2, {6, 10}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    return\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_body_ends_with_while_in_int_function",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    var i = 0\n"
                  "    while i < 3 do\n"
                  "        i = i + 1\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_body_ends_with_val_in_int_function",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    val x = 5\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_if_not_all_branches_return",
        .desc = "if as last statement in Int function where a branch has no return and is Unit",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(x: Int): Int =\n"
                  "    if x < 0 then\n"
                  "        return 1\n"
                  "    else\n"
                  "        print(\"no return\")\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_if_branches_different_types_inferred",
        .desc = "if as expression with incompatible branch types",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = if 1 < 2 then 1 else \"a\"",
    },
    {
        .name = "type6_if_expression_mismatch_declared",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x: Int = if 1 < 2 then 1 else 2.5",
    },
    {
        .name = "type6_type_error_in_unreachable_code",
        .desc = "type checks apply also to unreachable code",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int =\n"
                  "    return 1\n"
                  "    val s: Int = \"x\"\n"
                  "    2\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type6_unit_compare_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val u = ()\n"
                  "    if u == 1 then\n"
                  "        print(\"x\")\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "type6_not_on_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = !5",
    },
    {
        .name = "type6_and_on_ints",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = 1 && 2",
    },
    {
        .name = "type6_or_boolean_and_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true || 0",
    },
    {
        .name = "type6_boolean_arithmetic",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true + 1",
    },
    {
        .name = "type6_boolean_relational_less",
        .desc = "< is defined only for numbers and strings",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true < false",
    },
    {
        .name = "type6_compare_boolean_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val b = true == 1",
    },
    {
        .name = "type6_for_double_bound",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1.5 to 3 do\n"
                  "        print(i)",
    },
    {
        .name = "type6_for_string_step",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 3 by \"a\" do\n"
                  "        print(i)",
    },
    {
        .name = "type6_for_guard_not_boolean",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for\n"
                  "        i <- 1 to 3\n"
                  "        if i\n"
                  "    do\n"
                  "        print(i)",
    },
    {
        .name = "type6_valmem_length_on_int",
        .desc = "",
        .compile = {3, {3, 5, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 5\n"
                  "    print(x.length)",
    },
    {
        .name = "type6_valmem_floor_on_string",
        .desc = "",
        .compile = {3, {3, 5, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\".floor)",
    },
    {
        .name = "type6_assign_bool_to_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 0\n"
                  "    x = 1 < 2",
    },
    {
        .name = "type6_unit_function_result_used_as_int",
        .desc = "",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def u(): Unit = print(\"x\")\n"
                  "@main def run(): Unit =\n"
                  "    val r: Int = u()",
    },
    {
        .name = "type6_double_return_where_int_inferred_used",
        .desc = "inferred Double result assigned to Int variable",
        .compile = {1, {6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def half(x: Int) = x / 2.0\n"
                  "@main def run(): Unit =\n"
                  "    var n = 1\n"
                  "    n = half(4)",
    },
    {
        .name = "type7_assign_to_val",
        .desc = "",
        .compile = {1, {7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    x = 2",
    },
    {
        .name = "type7_assign_to_parameter",
        .desc = "",
        .compile = {1, {7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(p: Int): Int =\n"
                  "    p = p + 1\n"
                  "    p\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type7_assign_to_outer_val_in_nested_block",
        .desc = "",
        .compile = {1, {7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    if x == 1 then\n"
                  "        x = 3\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "type7_assign_to_for_variable",
        .desc = "",
        .compile = {1, {7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 3 do\n"
                  "        i = 5",
    },
    {
        .name = "type7_assign_to_extension_receiver",
        .desc = "",
        .compile = {1, {7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def bump: Int =\n"
                  "        v = v + 1\n"
                  "        v\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "type7_assign_to_function_name",
        .desc = "",
        .compile = {2, {3, 7}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int = 1\n"
                  "@main def run(): Unit =\n"
                  "    f = 2",
    },
    {
        .name = "type10_for_zero_step_literal",
        .desc = "",
        .compile = {1, {10}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 5 by 0 do\n"
                  "        print(i)",
    },
};

const size_t e2e_23_err_types_count = sizeof(e2e_23_err_types) / sizeof(e2e_23_err_types[0]);
