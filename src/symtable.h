/**
 * @author  Henrich Sobotovic (xsoboth00)
 * @date    10.3.2026
 * @brief   The header file for symtable, defining the vocabulary
 *          for the compiler's semantic checks and contains inicialization 
 *          of functions. 
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Data types supported by IFJ26 symbols.
 */
typedef enum {
    INT,
    DOUBLE,
    STRING,
    DATA_TYPE_INT    = INT,
    DATA_TYPE_DOUBLE = DOUBLE,
    DATA_TYPE_STRING = STRING,
    UNIT,
    ANY,
    BOOLEAN,
    UNKNOWN
} DataType;

/**
 * @brief Kinds of symbols stored in a symbol table.
 */
typedef enum {
    VARIABLE,
    FUNCTION,
    SYMBOL_VARIABLE = VARIABLE,
    SYMBOL_FUNCTION = FUNCTION
} SymbolType;

/**
 * @brief Function-specific data stored in a symbol payload.
 */
typedef struct {
    DataType    *parameter_types;
    size_t      parameter_count;
    DataType    return_type;
    bool        return_type_declared;
} FunctionData;

/**
 * @brief Variable-specific data stored in a symbol payload.
 */
typedef struct {
    bool is_mutable;
} VariableData;

/**
 * @brief Semantic data associated with one symbol table entry.
 */
typedef struct {
    SymbolType  symbol_type;
    DataType    data_type;
    union {
        FunctionData function;
        VariableData variable;
    } details;
} SymbolData;

/**
 * @brief Node of an AVL binary search tree.
 */
typedef struct SymTableNode SymTableNode;

/**
 * @brief Callback used to release values owned by a symbol table.
 */
typedef void (*SymTableValueDestructor)(void *value);

/**
 * @brief Generic AVL symbol table.
 */
typedef struct SymTable SymTable;

/**
 * @brief Scope entry in the scope management stack.
 */
typedef struct ScopeNode ScopeNode;

/**
 * @brief Stack of nested symbol table scopes.
 */
typedef struct {
    ScopeNode *top;
} ScopeStack;

/**
 * @brief Initializes an empty symbol table.
 * @param table Table to initialize.
 * @param value_destructor Callback used to release stored values.
 * @return `true` when table is initialized, otherwise `false`.
 */
bool symtable_init(SymTable *table, SymTableValueDestructor value_destructor);

/**
 * @brief Recursively releases table nodes, keys, and values.
 * @param table Table to destroy. `NULL` is accepted.
 */
void symtable_destroy(SymTable *table);

/**
 * @brief Inserts a value under a duplicated key.
 * @param table Table receiving the value.
 * @param key Non-`NULL` key to duplicate.
 * @param value Value stored in the new node.
 * @return `true` on insertion, `false` for invalid input, allocation failure, or duplicate key.
 */
bool symtable_insert(SymTable *table, const char *key, void *value);

/**
 * @brief Finds a value by key.
 * @param table Table to search.
 * @param key Key to search for.
 * @return Stored value, or `NULL` when key is absent or input is invalid.
 */
void *symtable_find(const SymTable *table, const char *key);

/**
 * @brief Creates a symbol payload with copied function parameter types.
 * @param symbol_type Kind of symbol to create.
 * @param data_type Variable type or function return type.
 * @param is_mutable Mutability for variables, ignored for functions.
 * @param parameter_types Function parameter types, ignored for variables.
 * @param parameter_count Number of function parameter types.
 * @param return_type_declared Whether function return type was explicitly declared.
 * @return Allocated payload, or `NULL` on invalid input or allocation failure.
 */
SymbolData *create_symbol_data(SymbolType symbol_type, DataType data_type, bool is_mutable,
                               const DataType *parameter_types, size_t parameter_count,
                               bool return_type_declared);

/**
 * @brief Releases a symbol payload and its copied parameter type array.
 * @param value Symbol payload to release. `NULL` is accepted.
 */
void free_symbol_data(void *value);

/**
 * @brief Initializes a scope stack with an empty global scope.
 * @param stack Stack to initialize.
 * @return `true` on success, otherwise `false`.
 */
bool scope_init(ScopeStack *stack);

/**
 * @brief Pushes an empty local scope onto the stack.
 * @param stack Stack receiving the new scope.
 * @return `true` on success, otherwise `false`.
 */
bool scope_push(ScopeStack *stack);

/**
 * @brief Destroys current scope and removes it from the stack.
 * @param stack Stack whose current scope is removed.
 * @return `true` when a scope was removed, otherwise `false`.
 */
bool scope_pop(ScopeStack *stack);

/**
 * @brief Destroys every scope and resets the stack.
 * @param stack Stack to destroy. `NULL` is accepted.
 */
void scope_destroy(ScopeStack *stack);

/**
 * @brief Adds variable symbol to current scope.
 * @param stack Scope stack receiving the symbol.
 * @param key Symbol name.
 * @param data_type Variable data type.
 * @param is_mutable Whether variable can be modified.
 * @return `true` on success, `false` for duplicate, invalid input, or allocation failure.
 */
bool symtable_add_var(ScopeStack *stack, const char *key, DataType data_type, bool is_mutable);

/**
 * @brief Adds function symbol to current scope.
 * @param stack Scope stack receiving the symbol.
 * @param key Function name.
 * @param return_type Function return data type.
 * @param parameter_types Function parameter data types.
 * @param parameter_count Number of function parameters.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return `true` on success, `false` for duplicate, invalid input, or allocation failure.
 */
bool symtable_add_func(ScopeStack *stack, const char *key, DataType return_type,
                       const DataType *parameter_types, size_t parameter_count,
                       bool return_type_declared);

/**
 * @brief Finds symbol using local-to-global shadowing order.
 * @param stack Scope stack to search.
 * @param key Symbol name.
 * @return First matching symbol payload, or `NULL` when absent or input is invalid.
 */
SymbolData *symtable_find_symbol(const ScopeStack *stack, const char *key);

#endif
