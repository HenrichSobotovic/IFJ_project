/**
* @file semantic.h
 *
 * @author Filip Simor (xsimorf00)
 * @date 6.11.2026
 */


#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>

#include "symtable.h"

#include "token.h"

/**
 * @brief result of checking whether an actual type can be used
 * where an expected type is required.
 */
typedef enum { TYPE_INCOMPATIBLE, TYPE_COMPATIBLE, TYPE_REQUIRES_INT_TO_DOUBLE } TypeCompatibility;

/**
 * @brief Returns true for INT and DOUBLE.
 */
bool semantic_is_numeric(DataType type);

/**
 * @brief Checks compatibility of resolved concrete types.
 */
TypeCompatibility semantic_compatibility(DataType expected, DataType actual);

/**
 * @brief finds a common type for two resolved concrete types.
 * @return true on success and writes the type to *result.
 */
bool semantic_common_type(DataType left, DataType right, DataType *result);

/**
 * @brief finds a visible symbol, searching from the current scope outwards.
 * @return pointer is borrowed from the symbol table.
 */
SymbolData *semantic_require_symbol(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks whether a name is available in the current scope.
 */
void semantic_check_new_local_name(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks that an assignment target is a mutable variable.
 * @return Borrowed pointer to the variable symbol.
 */
SymbolData *semantic_require_assignment_target(const ScopeStack *scopes, const char *name);

/**
 * @brief Checks assignment type compatibility and reports a type error.
 * @return Compatibility result, including any required conversion.
 */
TypeCompatibility semantic_check_assignment_type(DataType expected, DataType actual);

/**
 * @brief Checks binary operand types and determines the result type.
 * @return Result type of the operation.
 */
DataType semantic_binary_result_type(TokenType op, DataType left, DataType right);
#endif