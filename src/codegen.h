#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

#include "ast.h"
#include "symtable.h"

void generate_code(ASTNode *program, FILE *out, SymTable *global_scopes, ScopeStack *scope_stack);

#endif