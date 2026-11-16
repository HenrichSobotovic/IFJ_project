/**
 * @file codegen.c
 * @brief Code generator.
 * @author Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#include "codegen.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen_internal.h"
#include "error.h"

/**
 * @brief initial capacity of the function body buffer in bytes.
 */
#define CG_BUFFER_INITIAL_CAPACITY 64

/**
 * @brief initial number of DEFVAR names, a typical function has only a few variables.
 */
#define CG_DEFVARS_INITIAL_CAPACITY 16

/**
 * @brief finds the function with the annotation @main.
 * @return node of the main function or NULL, if it is not found.
 */
static const char *find_main_function_name(const ASTNode *program) {
    if (program == NULL || program->type != AST_PROGRAM) {
        return NULL;
    }

    const ASTNode *declaration = program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF && declaration->data.function_def.is_main) {
            return declaration->data.function_def.name;
        }
        declaration = declaration->next;
    }

    return NULL;
}

/**
 * @brief generates the code of all functions in the program.
 */
static void gen_all_functions(CodeGenContext *context, ASTNode *program) {
    ASTNode *declaration = program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF) {
            gen_function(context, declaration);
        }
        declaration = declaration->next;
    }
}

/**
 * @brief appends text to the end of the buffer, enlarges the buffer if needed.
 * The buffer always stays terminated with '\0'.
 */
static void cg_buffer_append(CodeGenBuffer *buffer, const char *text, size_t text_length) {
    size_t needed_space = buffer->length + text_length + 1;  // +1 for '\0'

    if (needed_space > buffer->capacity) {
        size_t new_capacity = buffer->capacity;

        if (new_capacity == 0) {
            new_capacity = CG_BUFFER_INITIAL_CAPACITY;
        }

        while (new_capacity < needed_space) {
            new_capacity *= 2;
        }
        char *tmp = realloc(buffer->data, new_capacity);

        if (tmp == NULL) {
            print_error(ERR_INTERNAL);
            return;
        }

        buffer->data = tmp;
        buffer->capacity = new_capacity;
    }

    memcpy(buffer->data + buffer->length, text, text_length);
    buffer->length += text_length;
    buffer->data[buffer->length] = '\0';
}

void cg_buffer_clear(CodeGenBuffer *buffer) {
    buffer->length = 0;

    if (buffer->data != NULL) {
        buffer->data[0] = '\0';
    }
}

void cg_buffer_free(CodeGenBuffer *buffer) {
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

/**
 * @brief formats a string like vsprintf into newly allocated memory.
 * @return allocated string.
 */
static char *cg_vformat(const char *format, va_list args) {
    va_list copy;
    va_copy(copy, args);
    int length = vsnprintf(NULL, 0, format, copy);
    va_end(copy);

    if (length < 0) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    char *tmp = malloc((size_t)length + 1);
    if (tmp == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    vsnprintf(tmp, length + 1, format, args);
    return tmp;
}

void cg_printf(CodeGenContext *context, const char *format, ...) {
    va_list args;
    va_start(args, format);
    char *tmp = cg_vformat(format, args);
    va_end(args);
    cg_buffer_append(&context->body, tmp, strlen(tmp));
    free(tmp);
}

/**
 * @brief formats a string like sprintf into newly allocated memory.
 * @return allocated string.
 */
char *cg_format(const char *format, ...) {
    va_list args;
    va_start(args, format);
    char *tmp = cg_vformat(format, args);
    va_end(args);
    return tmp;
}

void cg_defvar_add(CodeGenContext *context, const char *name) {
    if (context->defvars.count == context->defvars.capacity) {
        size_t new_capacity = context->defvars.capacity;

        if (new_capacity == 0) {
            new_capacity = CG_DEFVARS_INITIAL_CAPACITY;
        } else {
            new_capacity *= 2;
        }

        char **tmp = realloc(context->defvars.names, new_capacity * sizeof(char *));

        if (tmp == NULL) {
            print_error(ERR_INTERNAL);
            return;
        }

        context->defvars.names = tmp;
        context->defvars.capacity = new_capacity;
    }

    context->defvars.names[context->defvars.count] = cg_format("%s", name);
    context->defvars.count++;
}

char *cg_new_temp(CodeGenContext *context) {
    char *tmp_name = cg_format("LF@%%t%zu", context->temp_counter);
    context->temp_counter++;
    cg_defvar_add(context, tmp_name);
    return tmp_name;
}

char *cg_snapshot_var(CodeGenContext *context, char *operand) {
    if (operand != NULL && strncmp(operand, "LF@v$", 5) == 0) {
        char *tmp = cg_new_temp(context);
        not_null_check(tmp);
        cg_printf(context, "MOVE %s %s\n", tmp, operand);
        free(operand);
        return tmp;
    }
    return operand;
}

void cg_defvars_clear(CodeGenDefvarList *list) {
    for (size_t idx = 0; idx < list->count; idx++) {
        free(list->names[idx]);
    }

    list->count = 0;
}

void cg_defvars_free(CodeGenDefvarList *list) {
    cg_defvars_clear(list);
    free(list->names);
    list->names = NULL;
    list->count = 0;
    list->capacity = 0;
}

void cg_scope_push(CodeGenContext *context) {
    CodeGenScope *new_scope = malloc(sizeof(CodeGenScope));

    if (new_scope == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    new_scope->id = ++context->scope_counter;
    new_scope->bindings = NULL;
    new_scope->parent = context->scope;
    context->scope = new_scope;
}

void cg_scope_pop(CodeGenContext *context) {
    CodeGenScope *scope = context->scope;
    while (scope->bindings != NULL) {
        CodeGenBinding *next_bind = scope->bindings->next;
        free(scope->bindings->frame_name);
        free(scope->bindings);
        scope->bindings = next_bind;
    }
    context->scope = scope->parent;
    free(scope);
}

const char *cg_bind_var(CodeGenContext *context, const char *name, DataType type) {
    char *frame_name = cg_format("LF@v$%zu_%s", context->scope->id, name);
    cg_defvar_add(context, frame_name);
    CodeGenBinding *new_binding = malloc(sizeof(CodeGenBinding));

    if (new_binding == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    new_binding->source_name = name;
    new_binding->frame_name = frame_name;
    new_binding->type = type;
    new_binding->next = context->scope->bindings;
    context->scope->bindings = new_binding;
    return frame_name;
}

const CodeGenBinding *cg_lookup_var(const CodeGenContext *context, const char *name) {
    for (const CodeGenScope *scope = context->scope; scope != NULL; scope = scope->parent) {
        for (const CodeGenBinding *bind = scope->bindings; bind != NULL; bind = bind->next) {
            if (strcmp(bind->source_name, name) == 0) {
                return bind;
            }
        }
    }
    return NULL;
}

size_t cg_next_label(CodeGenContext *context) {
    return ++context->label_counter;
}

void generate_code(ASTNode *program, FILE *out, SymTable *global_scopes, ScopeStack *scope_stack) {
    (void)global_scopes;

    if (out == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    // all checks are done before the first output, because print_error ends the program
    const char *main_function_name = find_main_function_name(program);
    if (main_function_name == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    fprintf(out, ".IFJcode26\n");

    // the main function has no parameters, so its frame is empty
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "CALL $fn_%s\n", main_function_name);

    // after the return from main, the program must end, otherwise it would continue into functions
    fprintf(out, "EXIT int@0\n");

    CodeGenContext context = {.out = out, .scope_stack = scope_stack, .program = program};
    gen_all_functions(&context, program);
    cg_emit_builtin_subroutines(out);
    cg_buffer_free(&context.body);
    cg_defvars_free(&context.defvars);
}
