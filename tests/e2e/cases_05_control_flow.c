/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_05_control_flow.c
 * @brief End-to-end tests: if/else, while, nesting, return from loops.
 */

#include "e2e.h"

const E2ETest e2e_05_control_flow[] = {
    {
        .name = "ctrl_if_else_basic",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def classify(x: Int): Unit =\n"
                  "    if x < 5 then\n"
                  "        print(\"small\")\n"
                  "    else\n"
                  "        print(\"big\")\n"
                  "@main def run(): Unit =\n"
                  "    classify(1)\n"
                  "    print(\" \")\n"
                  "    classify(5)\n"
                  "    print(\" \")\n"
                  "    classify(100)",
        .output = "small big big",
    },
    {
        .name = "ctrl_if_empty_branch_unit",
        .desc = "() used as a body of a branch that does nothing",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val x = 3\n"
                  "    if x < 5 then\n"
                  "        print(\"prilis malo\")\n"
                  "    else\n"
                  "        ()\n"
                  "    if x > 5 then\n"
                  "        ()\n"
                  "    else\n"
                  "        print(\"|ok\")",
        .output = "prilis malo|ok",
    },
    {
        .name = "ctrl_if_nested_deep",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def grade(p: Int): String =\n"
                  "    var g = \"\"\n"
                  "    if p >= 90 then\n"
                  "        g = \"A\"\n"
                  "    else\n"
                  "        if p >= 80 then\n"
                  "            g = \"B\"\n"
                  "        else\n"
                  "            if p >= 70 then\n"
                  "                g = \"C\"\n"
                  "            else\n"
                  "                if p >= 60 then\n"
                  "                    g = \"D\"\n"
                  "                else\n"
                  "                    g = \"F\"\n"
                  "    g\n"
                  "@main def run(): Unit =\n"
                  "    print(grade(95))\n"
                  "    print(grade(85))\n"
                  "    print(grade(75))\n"
                  "    print(grade(65))\n"
                  "    print(grade(10))\n"
                  "    print(grade(90))\n"
                  "    print(grade(60))",
        .output = "ABCDFAD",
    },
    {
        .name = "ctrl_while_basic",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 1\n"
                  "    while i <= 5 do\n"
                  "        print(i)\n"
                  "        i = i + 1\n"
                  "    print(\"|\")\n"
                  "    print(i)",
        .output = "12345|6",
    },
    {
        .name = "ctrl_while_zero_iterations",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 10\n"
                  "    while i < 5 do\n"
                  "        print(\"never\")\n"
                  "        i = i + 1\n"
                  "    print(\"done\")",
        .output = "done",
    },
    {
        .name = "ctrl_while_nested",
        .desc = "multiplication table using nested loops",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 1\n"
                  "    while i <= 3 do\n"
                  "        var j = 1\n"
                  "        while j <= 3 do\n"
                  "            print(i * j)\n"
                  "            if j < 3 then\n"
                  "                print(\" \")\n"
                  "            else\n"
                  "                print(\"\\n\")\n"
                  "            j = j + 1\n"
                  "        i = i + 1",
        .output = "1 2 3\n"
                  "2 4 6\n"
                  "3 6 9\n",
    },
    {
        .name = "ctrl_while_countdown_double",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var x = 2.0\n"
                  "    var n = 0\n"
                  "    while x > 0.1 do\n"
                  "        x = x / 2\n"
                  "        n = n + 1\n"
                  "    print(n)\n"
                  "    print(\"|\")\n"
                  "    print(x)",
        .output = "5|0x1p-4",
    },
    {
        .name = "ctrl_while_string_condition",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var s = \"\"\n"
                  "    while s != \"aaaa\" do\n"
                  "        s = s + \"a\"\n"
                  "    print(s)",
        .output = "aaaa",
    },
    {
        .name = "ctrl_while_many_iterations",
        .desc = "loop with 100000 iterations finishes in time",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var i = 0\n"
                  "    var sum = 0\n"
                  "    while i < 100000 do\n"
                  "        sum = sum + i / 1000\n"
                  "        i = i + 1\n"
                  "    print(sum)",
        .output = "4950000",
    },
    {
        .name = "ctrl_if_inside_while_inside_if",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val n = 10\n"
                  "    if n > 0 then\n"
                  "        var i = 0\n"
                  "        var evens = 0\n"
                  "        while i < n do\n"
                  "            if i / 2 * 2 == i then\n"
                  "                evens = evens + 1\n"
                  "            else\n"
                  "                ()\n"
                  "            i = i + 1\n"
                  "        print(evens)\n"
                  "    else\n"
                  "        print(\"neg\")",
        .output = "5",
    },
    {
        .name = "ctrl_condition_with_arith_both_sides",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var a = 0\n"
                  "    var b = 10\n"
                  "    while a * 2 < b + 1 do\n"
                  "        a = a + 1\n"
                  "        b = b - 1\n"
                  "    print(a)\n"
                  "    print(b)",
        .output = "46",
    },
    {
        .name = "ctrl_return_from_nested_loop",
        .desc = "return exits function from inside nested while/if",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def findPair(target: Int): Int =\n"
                  "    var i = 0\n"
                  "    while i < 10 do\n"
                  "        var j = 0\n"
                  "        while j < 10 do\n"
                  "            if i * j == target then\n"
                  "                return i * 100 + j\n"
                  "            else\n"
                  "                ()\n"
                  "            j = j + 1\n"
                  "        i = i + 1\n"
                  "    return -1\n"
                  "@main def run(): Unit =\n"
                  "    print(findPair(12))\n"
                  "    print(\" \")\n"
                  "    print(findPair(81))\n"
                  "    print(\" \")\n"
                  "    print(findPair(97))",
        .output = "206 909 -1",
    },
    {
        .name = "ctrl_return_unit_early",
        .desc = "bare return in Unit function stops execution",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def printUntil(limit: Int): Unit =\n"
                  "    var i = 0\n"
                  "    while i < 100 do\n"
                  "        if i == limit then\n"
                  "            return\n"
                  "        else\n"
                  "            ()\n"
                  "        print(i)\n"
                  "        i = i + 1\n"
                  "    print(\"never\")\n"
                  "@main def run(): Unit =\n"
                  "    printUntil(4)\n"
                  "    print(\"|\")\n"
                  "    printUntil(0)\n"
                  "    print(\"|\")",
        .output = "0123||",
    },
    {
        .name = "ctrl_return_in_main",
        .desc = "return in main ends the program normally",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    print(\"a\")\n"
                  "    if 1 < 2 then\n"
                  "        return\n"
                  "    else\n"
                  "        ()\n"
                  "    print(\"b\")",
        .output = "a",
    },
};

const size_t e2e_05_control_flow_count =
    sizeof(e2e_05_control_flow) / sizeof(e2e_05_control_flow[0]);
