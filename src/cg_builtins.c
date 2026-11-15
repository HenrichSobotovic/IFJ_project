/**
 * @file cg_builtins.c
 * @brief Code generator for builtins.
 * @author Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#include <stdio.h>

#include "codegen.h"
#include "codegen_internal.h"
cg_try_emit_builtin(CodeGenContext *context, const char *name, const ASTNode *arg_lists,
                    const char *dst_var) {
    return false;
};