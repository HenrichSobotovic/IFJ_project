/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_11_ext_valmem.c
 * @brief End-to-end tests: VALMEM - length, toString, toInt, floor members.
 */

#include "e2e.h"

const E2ETest e2e_11_ext_valmem[] = {
    {
        .name = "valmem_string_length",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"hello\"\n"
                  "    print(s.length)\n"
                  "    print(\" \")\n"
                  "    print(\"abc\".length)\n"
                  "    print(\" \")\n"
                  "    print(\"\".length)\n"
                  "    print(\" \")\n"
                  "    print((s + s).length)",
        .output = "5 3 0 10",
    },
    {
        .name = "valmem_to_string",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val i = 42\n"
                  "    val d = 1.2345\n"
                  "    val b = true\n"
                  "    print(i.toString + \"|\")\n"
                  "    print(d.toString + \"|\")\n"
                  "    print(b.toString + \"|\")\n"
                  "    print(\"s\".toString + \"|\")\n"
                  "    print((1 + 2).toString)",
        .output = "42|1.23|true|s|3",
    },
    {
        .name = "valmem_double_toint_floor",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val d = 2.7\n"
                  "    val n = -2.5\n"
                  "    print(d.toInt)\n"
                  "    print(\"|\")\n"
                  "    print(n.toInt)\n"
                  "    print(\"|\")\n"
                  "    print(d.floor)\n"
                  "    print(\"|\")\n"
                  "    print(n.floor)\n"
                  "    print(\"|\")\n"
                  "    print((3.0).floor)",
        .output = "2|-2|0x1p+1|-0x1.8p+1|0x1.8p+1",
    },
    {
        .name = "valmem_chaining",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val number = -7.25\n"
                  "    print(number.floor.toInt)\n"
                  "    print(\"|\")\n"
                  "    print(number.floor.toInt.toString.length)\n"
                  "    print(\"|\")\n"
                  "    print(\"abcd\".length.toString)",
        .output = "-8|2|4",
    },
    {
        .name = "valmem_in_expressions",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val s = \"abcdef\"\n"
                  "    val half = s.length / 2\n"
                  "    print(half)\n"
                  "    if s.length > 5 then\n"
                  "        print(\"long\")\n"
                  "    else\n"
                  "        print(\"short\")\n"
                  "    print(subStr(s, 0, s.length - 1).length)",
        .output = "3long5",
    },
    {
        .name = "valmem_int_literal_member",
        .desc = "5.toString - \"5.\" is not a Double literal (digits after dot required), so it is "
                "Int 5 + member access",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(5.toString + \"!\")\n"
                  "    print((5).toString.length)",
        .output = "5!1",
    },
    {
        .name = "valmem_floor_positive_negative_whole",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val a = 0.5\n"
                  "    val b = -0.5\n"
                  "    val c = -3.0\n"
                  "    print(a.floor)\n"
                  "    print(\"|\")\n"
                  "    print(b.floor)\n"
                  "    print(\"|\")\n"
                  "    print(c.floor)",
        .output = "0x0p+0|-0x1p+0|-0x1.8p+1",
    },
};

const size_t e2e_11_ext_valmem_count = sizeof(e2e_11_ext_valmem) / sizeof(e2e_11_ext_valmem[0]);
