/**
 * @file test_semantic.c
 * @brief Unit tests for the semantic analyzer (semantic.c / semantic.h) according to the IFJ26
 * spec, explicitly exercising all semantic helper and AST analysis functions.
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
#include "../src/parser.h"
#include "../src/semantic.h"
#include "../src/symtable.h"
#include "../src/token.h"

#define TEST_FAIL_EXIT 101
#define VALGRIND_ERROR_EXIT 42

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;
static bool valgrind_error_seen = false;

static ASTNode *g_cleanup_ast = NULL;
static ScopeStack g_cleanup_scopes = {0};

static void test_semantic_cleanup(void) {
    scope_destroy(&g_cleanup_scopes);
    free_ast(g_cleanup_ast);
    g_cleanup_ast = NULL;
}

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

#define ASSERT_DIRECT(cond, name, msg) \
    do {                               \
        if (cond) {                    \
            record_pass(name);         \
        } else {                       \
            record_fail(name, msg);    \
        }                              \
    } while (0)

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
/*                           FORK & STDIN HARNESS                            */
/* ========================================================================= */

typedef void (*ChildFn)(void);
typedef void (*ProgramCheckFn)(ASTNode *program, ASTNode *entry, ScopeStack *scopes);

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

static void run_child_ok(const char *name, ChildFn fn) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        atexit(test_semantic_cleanup);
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

static void run_child_error(const char *name, ChildFn fn, int expected_error) {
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
        atexit(test_semantic_cleanup);
        fn();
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

static void run_program_ok(const char *name, const char *source, ProgramCheckFn check_fn) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        record_fail(name, "fork failed");
        return;
    }
    if (pid == 0) {
        atexit(test_semantic_cleanup);
        if (!setup_stdin_from_string(source)) {
            exit(TEST_FAIL_EXIT);
        }
        g_cleanup_ast = parse_program();
        ASTNode *entry = semantic_analyze_program(g_cleanup_ast, &g_cleanup_scopes);
        CHILD_ASSERT(entry != NULL, "semantic_analyze_program returned NULL");
        if (check_fn != NULL) {
            check_fn(g_cleanup_ast, entry, &g_cleanup_scopes);
        }
        scope_destroy(&g_cleanup_scopes);
        free_ast(g_cleanup_ast);
        g_cleanup_ast = NULL;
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

static void run_program_error(const char *name, const char *source, int expected_error) {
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
        atexit(test_semantic_cleanup);
        if (!setup_stdin_from_string(source)) {
            exit(TEST_FAIL_EXIT);
        }
        g_cleanup_ast = parse_program();
        ScopeStack scopes = {0};
        (void)semantic_analyze_program(g_cleanup_ast, &scopes);
        scope_destroy(&scopes);
        free_ast(g_cleanup_ast);
        g_cleanup_ast = NULL;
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
/*                 1. PURE TYPE & COMPATIBILITY HELPERS                      */
/* ========================================================================= */

static void test_helper_is_numeric_compatibility_common_type(void) {
    printf("\n=== 1. Semantic Helper Functions: Type Predicates & Compatibility ===\n");

    // semantic_is_numeric
    bool num_ok = semantic_is_numeric(INT) && semantic_is_numeric(DOUBLE) &&
                  !semantic_is_numeric(STRING) && !semantic_is_numeric(BOOLEAN) &&
                  !semantic_is_numeric(UNIT) && !semantic_is_numeric(ANY) &&
                  !semantic_is_numeric(UNKNOWN);
    ASSERT_DIRECT(num_ok, "helper_semantic_is_numeric", "semantic_is_numeric returned wrong value");

    // semantic_compatibility
    bool compat_ok = semantic_compatibility(INT, INT) == TYPE_COMPATIBLE &&
                     semantic_compatibility(DOUBLE, DOUBLE) == TYPE_COMPATIBLE &&
                     semantic_compatibility(STRING, STRING) == TYPE_COMPATIBLE &&
                     semantic_compatibility(BOOLEAN, BOOLEAN) == TYPE_COMPATIBLE &&
                     semantic_compatibility(UNIT, UNIT) == TYPE_COMPATIBLE &&
                     semantic_compatibility(DOUBLE, INT) == TYPE_REQUIRES_INT_TO_DOUBLE &&
                     semantic_compatibility(INT, DOUBLE) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(INT, STRING) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(STRING, BOOLEAN) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(ANY, INT) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(INT, ANY) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(UNKNOWN, INT) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(INT, UNKNOWN) == TYPE_INCOMPATIBLE &&
                     semantic_compatibility(UNKNOWN, UNKNOWN) == TYPE_INCOMPATIBLE;
    ASSERT_DIRECT(compat_ok, "helper_semantic_compatibility",
                  "semantic_compatibility failed on type pair");

    // semantic_common_type
    DataType res = UNKNOWN;
    bool common_ok = true;

    common_ok &= semantic_common_type(INT, INT, &res) && res == INT;
    common_ok &= semantic_common_type(DOUBLE, DOUBLE, &res) && res == DOUBLE;
    common_ok &= semantic_common_type(STRING, STRING, &res) && res == STRING;
    common_ok &= semantic_common_type(BOOLEAN, BOOLEAN, &res) && res == BOOLEAN;
    common_ok &= semantic_common_type(UNIT, UNIT, &res) && res == UNIT;
    common_ok &= semantic_common_type(INT, DOUBLE, &res) && res == DOUBLE;
    common_ok &= semantic_common_type(DOUBLE, INT, &res) && res == DOUBLE;

    res = INT;
    common_ok &= !semantic_common_type(INT, STRING, &res) && res == UNKNOWN;
    res = INT;
    common_ok &= !semantic_common_type(BOOLEAN, UNIT, &res) && res == UNKNOWN;
    res = INT;
    common_ok &= !semantic_common_type(ANY, ANY, &res) && res == UNKNOWN;
    res = INT;
    common_ok &= !semantic_common_type(UNKNOWN, INT, &res) && res == UNKNOWN;
    common_ok &= !semantic_common_type(INT, INT, NULL);
    ASSERT_DIRECT(common_ok, "helper_semantic_common_type",
                  "semantic_common_type failed on one or more cases");
}

/* ========================================================================= */
/*           2. SYMBOL LOOKUP, MUTABILITY & OPERATOR TYPE HELPERS            */
/* ========================================================================= */

static void child_require_symbol_valid(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    CHILD_ASSERT(symtable_add_var(&scopes, "g", INT, false) == SYM_OK, "add g");
    CHILD_ASSERT(scope_push(&scopes), "push local");
    CHILD_ASSERT(symtable_add_var(&scopes, "g", STRING, true) == SYM_OK, "shadow g");
    CHILD_ASSERT(symtable_add_var(&scopes, "local", DOUBLE, false) == SYM_OK, "add local");

    SymbolData *sym_g = semantic_require_symbol(&scopes, "g");
    CHILD_ASSERT(sym_g != NULL && sym_g->data_type == STRING, "shadowed g is STRING");

    SymbolData *sym_l = semantic_require_symbol(&scopes, "local");
    CHILD_ASSERT(sym_l != NULL && sym_l->data_type == DOUBLE, "local is DOUBLE");

    CHILD_ASSERT(scope_pop(&scopes), "pop local");
    sym_g = semantic_require_symbol(&scopes, "g");
    CHILD_ASSERT(sym_g != NULL && sym_g->data_type == INT, "outer g is INT");

    scope_destroy(&scopes);
}

static void child_require_symbol_missing(void) {
    scope_init(&g_cleanup_scopes);
    (void)semantic_require_symbol(&g_cleanup_scopes, "missing");
}

static void child_require_symbol_null_scopes(void) {
    (void)semantic_require_symbol(NULL, "x");
}

static void child_require_symbol_null_name(void) {
    scope_init(&g_cleanup_scopes);
    (void)semantic_require_symbol(&g_cleanup_scopes, NULL);
}

static void child_check_new_local_name_valid_and_shadowing(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    CHILD_ASSERT(symtable_add_var(&scopes, "x", INT, false) == SYM_OK, "add x");

    semantic_check_new_local_name(&scopes, "y");  // fresh in global scope
    CHILD_ASSERT(scope_push(&scopes), "push local");
    semantic_check_new_local_name(&scopes, "x");  // shadowing outer x is allowed
    CHILD_ASSERT(symtable_add_var(&scopes, "x", DOUBLE, true) == SYM_OK, "shadow x");

    scope_destroy(&scopes);
}

static void child_check_new_local_name_duplicate(void) {
    scope_init(&g_cleanup_scopes);
    symtable_add_var(&g_cleanup_scopes, "x", INT, false);
    semantic_check_new_local_name(&g_cleanup_scopes, "x");
}

static void child_check_new_local_name_null(void) {
    semantic_check_new_local_name(NULL, "x");
}

static void child_require_assignment_target_valid(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    CHILD_ASSERT(symtable_add_var(&scopes, "mut", INT, true) == SYM_OK, "add mut");
    CHILD_ASSERT(symtable_add_var(&scopes, "imm", INT, false) == SYM_OK, "add imm");

    SymbolData *t1 = semantic_require_assignment_target(&scopes, "mut");
    CHILD_ASSERT(t1 != NULL && t1->details.variable.is_mutable, "outer mut found");

    // Inner mutable shadows outer immutable
    CHILD_ASSERT(scope_push(&scopes), "push local");
    CHILD_ASSERT(symtable_add_var(&scopes, "imm", DOUBLE, true) == SYM_OK, "shadow imm with mut");
    SymbolData *t2 = semantic_require_assignment_target(&scopes, "imm");
    CHILD_ASSERT(t2 != NULL && t2->data_type == DOUBLE && t2->details.variable.is_mutable,
                 "shadowed mutable found");

    scope_destroy(&scopes);
}

static void child_require_assignment_target_immutable(void) {
    scope_init(&g_cleanup_scopes);
    symtable_add_var(&g_cleanup_scopes, "imm", INT, false);
    (void)semantic_require_assignment_target(&g_cleanup_scopes, "imm");
}

static void child_require_assignment_target_function(void) {
    scope_init(&g_cleanup_scopes);
    symtable_add_func(&g_cleanup_scopes, "fn", INT, NULL, NULL, 0, true);
    (void)semantic_require_assignment_target(&g_cleanup_scopes, "fn");
}

static void child_require_assignment_target_undefined(void) {
    scope_init(&g_cleanup_scopes);
    (void)semantic_require_assignment_target(&g_cleanup_scopes, "nope");
}

static void child_check_assignment_type_valid(void) {
    CHILD_ASSERT(semantic_check_assignment_type(INT, INT) == TYPE_COMPATIBLE, "INT=INT");
    CHILD_ASSERT(semantic_check_assignment_type(DOUBLE, INT) == TYPE_REQUIRES_INT_TO_DOUBLE,
                 "DOUBLE=INT");
    CHILD_ASSERT(semantic_check_assignment_type(STRING, STRING) == TYPE_COMPATIBLE, "STR=STR");
    CHILD_ASSERT(semantic_check_assignment_type(BOOLEAN, BOOLEAN) == TYPE_COMPATIBLE, "BOOL=BOOL");
    CHILD_ASSERT(semantic_check_assignment_type(UNIT, UNIT) == TYPE_COMPATIBLE, "UNIT=UNIT");
}

static void child_check_assignment_type_invalid(void) {
    (void)semantic_check_assignment_type(INT, DOUBLE);
}

static void child_binary_result_type_valid(void) {
    // Arithmetic
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_PLUS, INT, INT) == INT, "INT+INT");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_MINUS, INT, DOUBLE) == DOUBLE, "INT-DOUBLE");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_MUL, DOUBLE, INT) == DOUBLE, "DOUBLE*INT");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_DIV, DOUBLE, DOUBLE) == DOUBLE, "DOUBLE/DOUBLE");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_PLUS, STRING, STRING) == STRING, "STR+STR");

    // Relational
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_LT, INT, INT) == BOOLEAN, "INT<INT");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_LTE, INT, DOUBLE) == BOOLEAN, "INT<=DOUBLE");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_GT, DOUBLE, INT) == BOOLEAN, "DOUBLE>INT");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_GTE, STRING, STRING) == BOOLEAN, "STR>=STR");

    // Equality
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_EQ, INT, DOUBLE) == BOOLEAN, "INT==DOUBLE");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_NEQ, STRING, STRING) == BOOLEAN, "STR!=STR");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_EQ, BOOLEAN, BOOLEAN) == BOOLEAN, "BOOL==BOOL");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_NEQ, UNIT, UNIT) == BOOLEAN, "UNIT!=UNIT");

    // Logical
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_AND, BOOLEAN, BOOLEAN) == BOOLEAN, "BOOL&&BOOL");
    CHILD_ASSERT(semantic_binary_result_type(TOKEN_OR, BOOLEAN, BOOLEAN) == BOOLEAN, "BOOL||BOOL");
}

static void child_bin_err_str_minus(void) {
    (void)semantic_binary_result_type(TOKEN_MINUS, STRING, STRING);
}
static void child_bin_err_str_plus_int(void) {
    (void)semantic_binary_result_type(TOKEN_PLUS, STRING, INT);
}
static void child_bin_err_rel_bool(void) {
    (void)semantic_binary_result_type(TOKEN_LT, BOOLEAN, BOOLEAN);
}
static void child_bin_err_eq_int_str(void) {
    (void)semantic_binary_result_type(TOKEN_EQ, INT, STRING);
}
static void child_bin_err_and_int(void) {
    (void)semantic_binary_result_type(TOKEN_AND, INT, BOOLEAN);
}
static void child_bin_err_invalid_op(void) {
    (void)semantic_binary_result_type(TOKEN_ASSIGN, INT, INT);
}

static void child_unary_result_type_valid(void) {
    CHILD_ASSERT(semantic_unary_result_type(TOKEN_PLUS, INT) == INT, "+INT");
    CHILD_ASSERT(semantic_unary_result_type(TOKEN_MINUS, INT) == INT, "-INT");
    CHILD_ASSERT(semantic_unary_result_type(TOKEN_PLUS, DOUBLE) == DOUBLE, "+DOUBLE");
    CHILD_ASSERT(semantic_unary_result_type(TOKEN_MINUS, DOUBLE) == DOUBLE, "-DOUBLE");
    CHILD_ASSERT(semantic_unary_result_type(TOKEN_NOT, BOOLEAN) == BOOLEAN, "!BOOLEAN");
}

static void child_un_err_minus_str(void) {
    (void)semantic_unary_result_type(TOKEN_MINUS, STRING);
}
static void child_un_err_not_int(void) {
    (void)semantic_unary_result_type(TOKEN_NOT, INT);
}
static void child_un_err_invalid_op(void) {
    (void)semantic_unary_result_type(TOKEN_MUL, INT);
}

static void test_helper_symbols_and_operators(void) {
    printf("\n=== 2. Semantic Helper Functions: Symbols, Mutability & Operators ===\n");

    run_child_ok("helper_semantic_require_symbol_valid", child_require_symbol_valid);
    run_child_error("helper_semantic_require_symbol_missing", child_require_symbol_missing,
                    ERR_UNDEFINED);
    run_child_error("helper_semantic_require_symbol_null_scopes", child_require_symbol_null_scopes,
                    ERR_INTERNAL);
    run_child_error("helper_semantic_require_symbol_null_name", child_require_symbol_null_name,
                    ERR_INTERNAL);

    run_child_ok("helper_semantic_check_new_local_name_valid",
                 child_check_new_local_name_valid_and_shadowing);
    run_child_error("helper_semantic_check_new_local_name_duplicate",
                    child_check_new_local_name_duplicate, ERR_REDEFINITION);
    run_child_error("helper_semantic_check_new_local_name_null", child_check_new_local_name_null,
                    ERR_INTERNAL);

    run_child_ok("helper_semantic_require_assignment_target_valid",
                 child_require_assignment_target_valid);
    run_child_error("helper_semantic_require_assignment_target_immutable",
                    child_require_assignment_target_immutable, ERR_IMMUTABLE);
    run_child_error("helper_semantic_require_assignment_target_function",
                    child_require_assignment_target_function, ERR_IMMUTABLE);
    run_child_error("helper_semantic_require_assignment_target_undefined",
                    child_require_assignment_target_undefined, ERR_UNDEFINED);

    run_child_ok("helper_semantic_check_assignment_type_valid", child_check_assignment_type_valid);
    run_child_error("helper_semantic_check_assignment_type_invalid",
                    child_check_assignment_type_invalid, ERR_TYPE);

    run_child_ok("helper_semantic_binary_result_type_valid", child_binary_result_type_valid);
    run_child_error("helper_semantic_binary_err_str_minus", child_bin_err_str_minus, ERR_TYPE);
    run_child_error("helper_semantic_binary_err_str_plus_int", child_bin_err_str_plus_int,
                    ERR_TYPE);
    run_child_error("helper_semantic_binary_err_rel_bool", child_bin_err_rel_bool, ERR_TYPE);
    run_child_error("helper_semantic_binary_err_eq_int_str", child_bin_err_eq_int_str, ERR_TYPE);
    run_child_error("helper_semantic_binary_err_and_int", child_bin_err_and_int, ERR_TYPE);
    run_child_error("helper_semantic_binary_err_invalid_op", child_bin_err_invalid_op,
                    ERR_INTERNAL);

    run_child_ok("helper_semantic_unary_result_type_valid", child_unary_result_type_valid);
    run_child_error("helper_semantic_unary_err_minus_str", child_un_err_minus_str, ERR_TYPE);
    run_child_error("helper_semantic_unary_err_not_int", child_un_err_not_int, ERR_TYPE);
    run_child_error("helper_semantic_unary_err_invalid_op", child_un_err_invalid_op, ERR_INTERNAL);
}

/* ========================================================================= */
/*              3. DIRECT AST-LEVEL SEMANTIC ANALYSIS FUNCTIONS              */
/* ========================================================================= */

static void child_analyze_expr_var_assign_block_stmt_body(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    CHILD_ASSERT(symtable_init_builtins(&scopes), "init builtins");
    SemanticContext ctx = {.scopes = &scopes};

    // semantic_analyze_expression on binary op + annotation check
    ASTNode *expr = create_binary_op_node(TOKEN_PLUS, create_int_literal_node(2),
                                          create_double_literal_node(1.5));
    CHILD_ASSERT(semantic_analyze_expression(expr, &ctx) == DOUBLE, "2 + 1.5 == DOUBLE");
    CHILD_ASSERT(expr->value_type == DOUBLE, "value_type annotated as DOUBLE");
    free_ast(expr);

    // semantic_analyze_var_definition with inferred type and explicit Double from Int
    ASTNode *def_inferred = create_var_def_node("a", true, UNKNOWN, create_int_literal_node(10));
    CHILD_ASSERT(semantic_analyze_var_definition(def_inferred, &ctx) == TYPE_COMPATIBLE,
                 "inferred var def compatible");
    CHILD_ASSERT(def_inferred->value_type == INT, "inferred var annotated as INT");

    ASTNode *def_promoted = create_var_def_node("d", true, DOUBLE, create_int_literal_node(5));
    CHILD_ASSERT(semantic_analyze_var_definition(def_promoted, &ctx) == TYPE_REQUIRES_INT_TO_DOUBLE,
                 "var d: Double = 5 requires Int->Double");
    CHILD_ASSERT(def_promoted->value_type == DOUBLE, "promoted var annotated as DOUBLE");

    // semantic_analyze_assignment
    ASTNode *assign_promote = create_var_assign_node("d", create_identifier_node("a"));
    CHILD_ASSERT(semantic_analyze_assignment(assign_promote, &ctx) == TYPE_REQUIRES_INT_TO_DOUBLE,
                 "d = a requires Int->Double");

    // semantic_analyze_block (creates inner scope that does not leak 'inner')
    ASTNode *inner_def =
        create_var_def_node("inner", false, UNKNOWN, create_string_literal_node("hi"));
    ASTNode *inner_id = create_identifier_node("inner");
    inner_def->next = inner_id;
    ASTNode *blk = create_block_node(inner_def);
    CHILD_ASSERT(semantic_analyze_block(blk, &ctx, true) == STRING, "block evaluates to STRING");
    CHILD_ASSERT(symtable_find_symbol(&scopes, "inner") == NULL, "inner scope popped after block");

    // semantic_analyze_statement on var_def returns UNIT
    ASTNode *stmt_def = create_var_def_node("b", false, UNKNOWN, create_boolean_literal_node(true));
    CHILD_ASSERT(semantic_analyze_statement(stmt_def, &ctx, false) == UNIT,
                 "var_def statement type is UNIT");

    // semantic_analyze_body on non-block statement creates and pops scope
    ASTNode *body_stmt = create_var_def_node("temp", false, UNKNOWN, create_int_literal_node(1));
    CHILD_ASSERT(semantic_analyze_body(body_stmt, &ctx, false) == UNIT, "body_stmt is UNIT");
    CHILD_ASSERT(symtable_find_symbol(&scopes, "temp") == NULL, "temp scope popped after body");

    free_ast(def_inferred);
    free_ast(def_promoted);
    free_ast(assign_promote);
    free_ast(blk);
    free_ast(stmt_def);
    free_ast(body_stmt);
    scope_destroy(&scopes);
}

static void child_analyze_if_while_for_direct(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    SemanticContext ctx = {.scopes = &scopes};

    // semantic_analyze_if with value_required=true (Int vs Double -> Double)
    ASTNode *if_expr = create_if_node(create_boolean_literal_node(true), create_int_literal_node(1),
                                      create_double_literal_node(2.5));
    CHILD_ASSERT(semantic_analyze_if(if_expr, &ctx, true) == DOUBLE, "if-expr merges to DOUBLE");

    // semantic_analyze_if with value_required=false (no else allowed, returns UNIT)
    ASTNode *if_stmt =
        create_if_node(create_boolean_literal_node(false), create_int_literal_node(1), NULL);
    CHILD_ASSERT(semantic_analyze_if(if_stmt, &ctx, false) == UNIT, "if-stmt returns UNIT");

    // semantic_analyze_while
    ASTNode *w = create_while_node(create_boolean_literal_node(false), create_unit_literal_node());
    semantic_analyze_while(w, &ctx);

    // semantic_analyze_for
    ASTNode *guard =
        create_binary_op_node(TOKEN_LT, create_identifier_node("i"), create_int_literal_node(5));
    ASTNode *f =
        create_for_loop_node("i", create_int_literal_node(0), create_int_literal_node(10), true,
                             create_int_literal_node(2), guard, create_identifier_node("i"));
    semantic_analyze_for(f, &ctx);
    CHILD_ASSERT(symtable_find_symbol(&scopes, "i") == NULL, "for iterator scope popped");

    free_ast(if_expr);
    free_ast(if_stmt);
    free_ast(w);
    free_ast(f);
    scope_destroy(&scopes);
}

static void child_analyze_if_value_missing_else_err(void) {
    scope_init(&g_cleanup_scopes);
    SemanticContext ctx = {.scopes = &g_cleanup_scopes};
    g_cleanup_ast =
        create_if_node(create_boolean_literal_node(true), create_int_literal_node(1), NULL);
    (void)semantic_analyze_if(g_cleanup_ast, &ctx, true);
}

static void child_register_and_analyze_functions_and_return_direct(void) {
    ScopeStack scopes = {0};
    CHILD_ASSERT(scope_init(&scopes), "scope_init");
    CHILD_ASSERT(symtable_init_builtins(&scopes), "init builtins");

    ASTNode *p1 = create_param_list_node(create_parameter_node("x", INT));
    ASTNode *fn1 = create_function_def_node(
        "inc", p1, UNKNOWN,
        create_binary_op_node(TOKEN_PLUS, create_identifier_node("x"), create_int_literal_node(1)),
        false, NULL, false);

    ASTNode *fn2 = create_function_def_node(
        "retFn", create_param_list_node(NULL), DOUBLE,
        create_block_node(create_return_node(create_int_literal_node(7))), true, NULL, false);

    ASTNode *prog = create_program_node(fn1);
    // Test semantic_register_function individually on fn2
    semantic_register_function(fn2, &scopes);
    SymbolData *sym2 = symtable_find_symbol(&scopes, "retFn");
    CHILD_ASSERT(sym2 != NULL && sym2->symbol_type == FUNCTION &&
                     sym2->details.function.return_type == DOUBLE,
                 "semantic_register_function registered retFn");

    // Test semantic_register_functions on prog (containing fn1)
    semantic_register_functions(prog, &scopes);
    SymbolData *sym1 = symtable_find_symbol(&scopes, "inc");
    CHILD_ASSERT(sym1 != NULL && sym1->symbol_type == FUNCTION,
                 "semantic_register_functions registered inc");

    // Chain fn2 into prog and test semantic_analyze_functions
    fn1->next = fn2;
    SemanticContext ctx = {.scopes = &scopes, .program = prog};
    semantic_analyze_functions(&ctx);
    CHILD_ASSERT(sym1->details.function.return_type == INT &&
                     sym1->details.function.state == FUNC_STATE_RESOLVED,
                 "inc inferred return type INT");

    // Test semantic_analyze_return directly with an active function frame
    SemanticFunctionFrame frame = {.symbol = sym2, .previous = NULL};
    ctx.active_function = &frame;
    ASTNode *ret_ok = create_return_node(create_int_literal_node(3));
    semantic_analyze_return(ret_ok, &ctx);

    free_ast(ret_ok);
    free_ast(prog);
    scope_destroy(&scopes);
}

static void child_analyze_return_outside_function_err(void) {
    scope_init(&g_cleanup_scopes);
    SemanticContext ctx = {.scopes = &g_cleanup_scopes, .active_function = NULL};
    g_cleanup_ast = create_return_node(create_int_literal_node(1));
    semantic_analyze_return(g_cleanup_ast, &ctx);
}

static void test_direct_ast_semantic_functions(void) {
    printf("\n=== 3. Direct AST & Node-Level Semantic Functions ===\n");

    run_child_ok("direct_expr_var_assign_block_stmt_body",
                 child_analyze_expr_var_assign_block_stmt_body);
    run_child_ok("direct_if_while_for", child_analyze_if_while_for_direct);
    run_child_error("direct_if_value_required_missing_else",
                    child_analyze_if_value_missing_else_err, ERR_SYNTAX);
    run_child_ok("direct_register_analyze_functions_and_return",
                 child_register_and_analyze_functions_and_return_direct);
    run_child_error("direct_return_outside_function", child_analyze_return_outside_function_err,
                    ERR_SEMANTIC);
}

/* ========================================================================= */
/*          4. PROGRAM-LEVEL SEMANTIC ANALYSIS: @MAIN & SCOPE RULES          */
/* ========================================================================= */

static void check_main_inferred_unit_and_annotations(ASTNode *program, ASTNode *entry,
                                                     ScopeStack *scopes) {
    (void)program;
    CHILD_ASSERT(strcmp(entry->data.function_def.name, "entry") == 0, "entry name is entry");
    CHILD_ASSERT(entry->value_type == UNIT, "entry AST annotated as UNIT");
    SymbolData *sym = symtable_find_symbol(scopes, "entry");
    CHILD_ASSERT(sym != NULL && sym->details.function.return_type == UNIT,
                 "entry symbol return_type is UNIT");
}

static void test_program_entry_and_variables(void) {
    printf("\n=== 4. Program Entry (@main), Variables & Scopes ===\n");

    run_program_ok("main_inferred_unit_custom_name",
                   "import ifj26.*\n"
                   "@main def entry() =\n"
                   "  val x = 10\n"
                   "  print(x)\n",
                   check_main_inferred_unit_and_annotations);

    run_program_ok("main_with_unit_literal_and_last",
                   "import ifj26.*\n"
                   "def helper() = 42\n"
                   "@main def run(): Unit = print(helper())\n",
                   NULL);

    run_program_ok("var_shadowing_mutability_and_int_to_double",
                   "import ifj26.*\n"
                   "@main def main(): Unit =\n"
                   "  val x: Int = 5\n"
                   "  var d: Double = x\n"
                   "  d = 10\n"
                   "  if true then\n"
                   "    var x: Double = d + 1\n"
                   "    x = 2\n"
                   "  else\n"
                   "    ()\n",
                   NULL);

    // @main errors
    run_program_error("err_missing_main", "import ifj26.*\ndef f(): Unit = ()\n", ERR_UNDEFINED);
    run_program_error("err_duplicate_main",
                      "import ifj26.*\n@main def a(): Unit = ()\n@main def b(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_main_with_parameters",
                      "import ifj26.*\n@main def main(x: Int): Unit = ()\n", ERR_FUNCTION_CALL);
    run_program_error("err_main_declared_non_unit", "import ifj26.*\n@main def main(): Int = 1\n",
                      ERR_TYPE);
    run_program_error("err_main_inferred_non_unit", "import ifj26.*\n@main def main() = 1\n",
                      ERR_TYPE);

    // Variable / scope / immutability errors
    run_program_error("err_undefined_variable",
                      "import ifj26.*\n@main def main(): Unit = print(nope)\n", ERR_UNDEFINED);
    run_program_error("err_use_before_definition",
                      "import ifj26.*\n@main def main(): Unit =\n  val y = x\n  val x = 1\n",
                      ERR_UNDEFINED);
    run_program_error("err_redefinition_same_block",
                      "import ifj26.*\n@main def main(): Unit =\n  val x = 1\n  var x = 2\n",
                      ERR_REDEFINITION);
    run_program_error("err_inner_scope_does_not_leak",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  if true then\n    val inner = 1\n"
                      "  print(inner)\n",
                      ERR_UNDEFINED);
    run_program_error("err_assign_immutable_val",
                      "import ifj26.*\n@main def main(): Unit =\n  val x = 1\n  x = 2\n",
                      ERR_IMMUTABLE);
    run_program_error("err_assign_parameter",
                      "import ifj26.*\ndef f(p: Int): Int =\n  p = 5\n  p\n"
                      "@main def main(): Unit = ()\n",
                      ERR_IMMUTABLE);
    run_program_error("err_assign_double_to_int",
                      "import ifj26.*\n@main def main(): Unit =\n  var x: Int = 1\n  x = 2.0\n",
                      ERR_TYPE);
    run_program_error("err_init_double_to_int",
                      "import ifj26.*\n@main def main(): Unit =\n  val x: Int = 2.0\n", ERR_TYPE);
    run_program_error("err_assign_to_function_name",
                      "import ifj26.*\ndef f(): Int = 1\n@main def main(): Unit =\n  f = 2\n",
                      ERR_IMMUTABLE);
}

/* ========================================================================= */
/*          5. FUNCTIONS, RECURSION, RETURNS, PARAMLISTS & EXTKW             */
/* ========================================================================= */

static void test_functions_recursion_and_extensions(void) {
    printf("\n=== 5. Functions, Recursion, Returns, ParamLists & Extensions ===\n");

    // Forward call with inferred return type
    run_program_ok("forward_call_inferred_return_type",
                   "import ifj26.*\n"
                   "@main def main(): Unit = print(twice(21))\n"
                   "def twice(n: Int) = n * 2\n",
                   NULL);

    // Direct & mutual recursion with explicit return types
    run_program_ok("direct_and_mutual_recursion_explicit_types",
                   "import ifj26.*\n"
                   "def isEven(n: Int): Boolean =\n"
                   "  if n == 0 then return true else return isOdd(n - 1)\n"
                   "def isOdd(n: Int): Boolean =\n"
                   "  if n == 0 then false else isEven(n - 1)\n"
                   "def fact(n: Int): Int =\n"
                   "  if n <= 1 then 1 else n * fact(n - 1)\n"
                   "@main def main(): Unit =\n"
                   "  val ok = isEven(4)\n"
                   "  val f = fact(5)\n",
                   NULL);

    // Explicit Unit function discards returned value (spec 2.3 rule 4)
    run_program_ok("explicit_unit_discards_return_and_tail_value",
                   "import ifj26.*\n"
                   "def u1(flag: Boolean): Unit =\n"
                   "  if flag then return 123\n"
                   "  \"ignored\"\n"
                   "@main def main(): Unit = u1(true)\n",
                   NULL);

    // PARAMLISTS + EXTKW combinations
    run_program_ok("paramlists_and_extkw_combinations",
                   "import ifj26.*\n"
                   "def answer: Int = 42\n"
                   "def answerParens(): Int = 42\n"
                   "def add(a: Int)(b: Int)()(c: Int): Int = a + b + c\n"
                   "extension (v: Int)\n"
                   "  def twice: Int = v * 2\n"
                   "  def foo(): String = \"foo\" + v.toString\n"
                   "  def plus(o: Int): Int = v + o\n"
                   "  def curried(a: Int)(b: Int): Int = v + a + b\n"
                   "extension (s: String) def twice: String = s + s\n"
                   "@main def main(): Unit =\n"
                   "  val x: Int = answer + answerParens() + add(1)(2)()(3)\n"
                   "  val y: Int = x.twice + x.plus(1) + x.curried(2)(3)\n"
                   "  val s: String = x.foo() + \"hi\".twice\n",
                   NULL);

    // Function & return errors
    run_program_error("err_function_overloading_not_allowed",
                      "import ifj26.*\n"
                      "def f(x: Int): Int = x\n"
                      "def f(x: Double): Double = x\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_duplicate_param_across_paramlists",
                      "import ifj26.*\n"
                      "def f(a: Int)(a: Double): Int = 1\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_param_same_name_as_ext_receiver",
                      "import ifj26.*\n"
                      "extension (v: Int) def bad(v: Int): Int = v\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_duplicate_ext_method_same_type",
                      "import ifj26.*\n"
                      "extension (a: Int) def dup: Int = a\n"
                      "extension (b: Int) def dup: Int = b + 1\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_redefine_builtin_valmem_ext",
                      "import ifj26.*\n"
                      "extension (s: String) def length: Int = 0\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);
    run_program_error("err_redefine_builtin_tostr",
                      "import ifj26.*\n"
                      "def toStr(x: Int): String = \"x\"\n"
                      "@main def main(): Unit = ()\n",
                      ERR_REDEFINITION);

    // Call errors (ERR_FUNCTION_CALL = 5)
    run_program_error("err_call_parameterless_with_parens",
                      "import ifj26.*\n"
                      "def answer: Int = 42\n"
                      "@main def main(): Unit = print(answer())\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_call_empty_parens_without_parens",
                      "import ifj26.*\n"
                      "def answer(): Int = 42\n"
                      "@main def main(): Unit = print(answer)\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_partial_paramlists_call",
                      "import ifj26.*\n"
                      "def add(a: Int)(b: Int): Int = a + b\n"
                      "@main def main(): Unit = print(add(1))\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_wrong_arg_type",
                      "import ifj26.*\n"
                      "def takeInt(a: Int): Int = a\n"
                      "@main def main(): Unit = print(takeInt(1.5))\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_ext_empty_parens_called_without_parens",
                      "import ifj26.*\n"
                      "extension (x: Int) def foo(): Int = x\n"
                      "@main def main(): Unit = print((1).foo)\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_ext_parameterless_called_with_parens",
                      "import ifj26.*\n"
                      "extension (x: Int) def twice: Int = x * 2\n"
                      "@main def main(): Unit = print((1).twice())\n",
                      ERR_FUNCTION_CALL);

    // Recursion & return type errors (ERR_TYPE = 6, ERR_SEMANTIC = 10)
    run_program_error("err_direct_recursion_without_return_type",
                      "import ifj26.*\n"
                      "def f(n: Int) = if n <= 0 then 0 else f(n - 1)\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
    run_program_error("err_mutual_recursion_uncalled_without_return_type",
                      "import ifj26.*\n"
                      "def a(n: Int): Int = b(n)\n"
                      "def b(n: Int) = a(n)\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
    run_program_error("err_return_without_declared_type",
                      "import ifj26.*\n"
                      "def f() =\n  return 1\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
    run_program_error("err_bare_return_in_int_function",
                      "import ifj26.*\n"
                      "def f(): Int =\n  return\n"
                      "@main def main(): Unit = ()\n",
                      ERR_SEMANTIC);
    run_program_error("err_return_incompatible_type",
                      "import ifj26.*\n"
                      "def f(): Int =\n  return \"bad\"\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
    run_program_error("err_unreachable_statement_still_typechecked",
                      "import ifj26.*\n"
                      "def f(): Int =\n  return 1\n  val bad: Int = \"oops\"\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
    run_program_error("err_inferred_func_ends_with_if_stmt_no_else_non_unit",
                      "import ifj26.*\n"
                      "def f(c: Boolean) =\n  if c then 1\n"
                      "@main def main(): Unit = ()\n",
                      ERR_TYPE);
}

/* ========================================================================= */
/*          6. BUILTINS, VALMEM, INTERP STRINGS, EXPRESSIONS & LOOPS         */
/* ========================================================================= */

static void test_builtins_valmem_expressions_and_loops(void) {
    printf("\n=== 6. Builtins, VALMEM, Interpolated Strings, Expressions & Loops ===\n");

    // All builtins and VALMEM members + interpolated strings + control flow
    run_program_ok("all_builtins_valmem_interp_and_control_flow",
                   "import ifj26.*\n"
                   "@main def main(): Unit =\n"
                   "  val s: String = readLine()\n"
                   "  val i: Int = readInt()\n"
                   "  val d: Double = readDouble()\n"
                   "  val b: Boolean = readBoolean()\n"
                   "  val n: Int = strLength(s) + s.length\n"
                   "  val sub: String = subStr(s, 0, n)\n"
                   "  val code: Int = ord(sub, 0)\n"
                   "  val ch: String = chr(code)\n"
                   "  val ti: Int = toInt(d) + d.floor.toInt\n"
                   "  val str1: String = toStr(b) + i.toString + ().toString\n"
                   "  val interp: String = s\"$ch:${ti + 1}:$str1\"\n"
                   "  print(interp)\n"
                   "  val branchVal: Double = if b then 1 else 2.5\n"
                   "  var k = 0\n"
                   "  while k < 3 && !false do\n"
                   "    k = k + 1\n"
                   "  for idx <- 0 until 5 by 1 do\n"
                   "    print(idx)\n"
                   "  for\n"
                   "    j <- 1 to 10 by -1\n"
                   "    if j != 5\n"
                   "    if j > 0\n"
                   "  do\n"
                   "    print(j)\n",
                   NULL);

    run_program_ok("if_expr_with_one_returning_branch",
                   "import ifj26.*\n"
                   "def f(x: Int): Int =\n"
                   "  val y = if x < 0 then return 0 else x\n"
                   "  y + 1\n"
                   "@main def main(): Unit = print(f(5))\n",
                   NULL);

    run_program_ok("if_else_if_expr_common_type_promotion",
                   "import ifj26.*\n"
                   "@main def main(): Unit =\n"
                   "  val x: Double = if true then 1 else if false then 2.5 else 3\n"
                   "  print(x)\n",
                   NULL);

    run_program_ok("for_step_non_literal_expr_allowed_compile_time",
                   "import ifj26.*\n"
                   "@main def main(): Unit =\n"
                   "  for i <- 1 to 5 by 1 - 1 do ()\n",
                   NULL);

    // Builtin & VALMEM error checks
    run_program_error("err_builtin_substr_wrong_arg_type",
                      "import ifj26.*\n@main def main(): Unit = print(subStr(\"ab\", 0, 1.5))\n",
                      ERR_FUNCTION_CALL);
    run_program_error("err_builtin_print_wrong_arity",
                      "import ifj26.*\n@main def main(): Unit = print(1, 2)\n", ERR_FUNCTION_CALL);
    run_program_error("err_valmem_length_on_int",
                      "import ifj26.*\n@main def main(): Unit = print((5).length)\n",
                      ERR_UNDEFINED);
    run_program_error("err_valmem_floor_on_int",
                      "import ifj26.*\n@main def main(): Unit = print((5).floor)\n", ERR_UNDEFINED);

    // Control flow & expression errors
    run_program_error("err_if_condition_not_boolean",
                      "import ifj26.*\n@main def main(): Unit =\n  if 1 then print(1)\n", ERR_TYPE);
    run_program_error("err_while_condition_not_boolean",
                      "import ifj26.*\n@main def main(): Unit =\n  while \"true\" do print(1)\n",
                      ERR_TYPE);
    run_program_error("err_if_expr_incompatible_branches",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  val x = if true then 1 else \"two\"\n",
                      ERR_TYPE);
    run_program_error("err_for_from_not_int",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1.0 to 5 do ()\n",
                      ERR_TYPE);
    run_program_error("err_for_to_not_int",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to \"5\" do ()\n",
                      ERR_TYPE);
    run_program_error("err_for_step_not_int",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 by 1.5 do ()\n",
                      ERR_TYPE);
    run_program_error("err_for_step_literal_zero",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 by 0 do ()\n",
                      ERR_SEMANTIC);
    run_program_error("err_for_step_literal_neg_zero",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 by -0 do ()\n",
                      ERR_SEMANTIC);
    run_program_error("err_for_step_parenthesized_zero",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 by (0) do ()\n",
                      ERR_SEMANTIC);
    run_program_error("err_for_guard_not_boolean",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for\n    i <- 1 to 5\n    if i\n  do ()\n",
                      ERR_TYPE);
    run_program_error("err_for_assign_to_iterator",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 do\n    i = 2\n",
                      ERR_IMMUTABLE);
    run_program_error("err_for_iterator_out_of_scope",
                      "import ifj26.*\n@main def main(): Unit =\n"
                      "  for i <- 1 to 5 do ()\n"
                      "  print(i)\n",
                      ERR_UNDEFINED);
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
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        record_pass("valgrind_memory_check");
    } else if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        record_fail("valgrind_memory_check", "failed to execute valgrind");
    } else if (WIFEXITED(status)) {
        char msg[128];
        snprintf(msg, sizeof(msg), "valgrind check failed (exit %d)", WEXITSTATUS(status));
        record_fail("valgrind_memory_check", msg);
    } else {
        record_fail("valgrind_memory_check", "valgrind terminated abnormally");
    }
}

int main(int argc, char **argv) {
    (void)argc;
    printf("==================================================\n");
    printf("   IFJ26 SEMANTIC ANALYSIS MODULE UNIT TESTS\n");
    printf("==================================================\n");

    test_helper_is_numeric_compatibility_common_type();
    test_helper_symbols_and_operators();
    test_direct_ast_semantic_functions();
    test_program_entry_and_variables();
    test_functions_recursion_and_extensions();
    test_builtins_valmem_expressions_and_loops();

    if (!is_running_under_valgrind()) {
        run_valgrind_self_check(argv[0]);
    }

    printf("\n==================================================\n");
    printf("Semantic Tests Summary: %d run, %d passed, %d failed\n", tests_run, tests_passed,
           tests_failed);
    printf("==================================================\n");

    if (valgrind_error_seen) {
        return VALGRIND_ERROR_EXIT;
    }
    return tests_failed > 0 ? 1 : 0;
}
