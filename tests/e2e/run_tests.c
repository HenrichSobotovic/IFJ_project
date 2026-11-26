/**file was ai generated with everything in the folder e2e by claude code opus 5.5 prompt: create
 * blackbox end to end tests follow the spec make sure to check for edgecases check error codes and
 * output and use included interpreter as source of truth and look out for memory safety at first it
 * was in python later asked to refactor the code to c
 */
/**
 * Project: Implementation of IFJ26 imperative language compiler
 *
 * @file run_tests.c
 * @brief End-to-end (black-box) test runner for the whole compiler.
 *
 * Every test (see e2e.h and cases_*.c) compiles one IFJ26 program with ./ifj26 and checks the
 * compiler exit code. When compilation is expected to succeed, the generated IFJcode26 is
 * interpreted by ic26int and the interpreter exit code and the exact stdout (byte for byte, like
 * diff) are compared with the expected ones. Tests run in parallel worker processes.
 *
 * Build (from the project root, Linux / WSL / Merlin):
 *     gcc -std=c11 -Wall -Wextra -Werror -pedantic -g tests/e2e/run_tests.c tests/e2e/cases_*.c \
 *         -o tests/e2e/run_tests
 *
 * Usage (from the project root, after make):
 *     tests/e2e/run_tests [-c ./ifj26] [-i ic26int] [-k filter] [-j N] [-t seconds]
 *                         [--valgrind] [-v] [--report FILE] [--keep DIR]
 *
 * The interpreter path may also be given by the IC26INT environment variable.
 */

#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "e2e.h"

#define PATH_LEN 4096
#define VALGRIND_ERR 111
#define SHOW_LIMIT 1500

/**
 * @brief one category of tests, created from E2E_CATEGORIES.
 */
typedef struct {
    const char *name;
    const E2ETest *tests;
    const size_t *count;
} Category;

#define E2E_CATEGORY_ENTRY(id) {#id, e2e_##id, &e2e_##id##_count},

/**
 * @brief all test categories in the order they are run.
 */
static const Category categories[] = {E2E_CATEGORIES(E2E_CATEGORY_ENTRY)};

/**
 * @brief selected test together with its category name.
 */
typedef struct {
    const E2ETest *test;
    const char *category;
} Entry;

/**
 * @brief growable byte buffer, data is always NUL terminated when not NULL.
 */
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buf;

/**
 * @brief result of one executed test.
 */
typedef struct {
    bool ok;
    char *reason;
    char *details;
} Result;

/**
 * @brief command line options.
 */
typedef struct {
    const char *compiler;
    const char *interp;
    const char *filter;
    const char *report;
    const char *keep;
    unsigned timeout;
    long jobs;
    bool valgrind;
    bool verbose;
} Options;

/**
 * @brief prints a message and terminates the runner (used for fatal runner errors only).
 */
static void die(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    exit(2);
}

/**
 * @brief malloc that never returns NULL.
 */
static void *xmalloc(size_t size) {
    void *ptr = malloc(size ? size : 1);
    if (ptr == NULL) {
        die("run_tests: out of memory");
    }
    return ptr;
}

/**
 * @brief realloc that never returns NULL.
 */
static void *xrealloc(void *ptr, size_t size) {
    void *res = realloc(ptr, size ? size : 1);
    if (res == NULL) {
        die("run_tests: out of memory");
    }
    return res;
}

/**
 * @brief strdup that never returns NULL.
 */
static char *xstrdup(const char *str) {
    size_t len = strlen(str);
    char *res = xmalloc(len + 1);
    memcpy(res, str, len + 1);
    return res;
}

/**
 * @brief appends n bytes to the buffer.
 */
static void buf_append(Buf *buf, const char *data, size_t n) {
    if (buf->len + n + 1 > buf->cap) {
        size_t cap = buf->cap ? buf->cap : 64;
        while (cap < buf->len + n + 1) {
            cap *= 2;
        }
        buf->data = xrealloc(buf->data, cap);
        buf->cap = cap;
    }
    if (n > 0) {
        memcpy(buf->data + buf->len, data, n);
    }
    buf->len += n;
    buf->data[buf->len] = '\0';
}

/**
 * @brief appends a C string to the buffer.
 */
static void buf_puts(Buf *buf, const char *str) {
    buf_append(buf, str, strlen(str));
}

/**
 * @brief appends printf-formatted text to the buffer.
 */
static void buf_printf(Buf *buf, const char *fmt, ...) {
    va_list args;
    va_list copy;
    va_start(args, fmt);
    va_copy(copy, args);
    int needed = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    if (needed < 0) {
        va_end(args);
        die("run_tests: formatting failed");
    }
    char *tmp = xmalloc((size_t)needed + 1);
    vsnprintf(tmp, (size_t)needed + 1, fmt, args);
    va_end(args);
    buf_append(buf, tmp, (size_t)needed);
    free(tmp);
}

/**
 * @brief frees the buffer contents, the buffer can be reused afterwards.
 */
static void buf_free(Buf *buf) {
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

/**
 * @brief returns buffer contents as a C string (never NULL).
 */
static const char *buf_str(const Buf *buf) {
    return buf->data ? buf->data : "";
}

/**
 * @brief reads the whole file into buf.
 * @return true on success.
 */
static bool read_file(const char *path, Buf *buf) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    char chunk[8192];
    size_t got;
    buf_append(buf, "", 0);
    while ((got = fread(chunk, 1, sizeof(chunk), file)) > 0) {
        buf_append(buf, chunk, got);
    }
    bool ok = !ferror(file);
    fclose(file);
    return ok;
}

/**
 * @brief writes len bytes to a new (truncated) file.
 * @return true on success.
 */
static bool write_file(const char *path, const char *data, size_t len) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return false;
    }
    bool ok = len == 0 || fwrite(data, 1, len, file) == len;
    if (fclose(file) != 0) {
        ok = false;
    }
    return ok;
}

/**
 * @brief appends data to buf in readable form; control characters except LF and TAB escaped.
 */
static void buf_show(Buf *buf, const char *data, size_t len, size_t limit) {
    size_t n = len < limit ? len : limit;
    for (size_t i = 0; i < n; i++) {
        unsigned char ch = (unsigned char)data[i];
        if (ch == '\n' || ch == '\t' || (ch >= 32 && ch < 127)) {
            buf_append(buf, &data[i], 1);
        } else if (ch == '\r') {
            buf_puts(buf, "\\r");
        } else {
            buf_printf(buf, "\\x%02x", ch);
        }
    }
    if (len > limit) {
        buf_puts(buf, "\n...<truncated>");
    }
}

/**
 * @brief runs a program with stdin/stdout/stderr redirected to files.
 * @param timed_out set to true when the process was killed by the timeout.
 * @return exit status of the process, 128 + signal when killed by a signal.
 */
static int run_process(char *const argv[], const char *in_path, const char *out_path,
                       const char *err_path, unsigned timeout, bool *timed_out) {
    *timed_out = false;
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        die("fork failed: %s", strerror(errno));
    }
    if (pid == 0) {
        int in = open(in_path, O_RDONLY);
        int out = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        int err = open(err_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (in < 0 || out < 0 || err < 0 || dup2(in, STDIN_FILENO) < 0 ||
            dup2(out, STDOUT_FILENO) < 0 || dup2(err, STDERR_FILENO) < 0) {
            _exit(126);
        }
        close(in);
        close(out);
        close(err);
        alarm(timeout);
        execvp(argv[0], argv);
        _exit(127);
    }
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            die("waitpid failed: %s", strerror(errno));
        }
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        if (WTERMSIG(status) == SIGALRM) {
            *timed_out = true;
        }
        return 128 + WTERMSIG(status);
    }
    return -1;
}

/**
 * @brief returns true when code is one of the accepted codes (no codes means 0).
 */
static bool code_in(int code, const E2ECodes *codes) {
    if (codes->count == 0) {
        return code == 0;
    }
    for (size_t i = 0; i < codes->count && i < E2E_MAX_CODES; i++) {
        if (codes->codes[i] == code) {
            return true;
        }
    }
    return false;
}

/**
 * @brief appends accepted codes formatted as "1|2" to buf.
 */
static void buf_codes(Buf *buf, const E2ECodes *codes) {
    if (codes->count == 0) {
        buf_puts(buf, "0");
    }
    for (size_t i = 0; i < codes->count && i < E2E_MAX_CODES; i++) {
        buf_printf(buf, i ? "|%d" : "%d", codes->codes[i]);
    }
}

/**
 * @brief builds path "<dir>/<prefix><index>".
 */
static void tmp_path(char *out, const char *dir, const char *prefix, size_t index) {
    if (snprintf(out, PATH_LEN, "%s/%s%zu", dir, prefix, index) >= PATH_LEN) {
        die("path too long");
    }
}

/**
 * @brief appends the comparison of expected and actual stdout to details.
 */
static void describe_stdout_diff(Buf *details, const char *expected, size_t exp_len,
                                 const Buf *actual) {
    size_t pos = 0;
    size_t line = 1;
    while (pos < actual->len && pos < exp_len && actual->data[pos] == expected[pos]) {
        line += actual->data[pos] == '\n';
        pos++;
    }
    buf_printf(details, "first difference at byte %zu (line %zu)\n", pos, line);
    buf_puts(details, "--- expected ---\n");
    buf_show(details, expected, exp_len, SHOW_LIMIT);
    buf_puts(details, "\n--- actual ---\n");
    buf_show(details, buf_str(actual), actual->len, SHOW_LIMIT);
    buf_puts(details, "\n");
}

/**
 * @brief interprets the generated code and checks interpreter exit code and stdout.
 * @return true when the test passed.
 */
static bool check_run(const E2ETest *test, const Options *opt, const char *in_path,
                      const char *out_path, const char *err_path, const char *code_path,
                      Buf *reason, Buf *details) {
    const char *input = test->input ? test->input : "";
    const char *expected = test->output ? test->output : "";
    size_t exp_len = strlen(expected);
    Buf out = {0};
    Buf err = {0};
    bool timed_out;

    if (!write_file(in_path, input, strlen(input))) {
        die("cannot write %s", in_path);
    }
    char *interp_argv[] = {(char *)opt->interp, (char *)code_path, NULL};
    int rc = run_process(interp_argv, in_path, out_path, err_path, opt->timeout, &timed_out);
    read_file(out_path, &out);
    read_file(err_path, &err);

    bool rc_ok = !timed_out && code_in(rc, &test->run);
    bool out_ok = out.len == exp_len && memcmp(buf_str(&out), expected, exp_len) == 0;
    if (timed_out) {
        buf_puts(reason, "interpreter timeout (infinite loop?)");
    } else if (!rc_ok) {
        buf_printf(reason, "interpreter exit %d, expected ", rc);
        buf_codes(reason, &test->run);
    }
    if (!timed_out && !out_ok) {
        buf_puts(reason, rc_ok ? "stdout differs" : "; stdout differs");
        describe_stdout_diff(details, expected, exp_len, &out);
    }
    if (!(rc_ok && out_ok) && err.len > 0) {
        buf_puts(details, "interpreter stderr:\n");
        buf_show(details, buf_str(&err), err.len, 800);
    }
    buf_free(&out);
    buf_free(&err);
    return rc_ok && out_ok;
}

/**
 * @brief executes one test: compile, check compiler exit code, then interpret if needed.
 * @param reason output, short failure reason (one line).
 * @param details output, multi-line failure details.
 * @return true when the test passed.
 */
static bool execute_test(const E2ETest *test, const Options *opt, const char *dir, size_t index,
                         Buf *reason, Buf *details) {
    char in_path[PATH_LEN];
    char out_path[PATH_LEN];
    char err_path[PATH_LEN];
    char code_path[PATH_LEN];
    tmp_path(in_path, dir, "in", index);
    tmp_path(out_path, dir, "out", index);
    tmp_path(err_path, dir, "err", index);
    tmp_path(code_path, dir, "code", index);

    if (!write_file(in_path, test->source, strlen(test->source))) {
        die("cannot write %s", in_path);
    }
    char *compiler_argv[] = {"valgrind",
                             "-q",
                             "--leak-check=full",
                             "--show-leak-kinds=all",
                             "--errors-for-leak-kinds=all",
                             "--error-exitcode=111",
                             (char *)opt->compiler,
                             NULL};
    char *const *argv = opt->valgrind ? compiler_argv : &compiler_argv[6];
    unsigned timeout = opt->timeout * (opt->valgrind ? 6 : 1);
    bool timed_out;
    int rc = run_process(argv, in_path, code_path, err_path, timeout, &timed_out);

    Buf err = {0};
    Buf code = {0};
    bool ok = false;
    read_file(err_path, &err);
    if (timed_out) {
        buf_puts(reason, "compiler timeout");
    } else if (opt->valgrind && rc == VALGRIND_ERR) {
        buf_puts(reason, "valgrind: memory error/leak in compiler");
        buf_show(details, buf_str(&err), err.len, 4000);
    } else if (!code_in(rc, &test->compile)) {
        buf_printf(reason, "compiler exit %d, expected ", rc);
        buf_codes(reason, &test->compile);
        buf_puts(details, "compiler stderr:\n");
        buf_show(details, buf_str(&err), err.len, SHOW_LIMIT);
    } else if (rc != 0) {
        ok = true;
    } else {
        read_file(code_path, &code);
        if (strncmp(buf_str(&code), ".IFJcode26", 10) != 0) {
            buf_puts(reason, "generated code does not start with .IFJcode26");
            buf_show(details, buf_str(&code), code.len, 400);
        } else {
            if (opt->keep != NULL) {
                char keep_path[PATH_LEN];
                snprintf(keep_path, sizeof(keep_path), "%s/%s.code", opt->keep, test->name);
                write_file(keep_path, code.data, code.len);
            }
            ok = check_run(test, opt, in_path, out_path, err_path, code_path, reason, details);
        }
    }
    buf_free(&err);
    buf_free(&code);
    return ok;
}

/**
 * @brief writes a result file read later by the parent: status line, reason line, details.
 */
static void write_result(const char *path, bool ok, const Buf *reason, const Buf *details) {
    Buf data = {0};
    buf_puts(&data, ok ? "P\n" : "F\n");
    buf_puts(&data, buf_str(reason));
    buf_puts(&data, "\n");
    buf_puts(&data, buf_str(details));
    bool written = write_file(path, buf_str(&data), data.len);
    buf_free(&data);
    if (!written) {
        _exit(3);
    }
}

/**
 * @brief reads a result file written by a worker.
 */
static void read_result(const char *path, Result *res) {
    Buf data = {0};
    if (!read_file(path, &data) || data.len < 2) {
        res->ok = false;
        res->reason = xstrdup("runner worker crashed");
        res->details = xstrdup("");
        buf_free(&data);
        return;
    }
    res->ok = data.data[0] == 'P';
    char *reason = data.data + 2;
    char *nl = strchr(reason, '\n');
    const char *details = "";
    if (nl != NULL) {
        *nl = '\0';
        details = nl + 1;
    }
    res->reason = xstrdup(reason);
    res->details = xstrdup(details);
    buf_free(&data);
}

/**
 * @brief waits for one worker process.
 */
static void wait_worker(void) {
    int status;
    while (waitpid(-1, &status, 0) < 0) {
        if (errno != EINTR) {
            die("waitpid failed: %s", strerror(errno));
        }
    }
}

/**
 * @brief removes the temporary directory and its files.
 */
static void remove_tmp_dir(const char *dir_path) {
    DIR *dir = opendir(dir_path);
    if (dir != NULL) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            char path[PATH_LEN];
            snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);
            unlink(path);
        }
        closedir(dir);
    }
    rmdir(dir_path);
}

/**
 * @brief prints usage information.
 */
static void usage(const char *prog) {
    printf(
        "usage: %s [-c compiler] [-i interpreter] [-k filter] [-j jobs] [-t seconds]\n"
        "          [--valgrind] [-v] [--report FILE] [--keep DIR]\n"
        "  -c         compiler executable (default ./ifj26)\n"
        "  -i         ic26int executable (default $IC26INT or tests/e2e/ic26int)\n"
        "  -k         run only tests whose name or category contains the text\n"
        "  -j         number of parallel workers (default: number of CPUs)\n"
        "  -t         timeout per process in seconds (default 10)\n"
        "  --valgrind run the compiler under valgrind, leaks count as failures\n"
        "  -v         print details (diff, stderr) of failures\n"
        "  --report   write markdown report to FILE\n"
        "  --keep     keep generated IFJcode26 files in DIR\n",
        prog);
}

/**
 * @brief parses command line arguments.
 */
static void parse_args(int argc, char **argv, Options *opt) {
    const char *env = getenv("IC26INT");
    opt->compiler = "./ifj26";
    opt->interp = env != NULL && env[0] != '\0' ? env : "tests/e2e/ic26int";
    opt->filter = "";
    opt->report = NULL;
    opt->keep = NULL;
    opt->timeout = 10;
    opt->valgrind = false;
    opt->verbose = false;
    opt->jobs = 4;
#ifdef _SC_NPROCESSORS_ONLN
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpus > 0) {
        opt->jobs = cpus;
    }
#endif

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        bool needs_value = strcmp(arg, "-c") == 0 || strcmp(arg, "-i") == 0 ||
                           strcmp(arg, "-k") == 0 || strcmp(arg, "-j") == 0 ||
                           strcmp(arg, "-t") == 0 || strcmp(arg, "--report") == 0 ||
                           strcmp(arg, "--keep") == 0;
        if (needs_value && i + 1 >= argc) {
            die("option %s requires a value", arg);
        }
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            usage(argv[0]);
            exit(0);
        } else if (strcmp(arg, "--valgrind") == 0) {
            opt->valgrind = true;
        } else if (strcmp(arg, "-v") == 0) {
            opt->verbose = true;
        } else if (strcmp(arg, "-c") == 0) {
            opt->compiler = argv[++i];
        } else if (strcmp(arg, "-i") == 0) {
            opt->interp = argv[++i];
        } else if (strcmp(arg, "-k") == 0) {
            opt->filter = argv[++i];
        } else if (strcmp(arg, "--report") == 0) {
            opt->report = argv[++i];
        } else if (strcmp(arg, "--keep") == 0) {
            opt->keep = argv[++i];
        } else if (strcmp(arg, "-j") == 0) {
            opt->jobs = strtol(argv[++i], NULL, 10);
            if (opt->jobs < 1) {
                opt->jobs = 1;
            }
        } else if (strcmp(arg, "-t") == 0) {
            long seconds = strtol(argv[++i], NULL, 10);
            opt->timeout = seconds > 0 ? (unsigned)seconds : 10;
        } else {
            usage(argv[0]);
            die("unknown option %s", arg);
        }
    }
}

/**
 * @brief collects tests matching the filter; aborts on duplicate test names.
 * @return array of entries, *count set to its length.
 */
static Entry *select_tests(const char *filter, size_t *count) {
    size_t total = 0;
    for (size_t c = 0; c < sizeof(categories) / sizeof(categories[0]); c++) {
        total += *categories[c].count;
    }
    Entry *all = xmalloc(total * sizeof(Entry));
    size_t n = 0;
    for (size_t c = 0; c < sizeof(categories) / sizeof(categories[0]); c++) {
        for (size_t t = 0; t < *categories[c].count; t++) {
            all[n].test = &categories[c].tests[t];
            all[n].category = categories[c].name;
            n++;
        }
    }
    for (size_t i = 0; i < n; i++) {
        for (size_t j = i + 1; j < n; j++) {
            if (strcmp(all[i].test->name, all[j].test->name) == 0) {
                die("duplicate test name %s", all[i].test->name);
            }
        }
    }
    size_t kept = 0;
    for (size_t i = 0; i < n; i++) {
        if (strstr(all[i].test->name, filter) != NULL || strstr(all[i].category, filter) != NULL) {
            all[kept++] = all[i];
        }
    }
    *count = kept;
    return all;
}

/**
 * @brief runs all selected tests in parallel worker processes and collects results.
 * @param entries selected tests; each worker frees its own copy of the array before exiting.
 */
static Result *run_all(Entry *entries, size_t count, const Options *opt) {
    const char *tmp_base = getenv("TMPDIR");
    char tmp_dir[PATH_LEN];
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/ifj26_e2e.XXXXXX",
             tmp_base != NULL && tmp_base[0] != '\0' ? tmp_base : "/tmp");
    if (mkdtemp(tmp_dir) == NULL) {
        die("cannot create temporary directory: %s", strerror(errno));
    }

    long running = 0;
    for (size_t i = 0; i < count; i++) {
        if (running >= opt->jobs) {
            wait_worker();
            running--;
        }
        fflush(NULL);
        pid_t pid = fork();
        if (pid < 0) {
            die("fork failed: %s", strerror(errno));
        }
        if (pid == 0) {
            Buf reason = {0};
            Buf details = {0};
            bool ok = execute_test(entries[i].test, opt, tmp_dir, i, &reason, &details);
            char res_path[PATH_LEN];
            tmp_path(res_path, tmp_dir, "res", i);
            write_result(res_path, ok, &reason, &details);
            buf_free(&reason);
            buf_free(&details);
            free(entries);
            _exit(0);
        }
        running++;
    }
    while (running > 0) {
        wait_worker();
        running--;
    }

    Result *results = xmalloc((count ? count : 1) * sizeof(Result));
    for (size_t i = 0; i < count; i++) {
        char res_path[PATH_LEN];
        tmp_path(res_path, tmp_dir, "res", i);
        read_result(res_path, &results[i]);
    }
    remove_tmp_dir(tmp_dir);
    return results;
}

/**
 * @brief prints failures and the per-category summary to stdout.
 */
static void print_summary(const Entry *entries, const Result *results, size_t count, size_t passed,
                          bool verbose) {
    for (size_t i = 0; i < count; i++) {
        if (results[i].ok) {
            continue;
        }
        printf("FAIL %s/%s: %s\n", entries[i].category, entries[i].test->name, results[i].reason);
        if (verbose && results[i].details[0] != '\0') {
            printf("    ");
            for (const char *ptr = results[i].details; *ptr != '\0'; ptr++) {
                putchar(*ptr);
                if (*ptr == '\n' && ptr[1] != '\0') {
                    printf("    ");
                }
            }
            putchar('\n');
        }
    }
    printf("\n%-32s %5s %5s\n", "category", "pass", "total");
    for (size_t i = 0; i < count;) {
        size_t j = i;
        size_t ok = 0;
        while (j < count && entries[j].category == entries[i].category) {
            ok += results[j].ok;
            j++;
        }
        printf("%-32s %5zu %5zu\n", entries[i].category, ok, j - i);
        i = j;
    }
    printf("\nTOTAL: %zu/%zu passed (%.1f %%)\n", passed, count,
           count ? 100.0 * (double)passed / (double)count : 0.0);
}

/**
 * @brief writes the markdown report.
 */
static void write_report(const Options *opt, const Entry *entries, const Result *results,
                         size_t count, size_t passed) {
    FILE *file = fopen(opt->report, "w");
    if (file == NULL) {
        die("cannot write report %s", opt->report);
    }
    fprintf(file, "# IFJ26 e2e test results\n\n");
    fprintf(file, "Total: **%zu/%zu** passed%s\n\n", passed, count,
            opt->valgrind ? " (compiler under valgrind)" : "");
    fprintf(file, "| category | pass | total |\n|---|---:|---:|\n");
    for (size_t i = 0; i < count;) {
        size_t j = i;
        size_t ok = 0;
        while (j < count && entries[j].category == entries[i].category) {
            ok += results[j].ok;
            j++;
        }
        fprintf(file, "| %s | %zu | %zu |\n", entries[i].category, ok, j - i);
        i = j;
    }
    fprintf(file, "\n## Failures\n\n");
    for (size_t i = 0; i < count; i++) {
        if (results[i].ok) {
            continue;
        }
        fprintf(file, "### %s (%s)\n\n", entries[i].test->name, entries[i].category);
        if (entries[i].test->desc != NULL && entries[i].test->desc[0] != '\0') {
            fprintf(file, "%s\n\n", entries[i].test->desc);
        }
        fprintf(file, "**%s**\n\n```\n%s\n```\n\n", results[i].reason, results[i].details);
    }
    if (fclose(file) != 0) {
        die("cannot write report %s", opt->report);
    }
}

int main(int argc, char **argv) {
    Options opt;
    parse_args(argc, argv, &opt);

    if (access(opt.compiler, X_OK) != 0) {
        die("compiler not found or not executable: %s (run make first)", opt.compiler);
    }
    if (access(opt.interp, X_OK) != 0) {
        die("interpreter not found or not executable: %s (set IC26INT or use -i)", opt.interp);
    }
    if (opt.keep != NULL && mkdir(opt.keep, 0755) != 0 && errno != EEXIST) {
        die("cannot create %s", opt.keep);
    }

    size_t count = 0;
    Entry *entries = select_tests(opt.filter, &count);
    Result *results = run_all(entries, count, &opt);
    size_t passed = 0;
    for (size_t i = 0; i < count; i++) {
        passed += results[i].ok;
    }

    print_summary(entries, results, count, passed, opt.verbose);
    if (opt.report != NULL) {
        write_report(&opt, entries, results, count, passed);
    }

    for (size_t i = 0; i < count; i++) {
        free(results[i].reason);
        free(results[i].details);
    }
    free(results);
    free(entries);
    return passed == count ? 0 : 1;
}
