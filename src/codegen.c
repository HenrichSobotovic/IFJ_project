/**
 * @file codegen.c
 * @brief Code generator.
 * @author Matej Sedliak (xsedlim00)
 * @date 13.11.2026
 */

#include "codegen.h"

#include <stdio.h>

#include "codegen_internal.h"
#include "error.h"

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

    CodeGenContext context = {.out = out, .scope_stack = scope_stack};
    gen_all_functions(&context, program);
}
