/**
 * @file semantic.h
 *
 * @author Filip Simor (xsimorf00)
 * @date 6.11.2026
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>

#include "ast.h"
#include "symtable.h"
#include "token.h"
/**
 * @brief result of checking whether an actual type can be used
 * where an expected type is required.
 */
typedef enum { TYPE_INCOMPATIBLE, TYPE_COMPATIBLE, TYPE_REQUIRES_INT_TO_DOUBLE } TypeCompatibility;

/**
 * @brief Tracks a function currently being analyzed.
 */
typedef struct SemanticFunctionFrame {
    SymbolData *symbol;
    const struct SemanticFunctionFrame *previous;
} SemanticFunctionFrame;

/**
 * @brief Forward declaration of the internal function call graph.
 */
typedef struct SemanticCallGraph SemanticCallGraph;

/**
 * @brief Stores shared state for semantic analysis.
 */
typedef struct {
    ScopeStack *scopes;
    const ASTNode *program;
    const SemanticFunctionFrame *active_function;
    SemanticCallGraph *call_graph;
} SemanticContext;

/**
 * @brief Returns true for INT and DOUBLE.
 * @return true for INT or DOUBLE, otherwise false.
 */
bool semantic_is_numeric(DataType type);

/**
 * @brief Checks compatibility of resolved concrete types.
 * @param expected Required destination type.
 * @param actual Type of the supplied value.
 * @return Compatibility result, including any required INT-to-DOUBLE conversion.
 */
TypeCompatibility semantic_compatibility(DataType expected, DataType actual);

/**
 * @brief finds a common type for two resolved concrete types.
 * @param[out] result Common type or UNKNOWN if incompatible; NULL causes a false return.
 * @return true if a common type exists, otherwise false.
 */
bool semantic_common_type(DataType left, DataType right, DataType *result);

/**
 * @brief finds a visible symbol, searching from the current scope outwards.
 * @return Borrowed pointer to the visible symbol; reports an error if not found.
 */
SymbolData *semantic_require_symbol(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks whether a name is available in the current scope.
 */
void semantic_check_new_local_name(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks that an assignment target is a mutable variable.
 * @return Borrowed pointer to the mutable variable symbol.
 */
SymbolData *semantic_require_assignment_target(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks assignment type compatibility and reports a type error.
 * @param expected Type of the assignment target.
 * @param actual Type of the assigned value.
 * @return Compatibility result, including any required conversion.
 */
TypeCompatibility semantic_check_assignment_type(DataType expected, DataType actual);

/**
 * @brief Checks binary operand types and determines the result type.
 * @return Result type of the binary operation.
 */
DataType semantic_binary_result_type(TokenType op, DataType left, DataType right);

/**
 * @brief Checks a unary operand and determines the result type.
 * @return Result type of the unary operation.
 */
DataType semantic_unary_result_type(TokenType op, DataType operand);

/**
 * @brief Analyzes an expression and returns its data type.
 */
DataType semantic_analyze_expression(const ASTNode *node, SemanticContext *context);
/**
 * @brief Checks an assignment and returns its type compatibility.
 */
TypeCompatibility semantic_analyze_assignment(const ASTNode *node, SemanticContext *context);
/**
 * @brief Checks a variable definition and registers its symbol.
 * @return Compatibility of the initializer with the variable type.
 */
TypeCompatibility semantic_analyze_var_definition(const ASTNode *node, SemanticContext *context);
/**
 * @brief Analyzes a block and returns its last statement type.
 */
DataType semantic_analyze_block(const ASTNode *node, SemanticContext *context, bool value_required);
/**
 * @brief Analyzes a statement and returns its result type.
 */
DataType semantic_analyze_statement(const ASTNode *node, SemanticContext *context,
                                    bool value_required);
/**
 * @brief Analyzes a body in its own scope and returns its type.
 */
DataType semantic_analyze_body(const ASTNode *node, SemanticContext *context, bool value_required);
/**
 * @brief Checks a while condition and analyzes its body.
 */
void semantic_analyze_while(const ASTNode *node, SemanticContext *context);
/**
 * @brief Checks an if and determines its type when a value is required.
 */
DataType semantic_analyze_if(const ASTNode *node, SemanticContext *context, bool value_required);
/**
 * @brief Checks a for range, iterator, guards and body.
 */
void semantic_analyze_for(const ASTNode *node, SemanticContext *context);
/**
 * @brief Registers a function signature without analyzing its body.
 */
void semantic_register_function(const ASTNode *node, ScopeStack *scopes);
/**
 * @brief Registers all top-level function signatures before body analysis.
 */
void semantic_register_functions(const ASTNode *node, ScopeStack *scopes);
/**
 * @brief Analyzes all function bodies after signature registration.
 * @param context Program and registered symbols; no function analysis may be active.
 */
void semantic_analyze_functions(SemanticContext *context);

/**
 * @brief Checks an explicit return against the enclosing function type.
 * @param context Analysis state identifying the enclosing active function.
 */
void semantic_analyze_return(const ASTNode *node, SemanticContext *context);

/**
 * @brief Initializes symbols, checks the program and returns its entry function.
 * @param program Program AST.
 * @param scopes Empty, zero-initialized stack; caller destroys it after successful use.
 * @return Borrowed pointer to the entry function in the AST.
 */
const ASTNode *semantic_analyze_program(const ASTNode *program, ScopeStack *scopes);

#endif