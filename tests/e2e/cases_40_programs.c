/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file cases_40_programs.c
 * @brief End-to-end tests: complete programs combining many features.
 */

#include "e2e.h"

const E2ETest e2e_40_programs[] = {
    {
        .name = "prog_primes",
        .desc = "count primes below 1000 with trial division",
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
                  "    var count = 0\n"
                  "    var last = 0\n"
                  "    var n = 0\n"
                  "    while n < 1000 do\n"
                  "        if isPrime(n) then\n"
                  "            count = count + 1\n"
                  "            last = n\n"
                  "        n = n + 1\n"
                  "    print(count)\n"
                  "    print(\" \")\n"
                  "    print(last)",
        .output = "168 997",
    },
    {
        .name = "prog_collatz",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def collatz(n: Int): Int =\n"
                  "    var steps = 0\n"
                  "    var x = n\n"
                  "    while x != 1 do\n"
                  "        if x / 2 * 2 == x then\n"
                  "            x = x / 2\n"
                  "        else\n"
                  "            x = 3 * x + 1\n"
                  "        steps = steps + 1\n"
                  "    steps\n"
                  "@main def run(): Unit =\n"
                  "    print(collatz(27))\n"
                  "    print(\"|\")\n"
                  "    var best = 1\n"
                  "    var bestSteps = 0\n"
                  "    for n <- 1 until 100 do\n"
                  "        val s = collatz(n)\n"
                  "        if s > bestSteps then\n"
                  "            best = n\n"
                  "            bestSteps = s\n"
                  "    print(best)\n"
                  "    print(\" \")\n"
                  "    print(bestSteps)",
        .output = "111|97 118",
    },
    {
        .name = "prog_to_binary",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def toBinary(n: Int): String =\n"
                  "    if n == 0 then\n"
                  "        return \"0\"\n"
                  "    var x = n\n"
                  "    var out = \"\"\n"
                  "    while x > 0 do\n"
                  "        out = toStr(x - x / 2 * 2) + out\n"
                  "        x = x / 2\n"
                  "    return out\n"
                  "@main def run(): Unit =\n"
                  "    print(toBinary(0) + \" \" + toBinary(1) + \" \" + toBinary(2) + \" \" + "
                  "toBinary(10) + \" \" + toBinary(255) + \" \" + toBinary(1024))",
        .output = "0 1 10 1010 11111111 10000000000",
    },
    {
        .name = "prog_caesar_cipher",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def shiftChar(c: String, k: Int): String =\n"
                  "    val o = ord(c, 0)\n"
                  "    if o >= 65 && o <= 90 then\n"
                  "        return chr((o - 65 + k) - (o - 65 + k) / 26 * 26 + 65)\n"
                  "    else if o >= 97 && o <= 122 then\n"
                  "        return chr((o - 97 + k) - (o - 97 + k) / 26 * 26 + 97)\n"
                  "    else\n"
                  "        return c\n"
                  "def caesar(s: String, k: Int): String =\n"
                  "    var out = \"\"\n"
                  "    var i = 0\n"
                  "    while i < strLength(s) do\n"
                  "        out = out + shiftChar(subStr(s, i, i + 1), k)\n"
                  "        i = i + 1\n"
                  "    out\n"
                  "@main def run(): Unit =\n"
                  "    val enc = caesar(\"Hello, World!\", 3)\n"
                  "    print(enc)\n"
                  "    print(\"|\")\n"
                  "    print(caesar(enc, 23))\n"
                  "    print(\"|\")\n"
                  "    print(caesar(\"xyz XYZ\", 3))",
        .output = "Khoor, Zruog!|Hello, World!|abc ABC",
    },
    {
        .name = "prog_palindrome",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def isPal(s: String): Boolean =\n"
                  "    var i = 0\n"
                  "    var j = strLength(s) - 1\n"
                  "    while i < j do\n"
                  "        if ord(s, i) != ord(s, j) then\n"
                  "            return false\n"
                  "        i = i + 1\n"
                  "        j = j - 1\n"
                  "    return true\n"
                  "def check(s: String): Unit =\n"
                  "    if isPal(s) then\n"
                  "        print(\"Y\")\n"
                  "    else\n"
                  "        print(\"N\")\n"
                  "@main def run(): Unit =\n"
                  "    check(\"racecar\")\n"
                  "    check(\"hello\")\n"
                  "    check(\"\")\n"
                  "    check(\"a\")\n"
                  "    check(\"abba\")\n"
                  "    check(\"abca\")",
        .output = "YNYYYN",
    },
    {
        .name = "prog_stats_from_input",
        .desc = "read count and numbers, print min/max/sum/average",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "5\n"
                 "3\n"
                 "9\n"
                 "-2\n"
                 "7\n"
                 "4",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    val n = readInt()\n"
                  "    var min = 0\n"
                  "    var max = 0\n"
                  "    var sum = 0\n"
                  "    var i = 0\n"
                  "    while i < n do\n"
                  "        val x = readInt()\n"
                  "        if i == 0 || x < min then\n"
                  "            min = x\n"
                  "        if i == 0 || x > max then\n"
                  "            max = x\n"
                  "        sum = sum + x\n"
                  "        i = i + 1\n"
                  "    val avg = sum * 1.0 / n\n"
                  "    print(s\"min=$min max=$max sum=$sum avg=$avg\\n\")",
        .output = "min=-2 max=9 sum=21 avg=4.20\n",
    },
    {
        .name = "prog_fizzbuzz",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def mod(a: Int, b: Int): Int = a - a / b * b\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 1 to 15 do\n"
                  "        if mod(i, 15) == 0 then\n"
                  "            print(\"FizzBuzz\")\n"
                  "        else if mod(i, 3) == 0 then\n"
                  "            print(\"Fizz\")\n"
                  "        else if mod(i, 5) == 0 then\n"
                  "            print(\"Buzz\")\n"
                  "        else\n"
                  "            print(i)\n"
                  "        print(\"\\n\")",
        .output = "1\n"
                  "2\n"
                  "Fizz\n"
                  "4\n"
                  "Buzz\n"
                  "Fizz\n"
                  "7\n"
                  "8\n"
                  "Fizz\n"
                  "Buzz\n"
                  "11\n"
                  "Fizz\n"
                  "13\n"
                  "14\n"
                  "FizzBuzz\n",
    },
    {
        .name = "prog_fast_power",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def pow(b: Int, e: Int): Int =\n"
                  "    if e == 0 then\n"
                  "        return 1\n"
                  "    val half = pow(b, e / 2)\n"
                  "    if e - e / 2 * 2 == 0 then\n"
                  "        return half * half\n"
                  "    else\n"
                  "        return half * half * b\n"
                  "@main def run(): Unit =\n"
                  "    print(pow(2, 30))\n"
                  "    print(\" \")\n"
                  "    print(pow(3, 13))\n"
                  "    print(\" \")\n"
                  "    print(pow(7, 0))\n"
                  "    print(\" \")\n"
                  "    print(pow(5, 3))",
        .output = "1073741824 1594323 1 125",
    },
    {
        .name = "prog_newton_sqrt",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def sqrt(x: Double): Double =\n"
                  "    var g = x / 2\n"
                  "    var i = 0\n"
                  "    while i < 20 do\n"
                  "        g = (g + x / g) / 2\n"
                  "        i = i + 1\n"
                  "    g\n"
                  "@main def run(): Unit =\n"
                  "    print(toStr(sqrt(2)))\n"
                  "    print(\" \")\n"
                  "    print(toStr(sqrt(10.0)))\n"
                  "    print(\" \")\n"
                  "    print(sqrt(9.0))\n"
                  "    print(\" \")\n"
                  "    print(sqrt(16))",
        .output = "1.41 3.16 0x1.8p+1 0x1p+2",
    },
    {
        .name = "prog_star_triangle",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def repeat(s: String, n: Int): String =\n"
                  "    var out = \"\"\n"
                  "    for i <- 1 to n do\n"
                  "        out = out + s\n"
                  "    out\n"
                  "@main def run(): Unit =\n"
                  "    val h = 4\n"
                  "    for i <- 1 to h do\n"
                  "        print(repeat(\" \", h - i) + repeat(\"*\", 2 * i - 1) + \"\\n\")",
        .output = "   *\n"
                  "  ***\n"
                  " *****\n"
                  "*******\n",
    },
    {
        .name = "prog_number_digits",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def reverseNum(n: Int): Int =\n"
                  "    var x = n\n"
                  "    var r = 0\n"
                  "    while x > 0 do\n"
                  "        r = r * 10 + (x - x / 10 * 10)\n"
                  "        x = x / 10\n"
                  "    r\n"
                  "def digitSum(n: Int): Int = if n < 10 then n else (n - n / 10 * 10) + "
                  "digitSum(n / 10)\n"
                  "@main def run(): Unit =\n"
                  "    print(reverseNum(12345))\n"
                  "    print(\" \")\n"
                  "    print(digitSum(98765))\n"
                  "    print(\" \")\n"
                  "    print(reverseNum(1000))",
        .output = "54321 35 1",
    },
    {
        .name = "prog_sort_string_chars",
        .desc = "selection sort of characters using subStr/ord, including removal of last char",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def removeAt(s: String, i: Int): String =\n"
                  "    val n = strLength(s)\n"
                  "    val left = subStr(s, 0, i)\n"
                  "    if i + 1 < n then\n"
                  "        return left + subStr(s, i + 1, n)\n"
                  "    else\n"
                  "        return left\n"
                  "def sortStr(s: String): String =\n"
                  "    var rest = s\n"
                  "    var out = \"\"\n"
                  "    while strLength(rest) > 0 do\n"
                  "        var best = 0\n"
                  "        var k = 1\n"
                  "        while k < strLength(rest) do\n"
                  "            if ord(rest, k) < ord(rest, best) then\n"
                  "                best = k\n"
                  "            k = k + 1\n"
                  "        out = out + subStr(rest, best, best + 1)\n"
                  "        rest = removeAt(rest, best)\n"
                  "    out\n"
                  "@main def run(): Unit =\n"
                  "    print(sortStr(\"dcba\") + \"|\" + sortStr(\"hello\") + \"|\" + "
                  "sortStr(\"zyxwvu\") + \"|\" + sortStr(\"a\") + \"|\" + sortStr(\"\") + \"|\" + "
                  "sortStr(\"IFJ26 rocks\"))",
        .output = "abcd|ehllo|uvwxyz|a|| 26FIJckors",
    },
    {
        .name = "prog_fibonacci_iterative",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def fib(n: Int): Int =\n"
                  "    var a = 0\n"
                  "    var b = 1\n"
                  "    var i = 0\n"
                  "    while i < n do\n"
                  "        val t = a + b\n"
                  "        a = b\n"
                  "        b = t\n"
                  "        i = i + 1\n"
                  "    a\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 0 until 10 do\n"
                  "        print(fib(i))\n"
                  "        print(\",\")\n"
                  "    print(fib(40))",
        .output = "0,1,1,2,3,5,8,13,21,34,102334155",
    },
    {
        .name = "prog_euler_series",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var e = 0.0\n"
                  "    var fact = 1.0\n"
                  "    for k <- 0 to 10 do\n"
                  "        if k > 0 then\n"
                  "            fact = fact * k\n"
                  "        e = e + 1 / fact\n"
                  "    print(toStr(e))",
        .output = "2.72",
    },
    {
        .name = "prog_hanoi",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def hanoi(n: Int, src: String, dst: String, via: String): Int =\n"
                  "    if n == 0 then\n"
                  "        return 0\n"
                  "    val a = hanoi(n - 1, src, via, dst)\n"
                  "    print(src + \"->\" + dst + \",\")\n"
                  "    val b = hanoi(n - 1, via, dst, src)\n"
                  "    return a + b + 1\n"
                  "@main def run(): Unit =\n"
                  "    val moves = hanoi(3, \"A\", \"C\", \"B\")\n"
                  "    print(\"|\")\n"
                  "    print(moves)",
        .output = "A->C,A->B,C->B,A->C,B->A,B->C,A->C,|7",
    },
    {
        .name = "prog_word_count",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "hello world\n"
                 "  multiple   spaces here\n"
                 "last",
        .source = "import ifj26.*\n"
                  "def countWords(line: String): Int =\n"
                  "    var count = 0\n"
                  "    var inWord = false\n"
                  "    var i = 0\n"
                  "    while i < strLength(line) do\n"
                  "        val c = ord(line, i)\n"
                  "        if c == 32 || c == 10 || c == 9 then\n"
                  "            inWord = false\n"
                  "        else if !inWord then\n"
                  "            inWord = true\n"
                  "            count = count + 1\n"
                  "        i = i + 1\n"
                  "    count\n"
                  "@main def run(): Unit =\n"
                  "    var lines = 0\n"
                  "    var words = 0\n"
                  "    var line = readLine()\n"
                  "    while line != \"\" do\n"
                  "        lines = lines + 1\n"
                  "        words = words + countWords(line)\n"
                  "        line = readLine()\n"
                  "    print(s\"lines=$lines words=$words\")",
        .output = "lines=3 words=6",
    },
    {
        .name = "prog_bank_account",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def apply(balance: Double, op: String, amount: Double): Double =\n"
                  "    if op == \"dep\" then\n"
                  "        return balance + amount\n"
                  "    else if op == \"wd\" then\n"
                  "        if amount > balance then\n"
                  "            print(\"insufficient;\")\n"
                  "            return balance\n"
                  "        else\n"
                  "            return balance - amount\n"
                  "    else\n"
                  "        return balance\n"
                  "@main def run(): Unit =\n"
                  "    var b = 100.0\n"
                  "    b = apply(b, \"dep\", 50.5)\n"
                  "    b = apply(b, \"wd\", 20)\n"
                  "    b = apply(b, \"wd\", 1000)\n"
                  "    b = apply(b, \"xx\", 1)\n"
                  "    print(s\"Balance: $b\")",
        .output = "insufficient;Balance: 130.50",
    },
    {
        .name = "prog_pascal_triangle",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def comb(n: Int, k: Int): Int =\n"
                  "    var r = 1\n"
                  "    for i <- 1 to k do\n"
                  "        r = r * (n - k + i) / i\n"
                  "    r\n"
                  "@main def run(): Unit =\n"
                  "    for n <- 0 to 5 do\n"
                  "        var line = \"\"\n"
                  "        for k <- 0 to n do\n"
                  "            if k > 0 then\n"
                  "                line = line + \" \"\n"
                  "            line = line + toStr(comb(n, k))\n"
                  "        print(line + \"\\n\")",
        .output = "1\n"
                  "1 1\n"
                  "1 2 1\n"
                  "1 3 3 1\n"
                  "1 4 6 4 1\n"
                  "1 5 10 10 5 1\n",
    },
    {
        .name = "prog_gcd_lcm_table",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def gcd(a: Int, b: Int): Int =\n"
                  "    var x = a\n"
                  "    var y = b\n"
                  "    while y != 0 do\n"
                  "        val t = x - x / y * y\n"
                  "        x = y\n"
                  "        y = t\n"
                  "    x\n"
                  "def lcm(a: Int, b: Int): Int = a / gcd(a, b) * b\n"
                  "@main def run(): Unit =\n"
                  "    for a <- 4 to 6 do\n"
                  "        for b <- 4 to 6 do\n"
                  "            print(s\" ${gcd(a, b)}/${lcm(a, b)}\")\n"
                  "        print(\"\\n\")",
        .output = " 4/4 1/20 2/12\n"
                  " 1/20 5/5 1/30\n"
                  " 2/12 1/30 6/6\n",
    },
    {
        .name = "prog_interactive_menu",
        .desc = "reads commands until \"quit\", uses readLine with newline handling",
        .compile = {1, {0}},
        .run = {1, {0}},
        .input = "add\n"
                 "5\n"
                 "add\n"
                 "7\n"
                 "sub\n"
                 "2\n"
                 "show\n"
                 "quit\n"
                 "show",
        .source = "import ifj26.*\n"
                  "@main def run(): Unit =\n"
                  "    var acc = 0\n"
                  "    var running = true\n"
                  "    while running do\n"
                  "        val cmd = readLine()\n"
                  "        if cmd == \"add\\n\" then\n"
                  "            acc = acc + readInt()\n"
                  "        else if cmd == \"sub\\n\" then\n"
                  "            acc = acc - readInt()\n"
                  "        else if cmd == \"show\\n\" then\n"
                  "            print(s\"acc=$acc;\")\n"
                  "        else if cmd == \"quit\\n\" || cmd == \"\" then\n"
                  "            running = false\n"
                  "        else\n"
                  "            print(\"?;\")\n"
                  "    print(\"bye\")",
        .output = "acc=10;bye",
    },
    {
        .name = "prog_mutual_recursion_parity_with_exprs",
        .desc = "",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def isEven(n: Int): Boolean = if n == 0 then true else isOdd(n - 1)\n"
                  "def isOdd(n: Int): Boolean = if n == 0 then false else isEven(n - 1)\n"
                  "@main def run(): Unit =\n"
                  "    for i <- 0 to 5 do\n"
                  "        print(if isEven(i) then \"E\" else \"O\")\n"
                  "    print(isOdd(101))",
        .output = "EOEOEOtrue",
    },
    {
        .name = "prog_string_count_and_replace",
        .desc = "count occurrences of a char and replace it",
        .compile = {1, {0}},
        .run = {1, {0}},
        .source = "import ifj26.*\n"
                  "def replaceChar(s: String, from: String, repl: String): String =\n"
                  "    var out = \"\"\n"
                  "    for i <- 0 until strLength(s) do\n"
                  "        val c = subStr(s, i, i + 1)\n"
                  "        out = out + (if c == from then repl else c)\n"
                  "    out\n"
                  "def countChar(s: String, c: String): Int =\n"
                  "    var n = 0\n"
                  "    for i <- 0 until s.length do\n"
                  "        if subStr(s, i, i + 1) == c then\n"
                  "            n = n + 1\n"
                  "    n\n"
                  "@main def run(): Unit =\n"
                  "    val text = \"banana bandana\"\n"
                  "    print(countChar(text, \"a\"))\n"
                  "    print(\"|\")\n"
                  "    print(replaceChar(text, \"a\", \"o\"))\n"
                  "    print(\"|\")\n"
                  "    print(replaceChar(text, \" \", \"_\"))",
        .output = "6|bonono bondono|banana_bandana",
    },
};

const size_t e2e_40_programs_count = sizeof(e2e_40_programs) / sizeof(e2e_40_programs[0]);
