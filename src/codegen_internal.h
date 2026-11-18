/**
 * @file codegen_internal.h
 * @brief Codegen - internal header file.
 * @author Ondrej Pomietlo (xpomieo00), Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#ifndef CODEGEN_INTERNAL_H
#define CODEGEN_INTERNAL_H
#define CG_OPERAND_BUFFER_SIZE 64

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
    char *function_label;
    const ASTNode *program;
} CodeGenContext;

/**
 * @brief generates the code of one function definition.
 * The body is generated into the buffer first, then the function is emitted with all
 * DEFVARs at its start, so no variable is defined twice inside a loop.
 */
void gen_function(CodeGenContext *context, ASTNode *function_node);

/**
 * @brief generates the code of one statement into the body buffer of the current function.
 */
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

/**
 * @brief opens a new block scope with a unique id, the current scope becomes its parent.
 */
void cg_scope_push(CodeGenContext *context);

/**
 * @brief closes the current scope, frees all its bindings and returns to the parent scope.
 * DEFVAR names stay in the DEFVAR list, the variables only stop being visible by name.
 */
void cg_scope_pop(CodeGenContext *context);

/**
 * @brief declares a variable in the current scope under the mangled name LF@v$<id>_<name>
 * and registers it for DEFVAR.
 * @return frame name of the variable, owned by the scope, the caller must not free it.
 */
const char *cg_bind_var(CodeGenContext *context, const char *name, DataType type);

/**
 * @brief finds the variable by its source name, from the current scope to the outer ones.
 * @return binding with the frame name and type of the variable.
 */
const CodeGenBinding *cg_lookup_var(const CodeGenContext *context, const char *name);

/**
 * @brief formats a string like sprintf into newly allocated memory.
 * @return allocated string.
 */
char *cg_format(const char *format, ...);

/**
 * @brief returns a new unique id for the labels of one construct.
 */
size_t cg_next_label(CodeGenContext *context);

/**
 * @brief ends the compilation with internal error 99 if the pointer is NULL.
 */
void not_null_check(const void *ptr);

/**
 * @brief checks whether the node is an expression or a call that has a value.
 */
bool cg_is_value_node(const ASTNode *node);

/**
 * @brief generates a call of a user function or an extension method.
 * The receiver and the arguments are evaluated first, then they are passed in a new TF.
 * @return allocated operand with the result.
 */
char *cg_gen_call(CodeGenContext *context, ASTNode *call_node);

/**
 * @brief converts the value of the expression to a string like the builtin toStr.
 * Int and Double are converted, String is copied, Unit gives "()", Boolean "true" or "false".
 * @return allocated temporary with the string.
 */
char *cg_gen_to_str(CodeGenContext *context, ASTNode *argument);

/**
 * @brief prints the builtin subroutines once after all functions.
 */
void cg_emit_builtin_subroutines(FILE *out);

/**
 * @brief generates a builtin function directly into the function body.
 * Builtins with a loop are called as subroutines printed by cg_emit_builtin_subroutines.
 * @return allocated operand with the result or NULL if the call is not a builtin function.
 */
char *cg_gen_builtin(CodeGenContext *context, ASTNode *call_node);

/**
 * @brief copies a bound variable operand into a new temporary so later mutations cannot alter it.
 * Literals and existing temporaries are returned unchanged.
 */
char *cg_snapshot_var(CodeGenContext *context, char *operand);
/**
 * @brief generates an expression and returns an operand with its value.
 * @param expression_node the expression to generate.
 * @param context the code generation context.
 * @return allocated operand with the result.
 */
char *gen_expression(CodeGenContext *context, ASTNode *expression_node);

/**
 * @brief generates an if whose branch results are stored into dst.
 * Int result is converted to Double when target_type is Double, a branch ending with
 * a non_value statement stores nil@nil, a branch ending with return stores nothing.
 */
void cg_gen_if_to_dst(CodeGenContext *context, ASTNode *if_node, const char *dst,
                      DataType target_type);

#endif  //  CODEGEN_INTERNAL_H
