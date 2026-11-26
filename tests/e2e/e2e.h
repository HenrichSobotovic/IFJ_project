/**
 * check run_tests.c for info about ai usage
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file e2e.h
 * @brief Definitions shared by the end-to-end test runner and the test case files.
 *
 * Each test is one IFJ26 program. The runner compiles it with ./ifj26 and checks the compiler
 * exit code. When compilation is expected to succeed, the generated IFJcode26 is interpreted by
 * ic26int with the given stdin, and the interpreter exit code and the exact stdout are compared.
 *
 * Adding a category: create cases_<id>.c with arrays e2e_<id>[] and e2e_<id>_count and add
 * X(<id>) to E2E_CATEGORIES below.
 */

#ifndef E2E_H
#define E2E_H

#include <stddef.h>

/**
 * @brief maximum number of alternative exit codes accepted by one test.
 */
#define E2E_MAX_CODES 4

/**
 * @brief set of accepted exit codes, e.g. {2, {1, 2}} accepts 1 or 2.
 */
typedef struct {
    size_t count;
    int codes[E2E_MAX_CODES];
} E2ECodes;

/**
 * @brief one end-to-end test.
 */
typedef struct {
    // Unique test name.
    const char *name;
    // Short description of what is tested (may be empty).
    const char *desc;
    // Accepted exit codes of the compiler.
    E2ECodes compile;
    // Accepted exit codes of the interpreter (used only when the compiler returned 0).
    E2ECodes run;
    // Standard input of the interpreted program, NULL means empty.
    const char *input;
    // IFJ26 source code given to the compiler on stdin.
    const char *source;
    // Exact expected stdout of the interpreted program, NULL means empty.
    const char *output;
} E2ETest;

/**
 * @brief list of all test categories (X-macro), in the order they are run.
 */
#define E2E_CATEGORIES(X)   \
    X(01_basics)            \
    X(02_literals)          \
    X(03_expressions)       \
    X(04_variables_scopes)  \
    X(05_control_flow)      \
    X(06_functions)         \
    X(07_builtins)          \
    X(08_ext_funexp)        \
    X(09_ext_boolthen)      \
    X(10_ext_control)       \
    X(11_ext_valmem)        \
    X(12_ext_interpolateds) \
    X(13_ext_extkw)         \
    X(14_ext_paramlists)    \
    X(20_err_lexical)       \
    X(21_err_syntax)        \
    X(22_err_semantic)      \
    X(23_err_types)         \
    X(30_runtime_errors)    \
    X(40_programs)          \
    X(41_codegen_names)

#define E2E_DECLARE_CATEGORY(id)     \
    extern const E2ETest e2e_##id[]; \
    extern const size_t e2e_##id##_count;

E2E_CATEGORIES(E2E_DECLARE_CATEGORY)

#endif
