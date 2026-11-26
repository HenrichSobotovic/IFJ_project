/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_22_err_semantic.c
 * @brief End-to-end tests: semantic errors 3 (undefined), 4 (redefinition), 5 (call arity/type).
 */

#include "e2e.h"

const E2ETest e2e_22_err_semantic[] = {
    {
        .name = "sem3_missing_main",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem3_undefined_variable",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(y)",
    },
    {
        .name = "sem3_undefined_variable_in_expression",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    val z = x + y",
    },
    {
        .name = "sem3_undefined_function",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    foo()",
    },
    {
        .name = "sem3_undefined_function_in_init",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = bar(1)",
    },
    {
        .name = "sem3_builtin_wrong_case",
        .desc = "identifiers are case sensitive, Print is undefined",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    Print(\"x\")",
    },
    {
        .name = "sem3_use_before_definition",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(x)\n"
                  "    val x = 1",
    },
    {
        .name = "sem3_variable_out_of_scope_if",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "        val inner = 5\n"
                  "        print(inner)\n"
                  "    else\n"
                  "        ()\n"
                  "    print(inner)",
    },
    {
        .name = "sem3_variable_out_of_scope_while",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 1 do\n"
                  "        val t = 1\n"
                  "        i = i + 1\n"
                  "    print(t)",
    },
    {
        .name = "sem3_variable_from_other_function",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Unit =\n"
                  "    val secret = 1\n"
                  "@main def run(): Unit =\n"
                  "    print(secret)",
    },
    {
        .name = "sem3_param_of_other_function",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(p: Int): Int = p\n"
                  "@main def run(): Unit =\n"
                  "    print(p)",
    },
    {
        .name = "sem3_for_variable_after_loop",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 3 do\n"
                  "        print(i)\n"
                  "    print(i)",
    },
    {
        .name = "sem3_assign_undefined",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    x = 5",
    },
    {
        .name = "sem3_self_reference_in_init",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = x + 1",
    },
    {
        .name = "sem3_undefined_in_unreachable_code",
        .desc = "semantic checks apply also to code that never runs",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 > 2 then\n"
                  "        print(nope)\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "sem3_undefined_in_unused_function",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def unused(): Unit =\n"
                  "    print(nothing)\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem3_undefined_extension_method",
        .desc = "",
        .compile = {3, {3, 5, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 5\n"
                  "    print(x.unknownMember)",
    },
    {
        .name = "sem3_undefined_in_interpolation",
        .desc = "",
        .compile = {1, {3}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(s\"$missing\")",
    },
    {
        .name = "sem4_two_mains",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\")\n"
                  "@main def run2(): Unit =\n"
                  "    print(\"b\")",
    },
    {
        .name = "sem4_function_redefinition",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int = 1\n"
                  "def f(): Int = 2\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem4_function_overload_not_supported",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int): Int = 1\n"
                  "def f(a: String): Int = 2\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem4_redefine_main_name",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def run(): Unit =\n"
                  "    print(\"x\")\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem4_redefine_builtin",
        .desc = "user function with name of builtin function",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def print(x: Int): Unit =\n"
                  "    ()\n"
                  "@main def run(): Unit =\n"
                  "    ()",
    },
    {
        .name = "sem4_variable_redefinition_same_block",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    val x = 2",
    },
    {
        .name = "sem4_var_val_same_name",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 1\n"
                  "    val x = \"a\"",
    },
    {
        .name = "sem4_redefinition_in_nested_block_same_level",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    if 1 < 2 then\n"
                  "        val y = 1\n"
                  "        var y = 2\n"
                  "    else\n"
                  "        ()",
    },
    {
        .name = "sem4_duplicate_parameter",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int, a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem4_duplicate_parameter_across_lists",
        .desc = "PARAMLISTS - names must be unique across all lists",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int)(a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem4_duplicate_extension_method",
        .desc = "",
        .compile = {1, {4}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def twice: Int = v * 2\n"
                  "extension (w: Int)\n"
                  "    def twice: Int = w + w\n"
                  "@main def run(): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem5_main_with_parameter",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(x: Int): Unit =\n"
                  "    print(\"x\")",
    },
    {
        .name = "sem5_too_few_arguments",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int, b: Int): Int = a + b\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(1)",
    },
    {
        .name = "sem5_too_many_arguments",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(1, 2)",
    },
    {
        .name = "sem5_no_arguments_expected",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(): Int = 1\n"
                  "@main def run(): Unit =\n"
                  "    f(1)",
    },
    {
        .name = "sem5_wrong_argument_type_string_for_int",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(\"x\")",
    },
    {
        .name = "sem5_wrong_argument_type_double_for_int",
        .desc = "no implicit Double to Int conversion for arguments",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(1.5)",
    },
    {
        .name = "sem5_wrong_argument_type_variable",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: String): String = a\n"
                  "@main def run(): Unit =\n"
                  "    val n = 5\n"
                  "    val r = f(n)",
    },
    {
        .name = "sem5_print_no_args",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print()",
    },
    {
        .name = "sem5_print_two_args",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\", \"b\")",
    },
    {
        .name = "sem5_builtin_strlength_int",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val n = strLength(5)",
    },
    {
        .name = "sem5_builtin_substr_arg_types",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", \"0\", 1)",
    },
    {
        .name = "sem5_builtin_substr_arg_count",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = subStr(\"abc\", 0)",
    },
    {
        .name = "sem5_builtin_ord_args",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = ord(65, \"A\")",
    },
    {
        .name = "sem5_builtin_chr_string",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = chr(\"A\")",
    },
    {
        .name = "sem5_builtin_toint_string",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = toInt(\"5\")",
    },
    {
        .name = "sem5_builtin_readint_with_arg",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = readInt(1)",
    },
    {
        .name = "sem5_builtin_tostr_two_args",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = toStr(1, 2)",
    },
    {
        .name = "sem5_plist_missing_list",
        .desc = "PARAMLISTS - wrong number of argument lists",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def add(a: Int)(b: Int)(c: Int): Int = a + b + c\n"
                  "@main def run(): Unit =\n"
                  "    val r = add(1)(2)",
    },
    {
        .name = "sem5_plist_wrong_split",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def add(a: Int)(b: Int): Int = a + b\n"
                  "@main def run(): Unit =\n"
                  "    val r = add(1, 2)",
    },
    {
        .name = "sem5_plist_empty_list_omitted",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def offset()(value: Int): Int = value + 1\n"
                  "@main def run(): Unit =\n"
                  "    val r = offset(5)",
    },
    {
        .name = "sem5_plist_wrong_type_in_second_list",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def add(a: Int)(b: Int): Int = a + b\n"
                  "@main def run(): Unit =\n"
                  "    val r = add(1)(\"x\")",
    },
    {
        .name = "sem5_plist_paramless_called_with_parens",
        .desc = "function without parameter list must not be called with ()",
        .compile = {2, {2, 5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def answer: Int = 42\n"
                  "@main def run(): Unit =\n"
                  "    val r = answer()",
    },
    {
        .name = "sem5_extkw_wrong_arg_count",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def plus(o: Int): Int = v + o\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    print(x.plus(1, 2))",
    },
    {
        .name = "sem5_extkw_wrong_arg_type",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def plus(o: Int): Int = v + o\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    print(x.plus(\"a\"))",
    },
    {
        .name = "sem5_extkw_paramless_called_with_parens",
        .desc = "x.twice() not allowed for parameterless extension method",
        .compile = {2, {2, 5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def twice: Int = v * 2\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    print(x.twice())",
    },
    {
        .name = "sem5_extkw_empty_parens_called_without",
        .desc = "x.foo not allowed for method with empty parameter list",
        .compile = {3, {2, 5, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def foo(): Int = v\n"
                  "@main def run(): Unit =\n"
                  "    val x = 1\n"
                  "    print(x.foo)",
    },
    {
        .name = "sem5_extkw_wrong_receiver_type",
        .desc = "",
        .compile = {3, {3, 5, 6}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def twice: Int = v * 2\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"a\"\n"
                  "    print(s.twice)",
    },
    {
        .name = "sem5_extkw_called_as_function",
        .desc = "extension method is callable only by member syntax",
        .compile = {2, {3, 5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "extension (v: Int)\n"
                  "    def plus(o: Int): Int = v + o\n"
                  "@main def run(): Unit =\n"
                  "    print(plus(1, 2))",
    },
    {
        .name = "sem5_unit_arg_for_int",
        .desc = "",
        .compile = {1, {5}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def f(a: Int): Int = a\n"
                  "@main def run(): Unit =\n"
                  "    val r = f(())",
    },
};

const size_t e2e_22_err_semantic_count =
    sizeof(e2e_22_err_semantic) / sizeof(e2e_22_err_semantic[0]);
