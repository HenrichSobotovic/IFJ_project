/**
 * @file codegen.h
 * @brief Code generator header file.
 * @author Ondrej Pomietlo (xpomieo00), Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

#include "ast.h"
#include "symtable.h"

void generate_code(ASTNode *program, FILE *out, SymTable *global_scopes, ScopeStack *scope_stack);

#endif