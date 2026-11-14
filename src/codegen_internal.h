#ifndef CODEGEN_INTERNAL_H
#define CODEGEN_INTERNAL_H
#define CG_OPERAND_BUFFER_SIZE 64

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "symtable.h"

typedef struct CodeGenContext {
    FILE *out;
    ScopeStack *scope_stack;
    size_t label_counter;
    size_t temp_counter;
} CodeGenContext;
void gen_function(CodeGenContext *context, ASTNode *function_node);
void gen_statement(CodeGenContext *context, ASTNode *statement_node);

void cg_printf(CodeGenContext *context, const char *fmt, ...);
char *cg_new_temp(CodeGenContext *context);
size_t cg_next_label(CodeGenContext *context);
const char *cg_lookup_var(const CodeGenContext *context, const char *name, DataType *out_type);
DataType cg_expr_type(const CodeGenContext *context, const ASTNode *expr);

char *gen_expression(CodeGenContext *context, ASTNode *expression_node);

#endif  //  CODEGEN_INTERNAL_H
