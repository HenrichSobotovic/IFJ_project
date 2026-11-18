/**
 * @file test_parser.c
 * @brief Unit tests for the syntax analyzer (parser.c / expr_parser.c) according to the IFJ26
 * spec.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/ast.h"
#include "../src/error.h"
#include "../src/expr_parser.h"
#include "../src/lexer.h"
#include "../src/parser.h"
#include "../src/symtable.h"
#include "../src/token.h"

#define TEST_FAIL_EXIT 101
#define VALGRIND_ERROR_EXIT 42

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;
static bool valgrind_error_seen = false;

static void record_pass(const char *name) {
    tests_run++;
    tests_passed++;
    printf("  [PASS] %s\n", name);
}

static void record_fail(const char *name, const char *detail) {
    tests_run++;
    tests_failed++;
    if (getenv("IFJ_VALGRIND_SUBPROCESS") == NULL || valgrind_error_seen) {
        fprintf(stderr, "  [FAIL] %s: %s\n", name, detail);
    }
}

#define CHILD_ASSERT(cond, msg)                                                           \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            fprintf(stderr, "Assertion failed [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
            exit(TEST_FAIL_EXIT);                                                         \
        }                                                                                 \
    } while (0)

#define CHILD_ASSERTF(cond, fmt, ...)                                                  \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            fprintf(stderr, "Assertion failed [%s:%d]: " fmt "\n", __FILE__, __LINE__, \
                    __VA_ARGS__);                                                      \
            exit(TEST_FAIL_EXIT);                                                      \
        }                                                                              \
    } while (0)

/* ========================================================================= */
/*                         STDIN / FORK TEST HARNESS                         */
/* ========================================================================= */

typedef void (*ParserAstCheckFn)(ASTNode *program);
typedef void (*ParserRawChildFn)(void);

static bool setup_stdin_from_string(const char *input) {
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        return false;
    }

    size_t len = strlen(input);
    size_t written = 0;
    while (written < len) {
        ssize_t w = write(pipefd[1], input + written, len - written);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(pipefd[0]);
            close(pipefd[1]);
            return false;
        }
        written += (size_t)w;
    }
    close(pipefd[1]);

    if (dup2(pipefd[0], STDIN_FILENO) < 0) {
        close(pipefd[0]);
        return false;
    }
    close(pipefd[0]);

    clearerr(stdin);
    setvbuf(stdin, NULL, _IONBF, 0);
    return true;
}

static void run_parse_ok(const char *name, const char *source, ParserAstCheckFn check_fn) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        if (!setup_stdin_from_string(source)) {
            exit(TEST_FAIL_EXIT);
        }
        ASTNode *program = parse_program();
        CHILD_ASSERT(program != NULL, "parse_program returned NULL");
        CHILD_ASSERT(program->type == AST_PROGRAM, "root node is not AST_PROGRAM");
        if (check_fn != NULL) {
            check_fn(program);
        }
        free_ast(program);
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "child exited with code %d (expected 0)", WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

static void run_parse_raw_ok(const char *name, const char *source, ParserRawChildFn fn) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        if (!setup_stdin_from_string(source)) {
            exit(TEST_FAIL_EXIT);
        }
        fn();
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "child exited with code %d (expected 0)", WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

static void run_parse_error(const char *name, const char *source, int expected_error) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        if (!setup_stdin_from_string(source)) {
            exit(TEST_FAIL_EXIT);
        }
        ASTNode *program = parse_program();
        free_ast(program);
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == expected_error) {
        record_pass(name);
    } else if (WIFEXITED(status)) {
        if (WEXITSTATUS(status) == VALGRIND_ERROR_EXIT) {
            valgrind_error_seen = true;
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "expected exit %d, got %d", expected_error, WEXITSTATUS(status));
        record_fail(name, msg);
    } else {
        record_fail(name, "child terminated abnormally");
    }
}

/* ========================================================================= */
/*                           1. PROLOG & TOKEN LOOKAHEAD                     */
/* ========================================================================= */

static void check_prolog_only(ASTNode *program) {
    CHILD_ASSERT(program->data.program.declarations == NULL,
                 "expected no declarations after prolog");
}

static void raw_get_next_token_else_skip(void) {
    Token t1 = get_next_token();
    CHILD_ASSERT(t1.type == TOKEN_IDENTIFIER, "expected 'a'");
    free_token(&t1);

    // EOL followed by 'else' must skip EOL and return 'else' directly
    Token t2 = get_next_token();
    CHILD_ASSERT(t2.type == TOKEN_KW_ELSE, "expected TOKEN_KW_ELSE with skipped EOL");
    free_token(&t2);

    Token t3 = get_next_token();
    CHILD_ASSERT(t3.type == TOKEN_IDENTIFIER, "expected 'b'");
    free_token(&t3);

    // EOL followed by 'c' must return EOL first, then hold and return 'c'
    Token t4 = get_next_token();
    CHILD_ASSERT(t4.type == TOKEN_EOL, "expected TOKEN_EOL when not followed by else");
    free_token(&t4);

    Token t5 = get_next_token();
    CHILD_ASSERT(t5.type == TOKEN_IDENTIFIER, "expected held token 'c'");
    free_token(&t5);

    parser_cleanup_tokens();
}

static void test_prolog_and_token_lookahead(void) {
    printf("\n=== 1. Prolog & Token Lookahead ===\n");

    run_parse_ok("prolog_only_with_leading_blanks_and_comments",
                 "\n// leading comment\n/* inline */\nimport ifj26.*\n", check_prolog_only);
    run_parse_ok("prolog_with_spaces_and_eof", "import   ifj26 . *", check_prolog_only);
    run_parse_raw_ok("get_next_token_skips_eol_before_else_only", "a\n\nelse b\nc\n",
                     raw_get_next_token_else_skip);

    run_parse_error("err_prolog_empty_file", "", ERR_SYNTAX);
    run_parse_error("err_prolog_missing", "@main def main(): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_prolog_wrong_package", "import scala.*\n", ERR_SYNTAX);
    run_parse_error("err_prolog_missing_wildcard", "import ifj26\n", ERR_SYNTAX);
    run_parse_error("err_prolog_member_instead_of_star", "import ifj26.print\n", ERR_SYNTAX);
    run_parse_error("err_prolog_extra_token_same_line", "import ifj26.* val x = 1\n", ERR_SYNTAX);
    run_parse_error("err_prolog_duplicate", "import ifj26.*\nimport ifj26.*\n", ERR_SYNTAX);
    run_parse_error("err_top_level_statement_outside_func", "import ifj26.*\nval x = 1\n",
                    ERR_SYNTAX);
}

/* ========================================================================= */
/*                    2. FUNCTIONS, ANNOTATIONS & PARAMLISTS                 */
/* ========================================================================= */

static void check_functions_and_paramlists(ASTNode *program) {
    ASTNode *f1 = program->data.program.declarations;
    CHILD_ASSERT(f1 != NULL && f1->type == AST_FUNCTION_DEF, "f1 is function def");
    CHILD_ASSERT(strcmp(f1->data.function_def.name, "answer") == 0, "f1 name is answer");
    CHILD_ASSERT(f1->data.function_def.param_lists == NULL, "f1 has no param lists");
    CHILD_ASSERT(
        f1->data.function_def.return_type_declared && f1->data.function_def.return_type == INT,
        "f1 returns Int");
    CHILD_ASSERT(!f1->data.function_def.is_main, "f1 not main");
    CHILD_ASSERT(f1->data.function_def.body->type == AST_LITERAL_INT, "f1 single-line body");

    ASTNode *f2 = f1->next;
    CHILD_ASSERT(f2 != NULL && strcmp(f2->data.function_def.name, "emptyParens") == 0,
                 "f2 name is emptyParens");
    CHILD_ASSERT(f2->data.function_def.param_lists != NULL &&
                     f2->data.function_def.param_lists->type == AST_PARAM_LIST &&
                     f2->data.function_def.param_lists->data.param_list.parameters == NULL,
                 "f2 has one empty param list");
    CHILD_ASSERT(
        !f2->data.function_def.return_type_declared && f2->data.function_def.return_type == UNKNOWN,
        "f2 has inferred return type");

    ASTNode *f3 = f2->next;
    CHILD_ASSERT(f3 != NULL && strcmp(f3->data.function_def.name, "multi") == 0,
                 "f3 name is multi");
    ASTNode *pl1 = f3->data.function_def.param_lists;
    ASTNode *pl2 = pl1 ? pl1->next : NULL;
    ASTNode *pl3 = pl2 ? pl2->next : NULL;
    ASTNode *pl4 = pl3 ? pl3->next : NULL;
    CHILD_ASSERT(pl1 && pl2 && pl3 && pl4 && pl4->next == NULL, "f3 has 4 param lists");
    CHILD_ASSERT(pl1->data.param_list.parameters != NULL &&
                     pl1->data.param_list.parameters->data.parameter.type == INT,
                 "pl1 param a: Int");
    CHILD_ASSERT(pl1->data.param_list.parameters->next != NULL &&
                     pl1->data.param_list.parameters->next->data.parameter.type == DOUBLE,
                 "pl1 param b: Double");
    CHILD_ASSERT(pl2->data.param_list.parameters == NULL, "pl2 is empty ()");
    CHILD_ASSERT(pl3->data.param_list.parameters != NULL &&
                     pl3->data.param_list.parameters->data.parameter.type == STRING,
                 "pl3 param s: String");
    CHILD_ASSERT(pl4->data.param_list.parameters != NULL &&
                     pl4->data.param_list.parameters->data.parameter.type == BOOLEAN,
                 "pl4 param ok: Boolean");
    CHILD_ASSERT(f3->data.function_def.body->type == AST_BLOCK, "f3 multiline body is AST_BLOCK");

    ASTNode *f4 = f3->next;
    CHILD_ASSERT(f4 != NULL && strcmp(f4->data.function_def.name, "run") == 0, "f4 name is run");
    CHILD_ASSERT(f4->data.function_def.is_main, "f4 is_main");
    CHILD_ASSERT(
        f4->data.function_def.return_type_declared && f4->data.function_def.return_type == UNIT,
        "f4 returns Unit");
    CHILD_ASSERT(f4->next == NULL, "only 4 functions");
}

static void check_trailing_comma_params(ASTNode *program) {
    ASTNode *fn = program->data.program.declarations;
    CHILD_ASSERT(fn != NULL && fn->type == AST_FUNCTION_DEF, "fn parsed");
    ASTNode *pl = fn->data.function_def.param_lists;
    CHILD_ASSERT(pl != NULL && pl->data.param_list.parameters != NULL &&
                     pl->data.param_list.parameters->next != NULL &&
                     pl->data.param_list.parameters->next->next == NULL,
                 "2 params with trailing comma before newline");
}

static void test_functions_and_paramlists(void) {
    printf("\n=== 2. Function Definitions, Annotations & Param Lists ===\n");

    run_parse_ok("functions_paramlists_types_and_main_annot",
                 "import ifj26.*\n"
                 "def answer: Int = 42\n"
                 "def emptyParens() = 42\n"
                 "def multi(a: Int, b: Double)()(s: String)(ok: Boolean): Unit =\n"
                 "  val u: Unit = ()\n"
                 "  ()\n"
                 "@main\n"
                 "\n"
                 "def run(): Unit = ()\n",
                 check_functions_and_paramlists);

    run_parse_ok("main_on_same_line", "import ifj26.*\n@main def entry(): Unit = ()\n", NULL);

    // Spec 1.2: trailing comma allowed only if newline precedes closing ')'
    run_parse_ok("trailing_comma_in_params_before_newline",
                 "import ifj26.*\n"
                 "def f(\n"
                 "  a: Int,\n"
                 "  b: Double,\n"
                 "  ): Unit = ()\n",
                 check_trailing_comma_params);

    run_parse_error("err_trailing_comma_same_line_params",
                    "import ifj26.*\ndef f(a: Int,): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_empty_function_block",
                    "import ifj26.*\ndef f(): Unit =\n@main def main(): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_missing_param_type", "import ifj26.*\ndef f(a): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_invalid_return_type", "import ifj26.*\ndef f(): UnknownType = 1\n",
                    ERR_SYNTAX);
    run_parse_error("err_main_without_def", "import ifj26.*\n@main\nval x = 1\n", ERR_SYNTAX);
    run_parse_error("err_function_missing_assign", "import ifj26.*\ndef f(): Unit\n  ()\n",
                    ERR_SYNTAX);
}

/* ========================================================================= */
/*                         3. EXTENSION METHODS (EXTKW)                      */
/* ========================================================================= */

static void check_extensions(ASTNode *program) {
    ASTNode *m1 = program->data.program.declarations;
    CHILD_ASSERT(m1 != NULL && m1->type == AST_FUNCTION_DEF, "m1 parsed");
    CHILD_ASSERT(strcmp(m1->data.function_def.name, "twice") == 0, "m1 is twice");
    CHILD_ASSERT(
        m1->data.function_def.extension_receiver != NULL &&
            strcmp(m1->data.function_def.extension_receiver->data.parameter.name, "x") == 0 &&
            m1->data.function_def.extension_receiver->data.parameter.type == INT,
        "m1 receiver x: Int");
    CHILD_ASSERT(m1->data.function_def.param_lists == NULL, "m1 has no param lists");

    ASTNode *m2 = m1->next;
    CHILD_ASSERT(m2 != NULL && strcmp(m2->data.function_def.name, "foo") == 0, "m2 is foo");
    CHILD_ASSERT(
        m2->data.function_def.extension_receiver != NULL &&
            strcmp(m2->data.function_def.extension_receiver->data.parameter.name, "value") == 0 &&
            m2->data.function_def.extension_receiver->data.parameter.type == INT,
        "m2 receiver value: Int");
    CHILD_ASSERT(m2->data.function_def.param_lists != NULL, "m2 has () param list");

    ASTNode *m3 = m2->next;
    CHILD_ASSERT(m3 != NULL && strcmp(m3->data.function_def.name, "plus") == 0, "m3 is plus");
    CHILD_ASSERT(
        m3->data.function_def.extension_receiver != NULL &&
            strcmp(m3->data.function_def.extension_receiver->data.parameter.name, "value") == 0 &&
            m3->data.function_def.extension_receiver->data.parameter.type == INT,
        "m3 receiver value: Int");
    CHILD_ASSERT(m3->data.function_def.param_lists != NULL &&
                     m3->data.function_def.param_lists->data.param_list.parameters != NULL,
                 "m3 has parameter other: Int");

    ASTNode *main_fn = m3->next;
    CHILD_ASSERT(main_fn != NULL && main_fn->data.function_def.is_main &&
                     main_fn->data.function_def.extension_receiver == NULL,
                 "main_fn is normal @main");
}

static void test_extensions(void) {
    printf("\n=== 3. Extension Methods (EXTKW) ===\n");

    run_parse_ok("single_and_multiline_extensions",
                 "import ifj26.*\n"
                 "extension (x: Int) def twice: Int = x * 2\n"
                 "extension (value: Int)\n"
                 "  def foo(): String = \"foo\" + value.toString\n"
                 "  def plus(other: Int): Int = value + other\n"
                 "@main def main(): Unit = ()\n",
                 check_extensions);

    run_parse_error("err_extension_empty_receiver",
                    "import ifj26.*\nextension () def f(): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_extension_two_receivers",
                    "import ifj26.*\nextension (a: Int, b: Int) def f(): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_extension_untyped_receiver",
                    "import ifj26.*\nextension (a) def f(): Unit = ()\n", ERR_SYNTAX);
    run_parse_error("err_extension_empty_block",
                    "import ifj26.*\nextension (a: Int)\n@main def main(): Unit = ()\n",
                    ERR_SYNTAX);
}

/* ========================================================================= */
/*               4. STATEMENTS (VAL, VAR, ASSIGN, RETURN, SEMI)              */
/* ========================================================================= */

static void check_statements(ASTNode *program) {
    ASTNode *fn = program->data.program.declarations;
    CHILD_ASSERT(fn != NULL && fn->data.function_def.body->type == AST_BLOCK, "body is block");
    ASTNode *s1 = fn->data.function_def.body->data.block.statements;
    CHILD_ASSERT(s1 && s1->type == AST_VAR_DEF && !s1->data.var_def.is_mutable &&
                     s1->data.var_def.explicit_type == UNKNOWN,
                 "s1 is val x = 10");

    ASTNode *s2 = s1->next;
    CHILD_ASSERT(s2 && s2->type == AST_VAR_DEF && s2->data.var_def.is_mutable &&
                     s2->data.var_def.explicit_type == DOUBLE,
                 "s2 is var y: Double = 2.5");

    ASTNode *s3 = s2->next;
    CHILD_ASSERT(s3 && s3->type == AST_VAR_ASSIGN && strcmp(s3->data.var_assign.name, "y") == 0,
                 "s3 is y = ...");

    ASTNode *s4 = s3->next;
    CHILD_ASSERT(
        s4 && s4->type == AST_VAR_DEF && s4->data.var_def.expression->type == AST_IF_STATEMENT,
        "s4 is val z = if ...");

    ASTNode *s5 = s4->next;
    CHILD_ASSERT(s5 && s5->type == AST_RETURN && s5->data.return_stmt.expression == NULL,
                 "s5 is bare return");

    ASTNode *s6 = s5->next;
    CHILD_ASSERT(s6 && s6->type == AST_RETURN && s6->data.return_stmt.expression != NULL,
                 "s6 is return expr");
}

static void test_statements(void) {
    printf("\n=== 4. Statements (val, var, assign, return, semicolons) ===\n");

    run_parse_ok("statements_and_semicolons",
                 "import ifj26.*\n"
                 "@main def main(): Unit =\n"
                 "  val x = 10; var y: Double = 2.5\n"
                 "  y = 3.0;\n"
                 "  val z = if x > 0 then 1 else 2\n"
                 "  return; return x + 1\n",
                 check_statements);

    run_parse_ok("bare_return_before_else_and_dedent",
                 "import ifj26.*\n"
                 "def f(x: Int): Unit =\n"
                 "  if x < 0 then return else return\n"
                 "  return\n",
                 NULL);

    run_parse_error("err_val_missing_initializer",
                    "import ifj26.*\n@main def main(): Unit =\n  val x: Int\n", ERR_SYNTAX);
    run_parse_error("err_var_missing_initializer",
                    "import ifj26.*\n@main def main(): Unit =\n  var x\n", ERR_SYNTAX);
    run_parse_error("err_assign_to_literal_expr",
                    "import ifj26.*\n@main def main(): Unit =\n  1 + 2 = 3\n", ERR_SYNTAX);
    run_parse_error("err_assign_to_func_call",
                    "import ifj26.*\n@main def main(): Unit =\n  foo() = 3\n", ERR_SYNTAX);
    run_parse_error("err_assign_to_member", "import ifj26.*\n@main def main(): Unit =\n  a.b = 3\n",
                    ERR_SYNTAX);
    run_parse_error("err_two_statements_same_line_no_semi",
                    "import ifj26.*\n@main def main(): Unit =\n  val a = 1 val b = 2\n",
                    ERR_SYNTAX);
}

/* ========================================================================= */
/*              5. CONTROL FLOW (IF, IF-EXPR, WHILE, FOR)                    */
/* ========================================================================= */

static void check_control_flow(ASTNode *program) {
    ASTNode *fn = program->data.program.declarations;
    ASTNode *s1 = fn->data.function_def.body->data.block.statements;
    // 1. if without else (BOOLTHEN)
    CHILD_ASSERT(s1 && s1->type == AST_IF_STATEMENT && s1->data.if_statement.else_block == NULL,
                 "s1 is if without else");

    // 2. if / else-if / else chain
    ASTNode *s2 = s1->next;
    CHILD_ASSERT(s2 && s2->type == AST_IF_STATEMENT && s2->data.if_statement.else_block != NULL &&
                     s2->data.if_statement.else_block->type == AST_IF_STATEMENT,
                 "s2 is else-if chain");

    // 3. while loop
    ASTNode *s3 = s2->next;
    CHILD_ASSERT(s3 && s3->type == AST_WHILE_LOOP && s3->data.while_loop.body->type == AST_BLOCK,
                 "s3 is multiline while loop");

    // 4. single-line for loop with to/by
    ASTNode *s4 = s3->next;
    CHILD_ASSERT(s4 && s4->type == AST_FOR_LOOP && !s4->data.for_loop.is_until &&
                     s4->data.for_loop.step != NULL && s4->data.for_loop.guards == NULL,
                 "s4 is single-line for loop with step");

    // 5. multiline for loop with until and guards
    ASTNode *s5 = s4->next;
    CHILD_ASSERT(s5 && s5->type == AST_FOR_LOOP && s5->data.for_loop.is_until &&
                     s5->data.for_loop.step == NULL && s5->data.for_loop.guards != NULL &&
                     s5->data.for_loop.guards->next != NULL &&
                     s5->data.for_loop.body->type == AST_BLOCK,
                 "s5 is multiline for loop with until, 2 guards, block body");

    // 6. if expression with multiline and mixed branches (CONTROL 5.3)
    ASTNode *s6 = s5->next;
    CHILD_ASSERT(s6 && s6->type == AST_VAR_DEF &&
                     s6->data.var_def.expression->type == AST_IF_STATEMENT &&
                     s6->data.var_def.expression->data.if_statement.then_block->type == AST_BLOCK &&
                     s6->data.var_def.expression->data.if_statement.else_block->type != AST_BLOCK,
                 "s6 is val with mixed multiline/inline if-expr");
}

static void test_control_flow(void) {
    printf("\n=== 5. Control Flow (if, if-expr, while, for) ===\n");

    run_parse_ok("if_else_if_while_for_variants",
                 "import ifj26.*\n"
                 "@main def main(): Unit =\n"
                 "  if true then print(1)\n"
                 "  if 1 < 2 then\n"
                 "    print(1)\n"
                 "  else if 2 < 3 then\n"
                 "    print(2)\n"
                 "  else\n"
                 "    print(3)\n"
                 "  while false do\n"
                 "    print(0)\n"
                 "  for i <- 1 to 10 by 2 do print(i)\n"
                 "  for\n"
                 "    j <- 0 until 5\n"
                 "    if j != 1\n"
                 "    if j < 4\n"
                 "  do\n"
                 "    print(j)\n"
                 "  val abs2 = if 1 < 2 then\n"
                 "    1\n"
                 "  else 2\n",
                 check_control_flow);

    run_parse_ok("for_single_line_with_guards",
                 "import ifj26.*\n"
                 "@main def main(): Unit =\n"
                 "  for i <- 1 to 10 by 2 if i != 3 if i < 8 do print(i)\n",
                 NULL);

    run_parse_ok("if_expr_inside_arithmetic_and_return",
                 "import ifj26.*\n"
                 "def f(x: Int): Int =\n"
                 "  val a = (if x < 0 then 0 - x else x) + 10\n"
                 "  return if a > 5 then a else 5\n",
                 NULL);

    run_parse_error("err_if_expr_missing_else",
                    "import ifj26.*\n@main def main(): Unit =\n  val x = if true then 1\n",
                    ERR_SYNTAX);
    run_parse_error("err_if_missing_then",
                    "import ifj26.*\n@main def main(): Unit =\n  if true print(1)\n", ERR_SYNTAX);
    run_parse_error("err_if_empty_then_block",
                    "import ifj26.*\n@main def main(): Unit =\n  if true then\n  else\n    ()\n",
                    ERR_SYNTAX);
    run_parse_error("err_while_missing_do",
                    "import ifj26.*\n@main def main(): Unit =\n  while true print(1)\n",
                    ERR_SYNTAX);
    run_parse_error("err_for_missing_larrow",
                    "import ifj26.*\n@main def main(): Unit =\n  for i = 1 to 5 do ()\n",
                    ERR_SYNTAX);
    run_parse_error("err_for_invalid_range_keyword",
                    "import ifj26.*\n@main def main(): Unit =\n  for i <- 1 down 5 do ()\n",
                    ERR_SYNTAX);
    run_parse_error("err_for_missing_do",
                    "import ifj26.*\n@main def main(): Unit =\n  for i <- 1 to 5 print(i)\n",
                    ERR_SYNTAX);
    run_parse_error("err_for_multiline_misaligned_do",
                    "import ifj26.*\n@main def main(): Unit =\n"
                    "  for\n"
                    "    i <- 1 to 5\n"
                    "    do\n"
                    "      print(i)\n",
                    ERR_SYNTAX);
}

/* ========================================================================= */
/*         6. EXPRESSIONS, CALLS, MEMBER ACCESS & INTERPOLATED STRINGS       */
/* ========================================================================= */

static void check_expressions_in_program(ASTNode *program) {
    ASTNode *fn = program->data.program.declarations;
    ASTNode *s1 = fn->data.function_def.body->data.block.statements;
    CHILD_ASSERT(s1 && s1->type == AST_VAR_DEF &&
                     s1->data.var_def.expression->type == AST_BINARY_OP &&
                     s1->data.var_def.expression->data.binary_op.op == TOKEN_PLUS,
                 "s1 has + at root");

    ASTNode *s2 = s1->next;
    CHILD_ASSERT(s2 && s2->type == AST_VAR_DEF &&
                     s2->data.var_def.expression->type == AST_FUNC_CALL &&
                     s2->data.var_def.expression->data.func_call.arg_lists != NULL &&
                     s2->data.var_def.expression->data.func_call.arg_lists->next != NULL,
                 "s2 is multi-arg-list call");

    ASTNode *s3 = s2->next;
    CHILD_ASSERT(
        s3 && s3->type == AST_VAR_DEF && s3->data.var_def.expression->type == AST_MEMBER_ACCESS &&
            strcmp(s3->data.var_def.expression->data.member_access.member_name, "toInt") == 0,
        "s3 is chained member access .toInt");

    ASTNode *s4 = s3->next;
    CHILD_ASSERT(s4 && s4->type == AST_VAR_DEF &&
                     s4->data.var_def.expression->type == AST_INTERPOLATED_STRING,
                 "s4 is interpolated string");
}

static void test_expressions_and_trailing_commas(void) {
    printf("\n=== 6. Expressions, Calls, Member Access & Interpolated Strings ===\n");

    run_parse_ok("exprs_calls_members_and_interp_in_program",
                 "import ifj26.*\n"
                 "@main def main(): Unit =\n"
                 "  val a = 1 + 2 * -3\n"
                 "  val b = add(1,\n"
                 "    2,\n"
                 "    )(3)\n"
                 "  val c = (1.5).floor.toInt\n"
                 "  val d = s\"a=$a b=${b + 1}\"\n"
                 "  val e = s\"\"\"multi\n$a\"\"\"\n"
                 "  val u = ()\n",
                 check_expressions_in_program);

    run_parse_error("err_trailing_comma_same_line_call",
                    "import ifj26.*\n@main def main(): Unit =\n  foo(1,)\n", ERR_SYNTAX);
    run_parse_error("err_non_assoc_relational",
                    "import ifj26.*\n@main def main(): Unit =\n  val x = 1 < 2 < 3\n", ERR_SYNTAX);
    run_parse_error("err_non_assoc_equality",
                    "import ifj26.*\n@main def main(): Unit =\n  val x = 1 == 2 == true\n",
                    ERR_SYNTAX);
    run_parse_error("err_unclosed_paren_in_expr",
                    "import ifj26.*\n@main def main(): Unit =\n  val x = (1 + 2\n", ERR_SYNTAX);
    run_parse_error("err_line_starts_with_operator",
                    "import ifj26.*\n@main def main(): Unit =\n  * 2\n", ERR_SYNTAX);
}

static bool is_running_under_valgrind(void) {
    if (getenv("IFJ_IN_VALGRIND") != NULL) {
        return true;
    }
    const char *ld_preload = getenv("LD_PRELOAD");
    return ld_preload != NULL &&
           (strstr(ld_preload, "valgrind") != NULL || strstr(ld_preload, "vgpreload") != NULL);
}

static void run_valgrind_self_check(const char *prog_path) {
    printf("\n=== 7. Valgrind Memory Check ===\n");
    if (prog_path == NULL) {
        record_fail("valgrind_memory_check", "missing argv[0]");
        return;
    }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail("valgrind_memory_check", "fork failed");
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            close(devnull);
        }
        setenv("IFJ_IN_VALGRIND", "1", 1);
        setenv("IFJ_VALGRIND_SUBPROCESS", "1", 1);
        execlp("valgrind", "valgrind", "-q", "--leak-check=full", "--show-leak-kinds=all",
               "--errors-for-leak-kinds=all", "--error-exitcode=42", prog_path, (char *)NULL);
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) != VALGRIND_ERROR_EXIT &&
        WEXITSTATUS(status) != 127) {
        record_pass("valgrind_memory_check");
    } else if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        record_fail("valgrind_memory_check", "failed to execute valgrind");
    } else if (WIFEXITED(status)) {
        char msg[128];
        snprintf(msg, sizeof(msg), "valgrind reported memory leaks/errors (exit %d)",
                 WEXITSTATUS(status));
        record_fail("valgrind_memory_check", msg);
    } else {
        record_fail("valgrind_memory_check", "valgrind terminated abnormally");
    }
}

int main(int argc, char **argv) {
    (void)argc;
    printf("==================================================\n");
    printf("   IFJ26 PARSER MODULE UNIT TESTS\n");
    printf("==================================================\n");

    test_prolog_and_token_lookahead();
    test_functions_and_paramlists();
    test_extensions();
    test_statements();
    test_control_flow();
    test_expressions_and_trailing_commas();

    if (!is_running_under_valgrind()) {
        run_valgrind_self_check(argv[0]);
    }

    printf("\n==================================================\n");
    printf("Parser Tests Summary: %d run, %d passed, %d failed\n", tests_run, tests_passed,
           tests_failed);
    printf("==================================================\n");

    if (valgrind_error_seen) {
        return VALGRIND_ERROR_EXIT;
    }
    return tests_failed > 0 ? 1 : 0;
}
