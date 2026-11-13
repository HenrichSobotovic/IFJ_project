#ifndef CODEGEN_INTERNAL_H
#define CODEGEN_INTERNAL_H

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
void cg_gen_function(CodeGenContext *context, ASTNode *function_node);
void cg_gen_statement(CodeGenContext *context, ASTNode *statement_node);

void cg_gen_expression(CodeGenContext *context, ASTNode *expression_node);

#endif  //  CODEGEN_INTERNAL_H
