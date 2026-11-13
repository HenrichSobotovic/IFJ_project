#ifndef CODEGEN_INTERNAL_H
#define CODEGEN_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "symtable.h"

/**
 * @brief dynamic string, the body of a function is generated into it before output.
 */
typedef struct CodeGenBuffer {
    char *data;       // owned, always ends with '\0'
    size_t length;    // number of chars without '\0'
    size_t capacity;  // allocated size of data
} CodeGenBuffer;

/**
 * @brief list of all variables of one function, they are emitted as DEFVAR at its start.
 */
typedef struct CodeGenDefvarList {
    char **names;  // owned strings
    size_t count;
    size_t capacity;
} CodeGenDefvarList;

/**
 * @brief one variable in a scope
 */
typedef struct CodeGenBinding {
    const char *source_name;
    char *frame_name;
    DataType type;
    struct CodeGenBinding *next;
} CodeGenBinding;

/**
 * @brief one block scope, scopes are linked from inner to outer.
 */
typedef struct CodeGenScope {
    CodeGenBinding *bindings;     // owned list
    size_t id;                    // unique number
    struct CodeGenScope *parent;  // outer scope
} CodeGenScope;

typedef struct CodeGenContext {
    FILE *out;
    ScopeStack *scope_stack;
    size_t label_counter;
    size_t temp_counter;
    size_t scope_counter;
    CodeGenBuffer body;
    CodeGenDefvarList defvars;
    CodeGenScope *scope;
    const ASTNode *current_function;
} CodeGenContext;

void gen_function(CodeGenContext *context, ASTNode *function_node);
void gen_statement(CodeGenContext *context, ASTNode *statement_node);

/**
 * @brief clears the buffer content, but keeps the allocated memory for reuse.
 */
void cg_buffer_clear(CodeGenBuffer *buffer);

/**
 * @brief frees the memory of the buffer and resets it to the empty state.
 */
void cg_buffer_free(CodeGenBuffer *buffer);

/**
 * @brief formats text like printf and appends it to the body of the current function.
 */
void cg_printf(CodeGenContext *context, const char *format, ...);

/**
 * @brief adds a copy of the variable name to the DEFVAR list of the current function.
 */
void cg_defvar_add(CodeGenContext *context, const char *name);

/**
 * @brief creates a new temporary variable LF@%tN and registers it for DEFVAR.
 * @return allocated name of the variable.
 */
char *cg_new_temp(CodeGenContext *context);

/**
 * @brief frees all names in the DEFVAR list, but keeps the array for reuse.
 */
void cg_defvars_clear(CodeGenDefvarList *list);

/**
 * @brief frees the DEFVAR list including all names and resets it to the empty state.
 */
void cg_defvars_free(CodeGenDefvarList *list);

char *gen_expression(CodeGenContext *context, ASTNode *expression_node);

#endif  //  CODEGEN_INTERNAL_H
