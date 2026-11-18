/**
 * @file test_codegen.c
 * @brief Unit tests for the codegen module verified with the ic26int interpreter.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/ast.h"
#include "../src/codegen.h"
#include "../src/error.h"
#include "../src/parser.h"
#include "../src/symtable.h"

static const char *g_interp_path = "../ic26int-linux-x86_64";

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

/* ========================================================================= */
/*                          AST BUILDER HELPERS                              */
/* ========================================================================= */

static ASTNode *link_nodes(ASTNode *first, ...) {
    va_list args;
    va_start(args, first);
    ASTNode *head = first;
    ASTNode *tail = first;
    if (tail != NULL) {
        while (tail->next != NULL) {
            tail = tail->next;
        }
        for (;;) {
            ASTNode *n = va_arg(args, ASTNode *);
            if (n == NULL) {
                break;
            }
            tail->next = n;
            while (tail->next != NULL) {
                tail = tail->next;
            }
        }
    }
    va_end(args);
    return head;
}

static ASTNode *n_int(int v) {
    ASTNode *n = create_int_literal_node(v);
    n->value_type = INT;
    return n;
}

static ASTNode *n_dbl(double v) {
    ASTNode *n = create_double_literal_node(v);
    n->value_type = DOUBLE;
    return n;
}

static ASTNode *n_str(const char *s) {
    ASTNode *n = create_string_literal_node((char *)s);
    n->value_type = STRING;
    return n;
}

static ASTNode *n_bool(bool b) {
    ASTNode *n = create_boolean_literal_node(b);
    n->value_type = BOOLEAN;
    return n;
}

static ASTNode *n_unit(void) {
    ASTNode *n = create_unit_literal_node();
    n->value_type = UNIT;
    return n;
}

static ASTNode *n_id(const char *name, DataType t) {
    ASTNode *n = create_identifier_node((char *)name);
    n->value_type = t;
    return n;
}

static ASTNode *n_bin(TokenType op, ASTNode *l, ASTNode *r, DataType t) {
    ASTNode *n = create_binary_op_node(op, l, r);
    n->value_type = t;
    return n;
}

static ASTNode *n_un(TokenType op, ASTNode *operand, DataType t) {
    ASTNode *n = create_unary_op_node(op, operand);
    n->value_type = t;
    return n;
}

static ASTNode *n_block(ASTNode *stmts, DataType t) {
    ASTNode *n = create_block_node(stmts);
    n->value_type = t;
    return n;
}

static ASTNode *n_val(const char *name, DataType explicit_t, DataType resolved_t, ASTNode *expr) {
    ASTNode *n = create_var_def_node((char *)name, false, explicit_t, expr);
    n->value_type = resolved_t;
    return n;
}

static ASTNode *n_var(const char *name, DataType explicit_t, DataType resolved_t, ASTNode *expr) {
    ASTNode *n = create_var_def_node((char *)name, true, explicit_t, expr);
    n->value_type = resolved_t;
    return n;
}

static ASTNode *n_assign(const char *name, ASTNode *expr, DataType t) {
    ASTNode *n = create_var_assign_node((char *)name, expr);
    n->value_type = t;
    return n;
}

static ASTNode *n_if(ASTNode *cond, ASTNode *then_b, ASTNode *else_b, DataType t) {
    ASTNode *n = create_if_node(cond, then_b, else_b);
    n->value_type = t;
    return n;
}

static ASTNode *n_while(ASTNode *cond, ASTNode *body) {
    ASTNode *n = create_while_node(cond, body);
    n->value_type = UNIT;
    return n;
}

static ASTNode *n_for(const char *iter, ASTNode *from, ASTNode *to_or_until, bool is_until,
                      ASTNode *step, ASTNode *guards, ASTNode *body) {
    ASTNode *n =
        create_for_loop_node((char *)iter, from, to_or_until, is_until, step, guards, body);
    n->value_type = UNIT;
    return n;
}

static ASTNode *n_ret(ASTNode *expr) {
    ASTNode *n = create_return_node(expr);
    n->value_type = UNIT;
    return n;
}

static ASTNode *n_param(const char *name, DataType t) {
    ASTNode *n = create_parameter_node((char *)name, t);
    n->value_type = t;
    return n;
}

static ASTNode *n_plist(ASTNode *params) {
    return create_param_list_node(params);
}

static ASTNode *n_alist(ASTNode *args) {
    return create_arg_list_node(args);
}

static ASTNode *n_call(const char *name, ASTNode *arg_lists, DataType ret_t) {
    ASTNode *n = create_func_call_node((char *)name, arg_lists);
    n->value_type = ret_t;
    return n;
}

static ASTNode *n_call1(const char *name, ASTNode *arg, DataType ret_t) {
    return n_call(name, n_alist(arg), ret_t);
}

static ASTNode *n_call0(const char *name, DataType ret_t) {
    return n_call(name, n_alist(NULL), ret_t);
}

static ASTNode *n_member(ASTNode *obj, const char *member, ASTNode *arg_lists, DataType ret_t) {
    ASTNode *n = create_member_access_node(obj, (char *)member, arg_lists);
    n->value_type = ret_t;
    return n;
}

static ASTNode *n_interp(ASTNode *parts) {
    ASTNode *n = create_interpolated_string_node(parts);
    n->value_type = STRING;
    return n;
}

static ASTNode *n_fn(const char *name, ASTNode *param_lists, DataType ret_t, bool declared,
                     ASTNode *ext_recv, bool is_main, ASTNode *body) {
    ASTNode *n = create_function_def_node((char *)name, param_lists, ret_t, body, declared,
                                          ext_recv, is_main);
    n->value_type = ret_t;
    return n;
}

static ASTNode *n_print(ASTNode *arg) {
    return n_call1("print", arg, UNIT);
}

static ASTNode *n_main_prog(ASTNode *main_stmts, ASTNode *extra_fns) {
    ASTNode *main_fn =
        n_fn("main", n_plist(NULL), UNIT, true, NULL, true, n_block(main_stmts, UNIT));
    if (extra_fns != NULL) {
        main_fn->next = extra_fns;
    }
    return create_program_node(main_fn);
}

/* ========================================================================= */
/*                          EXECUTION HARNESS                                */
/* ========================================================================= */

static char *read_all_fd(int fd, size_t *out_len) {
    size_t cap = 256;
    size_t len = 0;
    char *buf = malloc(cap);
    if (buf == NULL) {
        return NULL;
    }
    for (;;) {
        if (len + 128 >= cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (tmp == NULL) {
                free(buf);
                return NULL;
            }
            buf = tmp;
        }
        ssize_t r = read(fd, buf + len, cap - len - 1);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            free(buf);
            return NULL;
        }
        if (r == 0) {
            break;
        }
        len += (size_t)r;
    }
    buf[len] = '\0';
    if (out_len != NULL) {
        *out_len = len;
    }
    return buf;
}

static void record_pass(const char *name) {
    tests_run++;
    tests_passed++;
    printf("  [PASS] %s\n", name);
}

static void record_fail(const char *name, const char *detail) {
    tests_run++;
    tests_failed++;
    fprintf(stderr, "  [FAIL] %s: %s\n", name, detail);
}

static bool run_interpreter_on_code(const char *code, const char *stdin_data, int *out_exit,
                                    char **out_stdout, char **out_stderr) {
    char code_path[] = "/tmp/ifj26_cg_test_XXXXXX";
    int code_fd = mkstemp(code_path);
    if (code_fd < 0) {
        perror("mkstemp");
        return false;
    }

    size_t code_len = strlen(code);
    size_t written = 0;
    while (written < code_len) {
        ssize_t w = write(code_fd, code + written, code_len - written);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(code_fd);
            unlink(code_path);
            return false;
        }
        written += (size_t)w;
    }
    close(code_fd);

    int in_pipe[2] = {-1, -1};
    int out_pipe[2] = {-1, -1};
    int err_pipe[2] = {-1, -1};
    if (pipe(in_pipe) != 0 || pipe(out_pipe) != 0 || pipe(err_pipe) != 0) {
        unlink(code_path);
        return false;
    }

    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        unlink(code_path);
        return false;
    }

    if (pid == 0) {
        dup2(in_pipe[0], STDIN_FILENO);
        dup2(out_pipe[1], STDOUT_FILENO);
        dup2(err_pipe[1], STDERR_FILENO);

        close(in_pipe[0]);
        close(in_pipe[1]);
        close(out_pipe[0]);
        close(out_pipe[1]);
        close(err_pipe[0]);
        close(err_pipe[1]);

        execl(g_interp_path, g_interp_path, code_path, (char *)NULL);
        _exit(127);
    }

    close(in_pipe[0]);
    close(out_pipe[1]);
    close(err_pipe[1]);

    if (stdin_data != NULL) {
        size_t in_len = strlen(stdin_data);
        size_t pos = 0;
        while (pos < in_len) {
            ssize_t w = write(in_pipe[1], stdin_data + pos, in_len - pos);
            if (w < 0) {
                if (errno == EINTR) {
                    continue;
                }
                break;
            }
            pos += (size_t)w;
        }
    }
    close(in_pipe[1]);

    *out_stdout = read_all_fd(out_pipe[0], NULL);
    *out_stderr = read_all_fd(err_pipe[0], NULL);
    close(out_pipe[0]);
    close(err_pipe[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    unlink(code_path);

    if (WIFEXITED(status)) {
        *out_exit = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *out_exit = 128 + WTERMSIG(status);
    } else {
        *out_exit = -1;
    }
    return true;
}

static bool generate_to_string(ASTNode *program, char **out_code) {
    char tmp_path[] = "/tmp/ifj26_gen_XXXXXX";
    int fd = mkstemp(tmp_path);
    if (fd < 0) {
        return false;
    }
    FILE *f = fdopen(fd, "w+");
    if (f == NULL) {
        close(fd);
        unlink(tmp_path);
        return false;
    }

    ScopeStack stack;
    scope_init(&stack);
    symtable_init_builtins(&stack);

    generate_code(program, f, NULL, &stack);
    fflush(f);
    fseek(f, 0, SEEK_SET);

    *out_code = read_all_fd(fileno(f), NULL);

    fclose(f);
    unlink(tmp_path);
    scope_destroy(&stack);
    return (*out_code != NULL);
}

static void check_prog_io(const char *name, ASTNode *program, const char *stdin_data,
                          int expected_exit, const char *expected_stdout) {
    char *code = NULL;
    if (!generate_to_string(program, &code)) {
        record_fail(name, "failed to generate code to temp file");
        free_ast(program);
        return;
    }

    int actual_exit = -1;
    char *actual_out = NULL;
    char *actual_err = NULL;
    bool ok = run_interpreter_on_code(code, stdin_data, &actual_exit, &actual_out, &actual_err);
    if (!ok) {
        record_fail(name, "failed to execute interpreter");
    } else if (actual_exit != expected_exit) {
        char msg[2048];
        snprintf(msg, sizeof(msg),
                 "exit code mismatch: expected %d, got %d\n--- stdout ---\n%s\n--- stderr "
                 "---\n%s\n--- code ---\n%s",
                 expected_exit, actual_exit, actual_out ? actual_out : "",
                 actual_err ? actual_err : "", code);
        record_fail(name, msg);
    } else if (expected_stdout != NULL &&
               (actual_out == NULL || strcmp(actual_out, expected_stdout) != 0)) {
        char msg[2048];
        snprintf(msg, sizeof(msg),
                 "stdout mismatch:\n  expected: [%s]\n  actual:   [%s]\n--- stderr ---\n%s\n--- "
                 "code ---\n%s",
                 expected_stdout, actual_out ? actual_out : "(null)", actual_err ? actual_err : "",
                 code);
        record_fail(name, msg);
    } else {
        record_pass(name);
    }

    free(actual_out);
    free(actual_err);
    free(code);
    free_ast(program);
}

static void check_prog(const char *name, ASTNode *program, const char *expected_stdout) {
    check_prog_io(name, program, NULL, 0, expected_stdout);
}

static void check_prog_exit(const char *name, ASTNode *program, int expected_exit) {
    check_prog_io(name, program, NULL, expected_exit, NULL);
}

static void check_codegen_internal_error(const char *name, ASTNode *program, bool null_out,
                                         int expected_exit) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        free_ast(program);
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        FILE *out = null_out ? NULL : stdout;
        ScopeStack stack;
        scope_init(&stack);
        generate_code(program, out, NULL, &stack);
        scope_destroy(&stack);
        free_ast(program);
        _exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    free_ast(program);

    if (WIFEXITED(status) && WEXITSTATUS(status) == expected_exit) {
        record_pass(name);
    } else {
        char msg[128];
        snprintf(msg, sizeof(msg), "expected compiler exit %d, got %d", expected_exit,
                 WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        record_fail(name, msg);
    }
}

/* ========================================================================= */
/*                           1. PROGRAM STRUCTURE                            */
/* ========================================================================= */

static void test_program_structure_and_errors(void) {
    printf("\n=== 1. Program Structure & Internal Error Checks ===\n");

    // Empty Unit body using literal ()
    check_prog("main_unit_literal", n_main_prog(n_unit(), NULL), "");

    // @main defined last (after helper function)
    ASTNode *helper =
        n_fn("greet", n_plist(NULL), UNIT, true, NULL, false, n_block(n_print(n_str("hi")), UNIT));
    ASTNode *main_fn =
        n_fn("entry", n_plist(NULL), UNIT, true, NULL, true, n_block(n_call0("greet", UNIT), UNIT));
    helper->next = main_fn;
    check_prog("main_defined_last_custom_name", create_program_node(helper), "hi");

    // Verify header and EXIT int@0 emitted
    ASTNode *p = n_main_prog(n_print(n_int(1)), NULL);
    char *code = NULL;
    if (generate_to_string(p, &code) && strncmp(code, ".IFJcode26\n", 11) == 0 &&
        strstr(code, "EXIT int@0\n") != NULL) {
        record_pass("header_and_exit0_present");
    } else {
        record_fail("header_and_exit0_present", "missing .IFJcode26 header or EXIT int@0");
    }
    free(code);
    free_ast(p);

    // Error paths: NULL output, NULL program, missing @main
    check_codegen_internal_error("null_out_returns_99", n_main_prog(n_unit(), NULL), true,
                                 ERR_INTERNAL);
    check_codegen_internal_error("null_program_returns_99", NULL, false, ERR_INTERNAL);
    check_codegen_internal_error(
        "missing_main_returns_99",
        create_program_node(n_fn("f", n_plist(NULL), UNIT, true, NULL, false, n_unit())), false,
        ERR_INTERNAL);
}

/* ========================================================================= */
/*                           2. LITERALS & STRINGS                           */
/* ========================================================================= */

static void test_literals_and_strings(void) {
    printf("\n=== 2. Literals & String Escaping ===\n");

    check_prog(
        "literals_int_pos_zero_neg",
        n_main_prog(link_nodes(n_print(n_int(0)), n_print(n_str("|")), n_print(n_int(42)),
                               n_print(n_str("|")), n_print(n_un(TOKEN_MINUS, n_int(42), INT)),
                               n_print(n_str("|")), n_print(n_int(2147483647)), NULL),
                    NULL),
        "0|42|-42|2147483647");

    check_prog(
        "literals_double_and_tostr",
        n_main_prog(link_nodes(n_print(n_call1("toStr", n_dbl(0.0), STRING)), n_print(n_str("|")),
                               n_print(n_call1("toStr", n_dbl(1.2345), STRING)),
                               n_print(n_str("|")), n_print(n_call1("toStr", n_dbl(-2.5), STRING)),
                               n_print(n_str("|")), n_print(n_dbl(1.5)), NULL),
                    NULL),
        "0.00|1.23|-2.50|0x1.8p+0");

    check_prog("literals_string_escapes",
               n_main_prog(link_nodes(n_print(n_str("")), n_print(n_str("hello world")),
                                      n_print(n_str("#hash\\slash\"quote\n\t\r")),
                                      n_print(n_str("\x01")), NULL),
                           NULL),
               "hello world#hash\\slash\"quote\n\t\r\x01");

    check_prog(
        "literals_bool_and_unit",
        n_main_prog(link_nodes(n_print(n_bool(true)), n_print(n_str("|")), n_print(n_bool(false)),
                               n_print(n_str("|")), n_print(n_unit()), NULL),
                    NULL),
        "true|false|()");
}

/* ========================================================================= */
/*                           3. EXPRESSIONS & OPS                            */
/* ========================================================================= */

static void test_expressions_and_operators(void) {
    printf("\n=== 3. Arithmetic, Relational, Unary & Boolean Short-Circuit ===\n");

    // Integer arithmetic + truncating negative division
    check_prog(
        "int_arithmetic_and_neg_div",
        n_main_prog(
            link_nodes(n_print(n_bin(TOKEN_PLUS, n_int(10), n_int(3), INT)), n_print(n_str(",")),
                       n_print(n_bin(TOKEN_MINUS, n_int(10), n_int(3), INT)), n_print(n_str(",")),
                       n_print(n_bin(TOKEN_MUL, n_int(-4), n_int(3), INT)), n_print(n_str(",")),
                       n_print(n_bin(TOKEN_DIV, n_int(7), n_int(2), INT)), n_print(n_str(",")),
                       n_print(n_bin(TOKEN_DIV, n_un(TOKEN_MINUS, n_int(7), INT), n_int(2), INT)),
                       n_print(n_str(",")),
                       n_print(n_bin(TOKEN_DIV, n_int(7), n_un(TOKEN_MINUS, n_int(2), INT), INT)),
                       n_print(n_str(",")),
                       n_print(n_bin(TOKEN_DIV, n_un(TOKEN_MINUS, n_int(7), INT),
                                     n_un(TOKEN_MINUS, n_int(2), INT), INT)),
                       n_print(n_str(",")),
                       n_print(n_bin(TOKEN_DIV, n_int(0), n_un(TOKEN_MINUS, n_int(5), INT), INT)),
                       NULL),
            NULL),
        "13,7,-12,3,-3,-3,3,0");

    // Division by zero runtime error 57
    check_prog_exit("int_div_zero_exit_57",
                    n_main_prog(n_print(n_bin(TOKEN_DIV, n_int(7), n_int(0), INT)), NULL), 57);
    check_prog_exit("double_div_zero_exit_57",
                    n_main_prog(n_print(n_bin(TOKEN_DIV, n_dbl(7.0), n_dbl(0.0), DOUBLE)), NULL),
                    57);

    // Double & mixed Int/Double promotion
    check_prog(
        "double_and_mixed_promotion",
        n_main_prog(
            link_nodes(
                n_print(n_call1("toStr", n_bin(TOKEN_PLUS, n_int(2), n_dbl(1.5), DOUBLE), STRING)),
                n_print(n_str(",")),
                n_print(n_call1("toStr", n_bin(TOKEN_MINUS, n_dbl(5.5), n_int(2), DOUBLE), STRING)),
                n_print(n_str(",")),
                n_print(n_call1("toStr", n_bin(TOKEN_MUL, n_int(3), n_dbl(2.5), DOUBLE), STRING)),
                n_print(n_str(",")),
                n_print(n_call1("toStr", n_bin(TOKEN_DIV, n_int(7), n_dbl(2.0), DOUBLE), STRING)),
                NULL),
            NULL),
        "3.50,3.50,7.50,3.50");

    // Unary +, -, !
    check_prog(
        "unary_operators",
        n_main_prog(
            link_nodes(n_print(n_un(TOKEN_PLUS, n_int(9), INT)), n_print(n_str(",")),
                       n_print(n_un(TOKEN_MINUS, n_int(9), INT)), n_print(n_str(",")),
                       n_print(n_call1("toStr", n_un(TOKEN_MINUS, n_dbl(1.5), DOUBLE), STRING)),
                       n_print(n_str(",")), n_print(n_un(TOKEN_NOT, n_bool(true), BOOLEAN)),
                       n_print(n_str(",")),
                       n_print(n_un(TOKEN_NOT, n_un(TOKEN_NOT, n_bool(true), BOOLEAN), BOOLEAN)),
                       NULL),
            NULL),
        "9,-9,-1.50,false,true");

    // String concatenation
    check_prog(
        "string_concat",
        n_main_prog(n_print(n_bin(TOKEN_PLUS, n_str("foo "), n_str("bar#1\\"), STRING)), NULL),
        "foo bar#1\\");

    // Relational & equality on Int, Double, Mixed, String, Boolean, Unit
    check_prog(
        "relational_and_equality",
        n_main_prog(link_nodes(n_print(n_bin(TOKEN_LT, n_int(2), n_int(3), BOOLEAN)),
                               n_print(n_bin(TOKEN_LTE, n_int(3), n_int(3), BOOLEAN)),
                               n_print(n_bin(TOKEN_GT, n_int(2), n_int(3), BOOLEAN)),
                               n_print(n_bin(TOKEN_GTE, n_int(4), n_int(4), BOOLEAN)),
                               n_print(n_bin(TOKEN_EQ, n_int(2), n_dbl(2.0), BOOLEAN)),
                               n_print(n_bin(TOKEN_NEQ, n_int(2), n_dbl(2.5), BOOLEAN)),
                               n_print(n_bin(TOKEN_LT, n_int(2), n_dbl(2.5), BOOLEAN)),
                               n_print(n_bin(TOKEN_EQ, n_un(TOKEN_MINUS, n_dbl(0.0), DOUBLE),
                                             n_dbl(0.0), BOOLEAN)),
                               n_print(n_bin(TOKEN_LT, n_str("abc"), n_str("abd"), BOOLEAN)),
                               n_print(n_bin(TOKEN_GTE, n_str("ab"), n_str("a"), BOOLEAN)),
                               n_print(n_bin(TOKEN_EQ, n_bool(true), n_bool(true), BOOLEAN)),
                               n_print(n_bin(TOKEN_NEQ, n_bool(true), n_bool(false), BOOLEAN)),
                               n_print(n_bin(TOKEN_EQ, n_unit(), n_unit(), BOOLEAN)),
                               n_print(n_bin(TOKEN_NEQ, n_unit(), n_unit(), BOOLEAN)), NULL),
                    NULL),
        "truetruefalsetruetruetruetruetruetruetruetruetruetruefalse");

    // Short-circuit && and || with side-effect helper
    ASTNode *ping_fn =
        n_fn("ping", n_plist(n_param("tag", STRING)), BOOLEAN, true, NULL, false,
             n_block(link_nodes(n_print(n_id("tag", STRING)), n_bool(true), NULL), BOOLEAN));
    ASTNode *ping_false =
        n_fn("pingF", n_plist(n_param("tag", STRING)), BOOLEAN, true, NULL, false,
             n_block(link_nodes(n_print(n_id("tag", STRING)), n_bool(false), NULL), BOOLEAN));
    ping_fn->next = ping_false;
    check_prog("boolean_short_circuit",
               n_main_prog(link_nodes(
                               // false && ping("A") -> must NOT print A
                               n_print(n_bin(TOKEN_AND, n_bool(false),
                                             n_call1("ping", n_str("A"), BOOLEAN), BOOLEAN)),
                               n_print(n_str("|")),
                               // true || ping("B") -> must NOT print B
                               n_print(n_bin(TOKEN_OR, n_bool(true),
                                             n_call1("ping", n_str("B"), BOOLEAN), BOOLEAN)),
                               n_print(n_str("|")),
                               // true && pingF("C") -> prints C, false
                               n_print(n_bin(TOKEN_AND, n_bool(true),
                                             n_call1("pingF", n_str("C"), BOOLEAN), BOOLEAN)),
                               n_print(n_str("|")),
                               // false || ping("D") -> prints D, true
                               n_print(n_bin(TOKEN_OR, n_bool(false),
                                             n_call1("ping", n_str("D"), BOOLEAN), BOOLEAN)),
                               NULL),
                           ping_fn),
               "false|true|Cfalse|Dtrue");

    // Left-to-right operand evaluation when RHS mutates LHS variable via if-expression
    check_prog(
        "eval_order_lhs_var_mutated_by_rhs_if_expr",
        n_main_prog(
            link_nodes(
                n_var("x", UNKNOWN, INT, n_int(10)),
                n_val("y", UNKNOWN, INT,
                      n_bin(TOKEN_PLUS, n_id("x", INT),
                            n_if(n_bool(true),
                                 n_block(link_nodes(n_assign("x", n_int(99), INT), n_int(2), NULL),
                                         INT),
                                 n_int(0), INT),
                            INT)),
                n_print(n_id("y", INT)), n_print(n_str(",")), n_print(n_id("x", INT)), NULL),
            NULL),
        "12,99");
}

/* ========================================================================= */
/*                       4. VARIABLES, SCOPES & SHADOWING                    */
/* ========================================================================= */

static void test_variables_and_scopes(void) {
    printf("\n=== 4. Variables, Assignments & Scopes ===\n");

    // Explicit Double initialized/assigned from Int
    check_prog("var_implicit_int_to_double",
               n_main_prog(link_nodes(n_var("d", DOUBLE, DOUBLE, n_int(5)),
                                      n_print(n_call1("toStr", n_id("d", DOUBLE), STRING)),
                                      n_print(n_str(",")), n_assign("d", n_int(7), INT),
                                      n_print(n_call1("toStr", n_id("d", DOUBLE), STRING)), NULL),
                           NULL),
               "5.00,7.00");

    // Shadowing in inner block reads outer value in initializer and preserves outer value
    check_prog(
        "scope_shadowing_preserves_outer",
        n_main_prog(
            link_nodes(
                n_var("x", UNKNOWN, INT, n_int(10)),
                n_if(n_bool(true),
                     n_block(link_nodes(n_val("x", UNKNOWN, INT,
                                              n_bin(TOKEN_PLUS, n_id("x", INT), n_int(5), INT)),
                                        n_print(n_id("x", INT)), n_print(n_str(",")),
                                        n_if(n_bool(true),
                                             n_block(link_nodes(n_var("x", UNKNOWN, INT, n_int(99)),
                                                                n_print(n_id("x", INT)),
                                                                n_print(n_str(",")), NULL),
                                                     UNIT),
                                             NULL, UNIT),
                                        n_print(n_id("x", INT)), n_print(n_str(",")), NULL),
                             UNIT),
                     NULL, UNIT),
                n_print(n_id("x", INT)), NULL),
            NULL),
        "15,99,15,10");

    // Variable defined inside while loop (hoisted DEFVAR must not fail on iteration 2+)
    check_prog(
        "defvar_hoisted_in_while_loop",
        n_main_prog(
            link_nodes(
                n_var("i", UNKNOWN, INT, n_int(0)), n_var("sum", UNKNOWN, INT, n_int(0)),
                n_while(
                    n_bin(TOKEN_LT, n_id("i", INT), n_int(4), BOOLEAN),
                    n_block(
                        link_nodes(
                            n_val("sq", UNKNOWN, INT,
                                  n_bin(TOKEN_MUL, n_id("i", INT), n_id("i", INT), INT)),
                            n_assign("sum",
                                     n_bin(TOKEN_PLUS, n_id("sum", INT), n_id("sq", INT), INT),
                                     INT),
                            n_assign("i", n_bin(TOKEN_PLUS, n_id("i", INT), n_int(1), INT), INT),
                            NULL),
                        UNIT)),
                n_print(n_id("sum", INT)), NULL),
            NULL),
        "14");

    // Shadowing a parameter in top-level function block
    ASTNode *shadow_fn = n_fn(
        "shadowParam", n_plist(n_param("p", INT)), INT, true, NULL, false,
        n_block(
            link_nodes(n_val("p", UNKNOWN, INT, n_bin(TOKEN_PLUS, n_id("p", INT), n_int(10), INT)),
                       n_id("p", INT), NULL),
            INT));
    check_prog("shadow_param_in_fn_body_block",
               n_main_prog(n_print(n_call1("shadowParam", n_int(5), INT)), shadow_fn), "15");
}

/* ========================================================================= */
/*                    5. CONTROL FLOW (IF, WHILE, FOR)                       */
/* ========================================================================= */

static void test_control_flow(void) {
    printf("\n=== 5. Control Flow: if/if-expr, while, for ===\n");

    // if-expression: inline, multiline block, else-if, nested if, mixed Int/Double, Unit branches
    check_prog(
        "if_expr_variants",
        n_main_prog(
            link_nodes(
                n_var("x", UNKNOWN, INT, n_un(TOKEN_MINUS, n_int(5), INT)),
                n_val("abs_x", UNKNOWN, INT,
                      n_if(n_bin(TOKEN_LT, n_id("x", INT), n_int(0), BOOLEAN),
                           n_bin(TOKEN_MINUS, n_int(0), n_id("x", INT), INT), n_id("x", INT), INT)),
                n_print(n_id("abs_x", INT)), n_print(n_str("|")),
                // else-if chain as expression returning Double (mixed Int + Double)
                n_val("grade", UNKNOWN, DOUBLE,
                      n_if(n_bin(TOKEN_LT, n_id("x", INT), n_int(-10), BOOLEAN), n_int(1),
                           n_if(n_bin(TOKEN_LT, n_id("x", INT), n_int(0), BOOLEAN), n_dbl(2.5),
                                n_int(3), DOUBLE),
                           DOUBLE)),
                n_print(n_call1("toStr", n_id("grade", DOUBLE), STRING)), n_print(n_str("|")),
                // if-expression inside arithmetic
                n_val("plus10", UNKNOWN, INT,
                      n_bin(TOKEN_PLUS,
                            n_if(n_bin(TOKEN_EQ, n_id("abs_x", INT), n_int(5), BOOLEAN),
                                 n_block(link_nodes(n_val("t", UNKNOWN, INT, n_int(20)),
                                                    n_id("t", INT), NULL),
                                         INT),
                                 n_int(0), INT),
                            n_int(10), INT)),
                n_print(n_id("plus10", INT)), n_print(n_str("|")),
                // if-expression with Unit branches
                n_val("u", UNKNOWN, UNIT, n_if(n_bool(true), n_print(n_str("U")), n_unit(), UNIT)),
                n_print(n_id("u", UNIT)), NULL),
            NULL),
        "5|2.50|30|U()");

    // if-expression where one branch returns early from function
    ASTNode *ret_branch_fn =
        n_fn("earlyIf", n_plist(n_param("n", INT)), INT, true, NULL, false,
             n_block(link_nodes(n_val("v", UNKNOWN, INT,
                                      n_if(n_bin(TOKEN_LT, n_id("n", INT), n_int(0), BOOLEAN),
                                           n_ret(n_int(-1)), n_id("n", INT), INT)),
                                n_bin(TOKEN_PLUS, n_id("v", INT), n_int(100), INT), NULL),
                     INT));
    check_prog(
        "if_expr_with_return_branch",
        n_main_prog(link_nodes(n_print(n_call1("earlyIf", n_int(-5), INT)), n_print(n_str(",")),
                               n_print(n_call1("earlyIf", n_int(7), INT)), NULL),
                    ret_branch_fn),
        "-1,107");

    // while: 0 iterations + nested while + early return from while
    ASTNode *while_ret_fn = n_fn(
        "whileRet", n_plist(n_param("limit", INT)), INT, true, NULL, false,
        n_block(
            link_nodes(
                n_var("k", UNKNOWN, INT, n_int(0)),
                n_while(
                    n_bin(TOKEN_LT, n_id("k", INT), n_int(100), BOOLEAN),
                    n_block(link_nodes(
                                n_if(n_bin(TOKEN_EQ, n_id("k", INT), n_id("limit", INT), BOOLEAN),
                                     n_ret(n_id("k", INT)), NULL, UNIT),
                                n_assign("k", n_bin(TOKEN_PLUS, n_id("k", INT), n_int(1), INT),
                                         INT),
                                NULL),
                            UNIT)),
                n_ret(n_int(-1)), NULL),
            INT));
    check_prog(
        "while_zero_nested_and_return",
        n_main_prog(
            link_nodes(
                n_while(n_bool(false), n_print(n_str("NEVER"))), n_var("i", UNKNOWN, INT, n_int(1)),
                n_while(
                    n_bin(TOKEN_LTE, n_id("i", INT), n_int(3), BOOLEAN),
                    n_block(
                        link_nodes(
                            n_var("j", UNKNOWN, INT, n_int(1)),
                            n_while(n_bin(TOKEN_LTE, n_id("j", INT), n_id("i", INT), BOOLEAN),
                                    n_block(link_nodes(n_print(n_id("j", INT)),
                                                       n_assign("j",
                                                                n_bin(TOKEN_PLUS, n_id("j", INT),
                                                                      n_int(1), INT),
                                                                INT),
                                                       NULL),
                                            UNIT)),
                            n_print(n_str(";")),
                            n_assign("i", n_bin(TOKEN_PLUS, n_id("i", INT), n_int(1), INT), INT),
                            NULL),
                        UNIT)),
                n_print(n_call1("whileRet", n_int(7), INT)), NULL),
            while_ret_fn),
        "1;12;123;7");

    // for loops: to, until, empty ranges, positive step, negative step, guards
    check_prog(
        "for_to_until_step_guards",
        n_main_prog(
            link_nodes(
                // 1 to 4 -> 1234
                n_for("i", n_int(1), n_int(4), false, NULL, NULL, n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 5 to 1 -> empty
                n_for("i", n_int(5), n_int(1), false, NULL, NULL, n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 1 until 4 -> 123
                n_for("i", n_int(1), n_int(4), true, NULL, NULL, n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 4 until 4 -> empty
                n_for("i", n_int(4), n_int(4), true, NULL, NULL, n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 1 to 6 by 2 -> 135
                n_for("i", n_int(1), n_int(6), false, n_int(2), NULL, n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 5 to 1 by -2 -> 531
                n_for("i", n_int(5), n_int(1), false, n_un(TOKEN_MINUS, n_int(2), INT), NULL,
                      n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 5 until 1 by -2 -> 53
                n_for("i", n_int(5), n_int(1), true, n_un(TOKEN_MINUS, n_int(2), INT), NULL,
                      n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 1 to 5 by -1 -> empty
                n_for("i", n_int(1), n_int(5), false, n_un(TOKEN_MINUS, n_int(1), INT), NULL,
                      n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 3 to 3 -> 3; 3 to 3 by -1 -> 3; 3 until 3 by -1 -> empty
                n_for("i", n_int(3), n_int(3), false, NULL, NULL, n_print(n_id("i", INT))),
                n_for("i", n_int(3), n_int(3), false, n_un(TOKEN_MINUS, n_int(1), INT), NULL,
                      n_print(n_id("i", INT))),
                n_for("i", n_int(3), n_int(3), true, n_un(TOKEN_MINUS, n_int(1), INT), NULL,
                      n_print(n_id("i", INT))),
                n_print(n_str("|")),
                // 0 until 7 if i != 2 if i < 5 -> 0134
                n_for("i", n_int(0), n_int(7), true, NULL,
                      link_nodes(n_bin(TOKEN_NEQ, n_id("i", INT), n_int(2), BOOLEAN),
                                 n_bin(TOKEN_LT, n_id("i", INT), n_int(5), BOOLEAN), NULL),
                      n_print(n_id("i", INT))),
                NULL),
            NULL),
        "1234||123||135|531|53||33|0134");

    // for loop: bounds & step evaluated once; iterator shadows outer var & reads outer in bounds
    ASTNode *once_fn = n_fn("bump", n_plist(n_param("v", INT)), INT, true, NULL, false,
                            n_block(link_nodes(n_print(n_str("B")), n_id("v", INT), NULL), INT));
    check_prog(
        "for_bounds_evaluated_once_and_shadow",
        n_main_prog(link_nodes(n_var("i", UNKNOWN, INT, n_int(2)),
                               n_for("i", n_id("i", INT), n_call1("bump", n_int(4), INT), false,
                                     n_call1("bump", n_int(1), INT), NULL, n_print(n_id("i", INT))),
                               n_print(n_str(",")), n_print(n_id("i", INT)), NULL),
                    once_fn),
        "BB234,2");

    // for loop: zero step at runtime -> EXIT int@40
    check_prog_exit("for_zero_step_exit_40",
                    n_main_prog(link_nodes(n_var("s", UNKNOWN, INT, n_int(0)),
                                           n_for("i", n_int(1), n_int(5), false, n_id("s", INT),
                                                 NULL, n_print(n_id("i", INT))),
                                           NULL),
                                NULL),
                    40);

    // for loop: return from inside for loop
    ASTNode *for_ret_fn = n_fn(
        "findGt", n_plist(n_param("target", INT)), INT, true, NULL, false,
        n_block(link_nodes(n_for("i", n_int(1), n_int(10), false, NULL, NULL,
                                 n_if(n_bin(TOKEN_GT, n_id("i", INT), n_id("target", INT), BOOLEAN),
                                      n_ret(n_id("i", INT)), NULL, UNIT)),
                           n_ret(n_int(-1)), NULL),
                INT));
    check_prog("for_early_return",
               n_main_prog(n_print(n_call1("findGt", n_int(4), INT)), for_ret_fn), "5");
}

/* ========================================================================= */
/*          6. FUNCTIONS, RECURSION, PARAMLISTS & EXTENSIONS                 */
/* ========================================================================= */

static void test_functions_and_extensions(void) {
    printf("\n=== 6. Functions, Recursion, Return Rules, ParamLists & Extensions ===\n");

    // Mutual recursion + forward call (even/odd)
    ASTNode *fn_even =
        n_fn("isEven", n_plist(n_param("n", INT)), BOOLEAN, true, NULL, false,
             n_if(n_bin(TOKEN_EQ, n_id("n", INT), n_int(0), BOOLEAN), n_bool(true),
                  n_call1("isOdd", n_bin(TOKEN_MINUS, n_id("n", INT), n_int(1), INT), BOOLEAN),
                  BOOLEAN));
    ASTNode *fn_odd =
        n_fn("isOdd", n_plist(n_param("n", INT)), BOOLEAN, true, NULL, false,
             n_if(n_bin(TOKEN_EQ, n_id("n", INT), n_int(0), BOOLEAN), n_bool(false),
                  n_call1("isEven", n_bin(TOKEN_MINUS, n_id("n", INT), n_int(1), INT), BOOLEAN),
                  BOOLEAN));
    fn_even->next = fn_odd;
    check_prog(
        "mutual_recursion_forward_call",
        n_main_prog(link_nodes(n_print(n_call1("isEven", n_int(6), BOOLEAN)), n_print(n_str(",")),
                               n_print(n_call1("isOdd", n_int(5), BOOLEAN)), NULL),
                    fn_even),
        "true,true");

    // Explicit Unit function discards return value but executes side effects
    ASTNode *fn_side = n_fn("side", n_plist(n_param("s", STRING)), INT, true, NULL, false,
                            n_block(link_nodes(n_print(n_id("s", STRING)), n_int(77), NULL), INT));
    ASTNode *fn_unit_ret = n_fn("unitRet", n_plist(NULL), UNIT, true, NULL, false,
                                n_block(n_ret(n_call1("side", n_str("S1;"), INT)), UNIT));
    ASTNode *fn_unit_imp =
        n_fn("unitImp", n_plist(NULL), UNIT, true, NULL, false, n_call1("side", n_str("S2;"), INT));
    ASTNode *fn_bare_ret =
        n_fn("bareRet", n_plist(NULL), UNIT, true, NULL, false,
             n_block(link_nodes(n_print(n_str("S3;")), n_ret(NULL), n_print(n_str("DEAD")), NULL),
                     UNIT));
    fn_side->next = fn_unit_ret;
    fn_unit_ret->next = fn_unit_imp;
    fn_unit_imp->next = fn_bare_ret;
    check_prog(
        "unit_return_discards_value_keeps_effects",
        n_main_prog(link_nodes(n_print(n_call0("unitRet", UNIT)), n_print(n_call0("unitImp", UNIT)),
                               n_print(n_call0("bareRet", UNIT)), NULL),
                    fn_side),
        "S1;()S2;()S3;()");

    // Inferred return type (return_type_declared = false) + Int->Double implicit return conversion
    ASTNode *fn_inferred = n_fn("inferred", n_plist(n_param("x", INT)), INT, false, NULL, false,
                                n_bin(TOKEN_MUL, n_id("x", INT), n_int(3), INT));
    ASTNode *fn_ret_dbl =
        n_fn("toDbl", n_plist(n_param("x", INT)), DOUBLE, true, NULL, false, n_id("x", INT));
    ASTNode *fn_param_dbl = n_fn("half", n_plist(n_param("x", DOUBLE)), DOUBLE, true, NULL, false,
                                 n_bin(TOKEN_DIV, n_id("x", DOUBLE), n_dbl(2.0), DOUBLE));
    fn_inferred->next = fn_ret_dbl;
    fn_ret_dbl->next = fn_param_dbl;
    check_prog(
        "inferred_return_and_int_to_double_conv",
        n_main_prog(
            link_nodes(n_print(n_call1("inferred", n_int(4), INT)), n_print(n_str(",")),
                       n_print(n_call1("toStr", n_call1("toDbl", n_int(7), DOUBLE), STRING)),
                       n_print(n_str(",")),
                       n_print(n_call1("toStr", n_call1("half", n_int(5), DOUBLE), STRING)), NULL),
            fn_inferred),
        "12,7.00,2.50");

    // 5.10 PARAMLISTS: parameterless function (expr & statement) + multiple param lists + empty
    // list
    ASTNode *fn_answer = n_fn("answer", NULL, INT, true, NULL, false, n_int(42));
    ASTNode *fn_ping_stmt = n_fn("pingStmt", NULL, UNIT, true, NULL, false, n_print(n_str("P!")));
    ASTNode *fn_add3 =
        n_fn("add3",
             link_nodes(n_plist(n_param("a", INT)), n_plist(n_param("b", INT)),
                        n_plist(n_param("c", INT)), NULL),
             INT, true, NULL, false,
             n_bin(TOKEN_PLUS, n_bin(TOKEN_PLUS, n_id("a", INT), n_id("b", INT), INT),
                   n_id("c", INT), INT));
    ASTNode *fn_offset =
        n_fn("offset", link_nodes(n_plist(NULL), n_plist(n_param("v", INT)), NULL), INT, true, NULL,
             false, n_bin(TOKEN_PLUS, n_id("v", INT), n_int(1), INT));
    fn_answer->next = fn_ping_stmt;
    fn_ping_stmt->next = fn_add3;
    fn_add3->next = fn_offset;

    ASTNode *add3_args =
        link_nodes(n_alist(n_id("answer", INT)), n_alist(n_int(8)), n_alist(n_int(1)), NULL);
    ASTNode *offset_args = link_nodes(n_alist(NULL), n_alist(n_call("add3", add3_args, INT)), NULL);
    check_prog("paramlists_and_parameterless_calls",
               n_main_prog(link_nodes(n_id("pingStmt", UNIT),
                                      n_print(n_call("offset", offset_args, INT)), NULL),
                           fn_answer),
               "P!52");

    // Nested calls & left-to-right arg eval order
    ASTNode *fn_log = n_fn("logv", n_plist(n_param("v", INT)), INT, true, NULL, false,
                           n_block(link_nodes(n_print(n_id("v", INT)), n_id("v", INT), NULL), INT));
    ASTNode *fn_comb =
        n_fn("comb", n_plist(link_nodes(n_param("a", INT), n_param("b", INT), NULL)), INT, true,
             NULL, false, n_bin(TOKEN_PLUS, n_id("a", INT), n_id("b", INT), INT));
    fn_log->next = fn_comb;
    check_prog(
        "nested_calls_and_ltr_eval",
        n_main_prog(
            link_nodes(
                n_val("r", UNKNOWN, INT,
                      n_call("comb",
                             n_alist(link_nodes(
                                 n_call1("logv", n_int(1), INT),
                                 n_call("comb",
                                        n_alist(link_nodes(n_call1("logv", n_int(2), INT),
                                                           n_call1("logv", n_int(3), INT), NULL)),
                                        INT),
                                 NULL)),
                             INT)),
                n_print(n_str("=")), n_print(n_id("r", INT)), NULL),
            fn_log),
        "123=6");

    // Argument aliasing edge case: arg0 is var x, arg1 mutates x via if-expr
    ASTNode *fn_sub2 =
        n_fn("sub2", n_plist(link_nodes(n_param("a", INT), n_param("b", INT), NULL)), INT, true,
             NULL, false, n_bin(TOKEN_MINUS, n_id("a", INT), n_id("b", INT), INT));
    check_prog(
        "eval_order_call_arg_mutated_by_next_arg",
        n_main_prog(
            link_nodes(n_var("x", UNKNOWN, INT, n_int(10)),
                       n_val("res", UNKNOWN, INT,
                             n_call("sub2",
                                    n_alist(link_nodes(
                                        n_id("x", INT),
                                        n_if(n_bool(true),
                                             n_block(link_nodes(n_assign("x", n_int(99), INT),
                                                                n_int(3), NULL),
                                                     INT),
                                             n_int(0), INT),
                                        NULL)),
                                    INT)),
                       n_print(n_id("res", INT)), NULL),
            fn_sub2),
        "7");

    // 5.9 EXTKW: extension methods (parameterless, empty parens, params, multi-list, chained, same
    // name different receiver)
    ASTNode *ext_inc = n_fn("inc", NULL, INT, true, n_param("self", INT), false,
                            n_bin(TOKEN_PLUS, n_id("self", INT), n_int(1), INT));
    ASTNode *ext_tag_int =
        n_fn("tag", n_plist(NULL), STRING, true, n_param("self", INT), false,
             n_bin(TOKEN_PLUS, n_str("I:"), n_member(n_id("self", INT), "toString", NULL, STRING),
                   STRING));
    ASTNode *ext_tag_str = n_fn("tag", n_plist(NULL), STRING, true, n_param("self", STRING), false,
                                n_bin(TOKEN_PLUS, n_str("S:"), n_id("self", STRING), STRING));
    ASTNode *ext_wrap =
        n_fn("wrap", link_nodes(n_plist(n_param("l", STRING)), n_plist(n_param("r", STRING)), NULL),
             STRING, true, n_param("self", STRING), false,
             n_bin(TOKEN_PLUS, n_bin(TOKEN_PLUS, n_id("l", STRING), n_id("self", STRING), STRING),
                   n_id("r", STRING), STRING));
    ASTNode *ext_fact =
        n_fn("fact", n_plist(NULL), INT, true, n_param("self", INT), false,
             n_if(n_bin(TOKEN_LTE, n_id("self", INT), n_int(1), BOOLEAN), n_int(1),
                  n_bin(TOKEN_MUL, n_id("self", INT),
                        n_member(n_bin(TOKEN_MINUS, n_id("self", INT), n_int(1), INT), "fact",
                                 n_alist(NULL), INT),
                        INT),
                  INT));
    ASTNode *ext_bool = n_fn("toBit", NULL, INT, true, n_param("self", BOOLEAN), false,
                             n_if(n_id("self", BOOLEAN), n_int(1), n_int(0), INT));
    ext_inc->next = ext_tag_int;
    ext_tag_int->next = ext_tag_str;
    ext_tag_str->next = ext_wrap;
    ext_wrap->next = ext_fact;
    ext_fact->next = ext_bool;

    ASTNode *chained =
        n_member(n_member(n_member(n_member(n_int(5), "inc", NULL, INT), "inc", NULL, INT), "tag",
                          n_alist(NULL), STRING),
                 "wrap", link_nodes(n_alist(n_str("[")), n_alist(n_str("]")), NULL), STRING);
    check_prog("extension_methods_chained_recursive_and_overloaded",
               n_main_prog(link_nodes(n_print(chained), n_print(n_str("|")),
                                      n_print(n_member(n_str("ok"), "tag", n_alist(NULL), STRING)),
                                      n_print(n_str("|")),
                                      n_print(n_member(n_int(5), "fact", n_alist(NULL), INT)),
                                      n_print(n_str("|")),
                                      n_print(n_member(n_bool(true), "toBit", NULL, INT)), NULL),
                           ext_inc),
               "[I:7]|S:ok|120|1");
}

/* ========================================================================= */
/*                       7. STRING INTERPOLATION                             */
/* ========================================================================= */

static void test_interpolated_strings(void) {
    printf("\n=== 7. Interpolated Strings ===\n");

    check_prog(
        "interpolated_empty_and_mixed_types",
        n_main_prog(
            link_nodes(n_val("name", UNKNOWN, STRING, n_str("IFJ")),
                       n_val("n", UNKNOWN, INT, n_int(26)),
                       n_val("d", UNKNOWN, DOUBLE, n_dbl(1.2345)),
                       n_val("b", UNKNOWN, BOOLEAN, n_bool(false)), n_print(n_interp(NULL)),
                       n_print(n_interp(link_nodes(
                           n_id("name", STRING), n_bin(TOKEN_PLUS, n_id("n", INT), n_int(1), INT),
                           n_str(" d="), n_id("d", DOUBLE), n_str(" b="), n_id("b", BOOLEAN),
                           n_str(" u="), n_unit(), NULL))),
                       NULL),
            NULL),
        "IFJ27 d=1.23 b=false u=()");
}

/* ========================================================================= */
/*                    8. BUILTINS & VALUE MEMBERS                            */
/* ========================================================================= */

static void test_builtins_and_members(void) {
    printf("\n=== 8. Built-in Functions & Value Members ===\n");

    // strLength, chr, ord, subStr valid + edge cases
    check_prog(
        "builtins_string_and_char",
        n_main_prog(
            link_nodes(
                n_print(n_call1("strLength", n_str(""), INT)), n_print(n_str(",")),
                n_print(n_call1("strLength", n_str("a\nb#\\"), INT)), n_print(n_str("|")),
                n_print(n_call1("chr", n_int(65), STRING)), n_print(n_str(",")),
                n_print(n_call(
                    "ord", n_alist(link_nodes(n_call1("chr", n_int(0), STRING), n_int(0), NULL)),
                    INT)),
                n_print(n_str(",")),
                n_print(n_call(
                    "ord", n_alist(link_nodes(n_call1("chr", n_int(127), STRING), n_int(0), NULL)),
                    INT)),
                n_print(n_str("|")),
                n_print(n_call("ord", n_alist(link_nodes(n_str("AZ"), n_int(0), NULL)), INT)),
                n_print(n_str(",")),
                n_print(n_call("ord", n_alist(link_nodes(n_str("AZ"), n_int(1), NULL)), INT)),
                n_print(n_str(",")),
                n_print(n_call("ord", n_alist(link_nodes(n_str("AZ"), n_int(2), NULL)), INT)),
                n_print(n_str(",")),
                n_print(n_call(
                    "ord", n_alist(link_nodes(n_str("AZ"), n_un(TOKEN_MINUS, n_int(1), INT), NULL)),
                    INT)),
                n_print(n_str(",")),
                n_print(n_call("ord", n_alist(link_nodes(n_str(""), n_int(0), NULL)), INT)),
                n_print(n_str("|")),
                n_print(n_call("subStr",
                               n_alist(link_nodes(n_str("abcd"), n_int(1), n_int(3), NULL)),
                               STRING)),
                n_print(n_str(",")),
                n_print(n_call("subStr",
                               n_alist(link_nodes(n_str("abcd"), n_int(0), n_int(4), NULL)),
                               STRING)),
                n_print(n_str(",")),
                n_print(n_call("subStr",
                               n_alist(link_nodes(n_str("abcd"), n_int(2), n_int(2), NULL)),
                               STRING)),
                NULL),
            NULL),
        "0,5|A,0,127|65,90,-1,-1,-1|bc,abcd,");

    // subStr runtime error 40 on all 5 out-of-range conditions
    check_prog_exit(
        "subStr_neg_start_exit_40",
        n_main_prog(n_call("subStr",
                           n_alist(link_nodes(n_str("abc"), n_un(TOKEN_MINUS, n_int(1), INT),
                                              n_int(2), NULL)),
                           STRING),
                    NULL),
        40);
    check_prog_exit("subStr_neg_end_exit_40",
                    n_main_prog(n_call("subStr",
                                       n_alist(link_nodes(n_str("abc"), n_int(0),
                                                          n_un(TOKEN_MINUS, n_int(1), INT), NULL)),
                                       STRING),
                                NULL),
                    40);
    check_prog_exit(
        "subStr_start_gt_end_exit_40",
        n_main_prog(
            n_call("subStr", n_alist(link_nodes(n_str("abc"), n_int(2), n_int(1), NULL)), STRING),
            NULL),
        40);
    check_prog_exit(
        "subStr_start_eq_len_exit_40",
        n_main_prog(
            n_call("subStr", n_alist(link_nodes(n_str("abc"), n_int(3), n_int(3), NULL)), STRING),
            NULL),
        40);
    check_prog_exit(
        "subStr_empty_0_0_exit_40",
        n_main_prog(
            n_call("subStr", n_alist(link_nodes(n_str(""), n_int(0), n_int(0), NULL)), STRING),
            NULL),
        40);
    check_prog_exit(
        "subStr_end_gt_len_exit_40",
        n_main_prog(
            n_call("subStr", n_alist(link_nodes(n_str("abc"), n_int(0), n_int(4), NULL)), STRING),
            NULL),
        40);

    // chr out of range -> interpreter runtime error 58
    check_prog_exit("chr_neg_exit_58",
                    n_main_prog(n_call1("chr", n_un(TOKEN_MINUS, n_int(1), INT), STRING), NULL),
                    58);
    check_prog_exit("chr_128_exit_58", n_main_prog(n_call1("chr", n_int(128), STRING), NULL), 58);

    // toInt, toStr, and VALMEM (.toString, .toInt, .floor, .length)
    check_prog(
        "builtins_toInt_and_valmem",
        n_main_prog(
            link_nodes(
                n_print(n_call1("toInt", n_dbl(3.9), INT)), n_print(n_str(",")),
                n_print(n_call1("toInt", n_un(TOKEN_MINUS, n_dbl(3.9), DOUBLE), INT)),
                n_print(n_str(",")), n_print(n_call1("toInt", n_int(7), INT)), n_print(n_str("|")),
                n_print(n_member(n_dbl(3.7), "floor", NULL, DOUBLE)), n_print(n_str(",")),
                n_print(n_call1("toStr", n_member(n_dbl(3.0), "floor", NULL, DOUBLE), STRING)),
                n_print(n_str(",")),
                n_print(n_call1(
                    "toStr", n_member(n_un(TOKEN_MINUS, n_dbl(3.7), DOUBLE), "floor", NULL, DOUBLE),
                    STRING)),
                n_print(n_str(",")),
                n_print(n_call1(
                    "toStr", n_member(n_un(TOKEN_MINUS, n_dbl(3.0), DOUBLE), "floor", NULL, DOUBLE),
                    STRING)),
                n_print(n_str(",")),
                n_print(n_call1(
                    "toStr", n_member(n_un(TOKEN_MINUS, n_dbl(0.5), DOUBLE), "floor", NULL, DOUBLE),
                    STRING)),
                n_print(n_str("|")),
                n_print(
                    n_member(n_member(n_un(TOKEN_MINUS, n_dbl(3.7), DOUBLE), "floor", NULL, DOUBLE),
                             "toInt", NULL, INT)),
                n_print(n_str("|")), n_print(n_member(n_str("hello"), "length", NULL, INT)),
                n_print(n_str("|")), n_print(n_member(n_int(99), "toString", NULL, STRING)),
                n_print(n_str(",")), n_print(n_member(n_bool(true), "toString", NULL, STRING)),
                n_print(n_str(",")), n_print(n_member(n_unit(), "toString", NULL, STRING)), NULL),
            NULL),
        "3,-3,7|0x1.8p+1,3.00,-4.00,-3.00,-1.00|-4|5|99,true,()");

    // User function named floor() must NOT collide with member .floor
    ASTNode *user_floor = n_fn("floor", n_plist(n_param("x", INT)), INT, true, NULL, false,
                               n_bin(TOKEN_PLUS, n_id("x", INT), n_int(100), INT));
    check_prog("user_fn_floor_not_hijacked_by_builtin",
               n_main_prog(n_print(n_call1("floor", n_int(5), INT)), user_floor), "105");

    // readLine, readInt, readDouble, readBoolean with valid stdin
    check_prog_io(
        "read_builtins_valid_stdin",
        n_main_prog(
            link_nodes(n_val("s", UNKNOWN, STRING, n_call0("readLine", STRING)),
                       n_val("i", UNKNOWN, INT, n_call0("readInt", INT)),
                       n_val("d", UNKNOWN, DOUBLE, n_call0("readDouble", DOUBLE)),
                       n_val("b", UNKNOWN, BOOLEAN, n_call0("readBoolean", BOOLEAN)),
                       n_print(n_id("s", STRING)), n_print(n_id("i", INT)), n_print(n_str("|")),
                       n_print(n_call1("toStr", n_id("d", DOUBLE), STRING)), n_print(n_str("|")),
                       n_print(n_id("b", BOOLEAN)), NULL),
            NULL),
        "abc\n42\n3.5\ntrue\n", 0, "abc\n42|3.50|true");

    // readInt / readDouble on invalid input & EOF: spec 4 says return 0 / 0.0
    check_prog_io(
        "readInt_invalid_returns_0_per_spec",
        n_main_prog(link_nodes(n_val("i", UNKNOWN, INT, n_call0("readInt", INT)),
                               n_print(n_bin(TOKEN_PLUS, n_id("i", INT), n_int(1), INT)), NULL),
                    NULL),
        "not_a_number\n", 0, "1");

    check_prog_io(
        "readDouble_eof_returns_0_per_spec",
        n_main_prog(link_nodes(n_val("d", UNKNOWN, DOUBLE, n_call0("readDouble", DOUBLE)),
                               n_print(n_call1("toStr", n_id("d", DOUBLE), STRING)), NULL),
                    NULL),
        "", 0, "0.00");
}

/* ========================================================================= */
/*                9. PARSER -> CODEGEN INTEGRATION SPOT CHECK                */
/* ========================================================================= */

static void annotate_sample_ast(ASTNode *node) {
    if (node == NULL) {
        return;
    }
    if (node->type == AST_PROGRAM) {
        for (ASTNode *d = node->data.program.declarations; d != NULL; d = d->next) {
            annotate_sample_ast(d);
        }
    } else if (node->type == AST_FUNCTION_DEF) {
        node->value_type = node->data.function_def.return_type;
        annotate_sample_ast(node->data.function_def.body);
    } else if (node->type == AST_BLOCK) {
        for (ASTNode *s = node->data.block.statements; s != NULL; s = s->next) {
            annotate_sample_ast(s);
        }
        node->value_type = UNIT;
    } else if (node->type == AST_VAR_DEF) {
        annotate_sample_ast(node->data.var_def.expression);
        node->value_type = node->data.var_def.expression->value_type;
    } else if (node->type == AST_IF_STATEMENT) {
        annotate_sample_ast(node->data.if_statement.condition);
        annotate_sample_ast(node->data.if_statement.then_block);
        annotate_sample_ast(node->data.if_statement.else_block);
        node->value_type = INT;
    } else if (node->type == AST_BINARY_OP) {
        annotate_sample_ast(node->data.binary_op.left);
        annotate_sample_ast(node->data.binary_op.right);
        node->value_type = BOOLEAN;
    } else if (node->type == AST_FUNC_CALL) {
        for (ASTNode *l = node->data.func_call.arg_lists; l != NULL; l = l->next) {
            for (ASTNode *a = l->data.arg_list.arguments; a != NULL; a = a->next) {
                annotate_sample_ast(a);
            }
        }
        node->value_type = (strcmp(node->data.func_call.name, "print") == 0) ? UNIT : INT;
    } else if (node->type == AST_LITERAL_INT || node->type == AST_IDENTIFIER) {
        node->value_type = INT;
    }
}

static void test_parser_codegen_integration(void) {
    printf("\n=== 9. Parser -> Codegen Integration Spot Check ===\n");
    const char *name = "sample_scala_parse_annotate_codegen_ic26int";

    int pipe_code[2];
    if (pipe(pipe_code) != 0) {
        record_fail(name, "pipe failed");
        return;
    }

    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        close(pipe_code[0]);
        int fd = open("tests/sample.scala", O_RDONLY);
        if (fd < 0) {
            _exit(2);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);

        ASTNode *prog = parse_program();
        annotate_sample_ast(prog);

        FILE *out = fdopen(pipe_code[1], "w");
        ScopeStack stack;
        scope_init(&stack);
        symtable_init_builtins(&stack);
        generate_code(prog, out, NULL, &stack);
        fflush(out);
        fclose(out);
        scope_destroy(&stack);
        free_ast(prog);
        _exit(0);
    }

    close(pipe_code[1]);
    char *code = read_all_fd(pipe_code[0], NULL);
    close(pipe_code[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0 || code == NULL) {
        record_fail(name, "parser/codegen child failed");
        free(code);
        return;
    }

    int actual_exit = -1;
    char *actual_out = NULL;
    char *actual_err = NULL;
    if (run_interpreter_on_code(code, NULL, &actual_exit, &actual_out, &actual_err) &&
        actual_exit == 0 && actual_out != NULL && strcmp(actual_out, "10") == 0) {
        record_pass(name);
    } else {
        char msg[1024];
        snprintf(msg, sizeof(msg), "exit=%d out=[%s] err=[%s]", actual_exit,
                 actual_out ? actual_out : "", actual_err ? actual_err : "");
        record_fail(name, msg);
    }

    free(actual_out);
    free(actual_err);
    free(code);
}

int main(int argc, char **argv) {
    if (argc > 1 && argv[1] != NULL && argv[1][0] != '\0') {
        g_interp_path = argv[1];
    } else if (getenv("IC26INT") != NULL && getenv("IC26INT")[0] != '\0') {
        g_interp_path = getenv("IC26INT");
    }

    printf("=== CODEGEN UNIT TESTS (interpreter: %s) ===\n", g_interp_path);

    test_program_structure_and_errors();
    test_literals_and_strings();
    test_expressions_and_operators();
    test_variables_and_scopes();
    test_control_flow();
    test_functions_and_extensions();
    test_interpolated_strings();
    test_builtins_and_members();
    test_parser_codegen_integration();

    printf("\n=== SUMMARY: %d/%d tests passed (%d failed) ===\n", tests_passed, tests_run,
           tests_failed);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
