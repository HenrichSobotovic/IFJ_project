/**
 * @author  Henrich Sobotovic (xsoboth00)
 * @date    3.10.2026
 * @brief   The header file for symtable, defining the vocabulary
 *          for the compiler's semantic checks and contains initialization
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
    DATA_TYPE_INT = INT,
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
 * @brief Function return-type inference state.
 */
typedef enum { FUNC_STATE_UNRESOLVED, FUNC_STATE_RESOLVING, FUNC_STATE_RESOLVED } FuncState;

/**
 * @brief Result codes for symbol-table operations.
 */
typedef enum { SYM_OK, SYM_DUPLICATE, SYM_ALLOC_ERROR, SYM_INVALID } SymResult;

/**
 * @brief Function-specific data stored in a symbol payload.
 */
typedef struct {
    char **parameter_names;
    DataType *parameter_types;
    size_t parameter_count;
    size_t *list_sizes;
    size_t list_count;
    bool has_parentheses;
    DataType return_type;
    bool return_type_declared;
    FuncState state;
    bool is_extension;
    DataType receiver_type;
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
    SymbolType symbol_type;
    DataType data_type;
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
SymResult symtable_insert(SymTable *table, const char *key, void *value);

/**
 * @brief Finds a value by key.
 * @param table Table to search.
 * @param key Key to search for.
 * @return Stored value, or `NULL` when key is absent or input is invalid.
 */
void *symtable_find(const SymTable *table, const char *key);

/**
 * @brief Returns the canonical type-name string used in mangled extension keys.
 * @param type Data type to stringify.
 * @return Type name string.
 */
const char *datatype_name(DataType type);

/**
 * @brief Builds a mangled extension-method key.
 * @param buf Destination buffer.
 * @param size Buffer size in bytes.
 * @param receiver Receiver type.
 * @param name Method name.
 * @return `true` on success, `false` on invalid input or truncation.
 */
bool symtable_make_ext_key(char *buf, size_t size, DataType receiver, const char *name);

/**
 * @brief Creates a symbol payload with copied function parameter types.
 * @param symbol_type Kind of symbol to create.
 * @param data_type Variable type or function return type.
 * @param is_mutable Mutability for variables, ignored for functions.
 * @param parameter_types Function parameter types, ignored for variables.
 * @param list_sizes Number of parameters in each parameter list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether function return type was explicitly declared.
 * @return Allocated payload, or `NULL` on invalid input or allocation failure.
 */
SymbolData *create_symbol_data(SymbolType symbol_type, DataType data_type, bool is_mutable,
                               const DataType *parameter_types, const size_t *list_sizes,
                               size_t list_count, bool return_type_declared);

/**
 * @brief Creates a symbol payload including copied formal parameter names.
 * @param symbol_type Kind of symbol to create.
 * @param data_type Variable type or function return type.
 * @param is_mutable Mutability for variables, ignored for functions.
 * @param parameter_names Formal names in flattened declaration order.
 * @param parameter_types Formal types in flattened declaration order.
 * @param list_sizes Number of parameters in each list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return Allocated payload, or `NULL` on invalid input or allocation failure.
 */
SymbolData *create_symbol_data_with_names(SymbolType symbol_type, DataType data_type,
                                          bool is_mutable, const char *const *parameter_names,
                                          const DataType *parameter_types, const size_t *list_sizes,
                                          size_t list_count, bool return_type_declared);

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
 * @brief Creates a borrowed view of the global scope.
 * @param source Existing scope stack.
 * @param view Empty destination stack, distinct from source.
 * @return `true` on success, otherwise `false`.
 * @note Do not destroy the view or pop its borrowed global scope.
 */
bool scope_global_view(const ScopeStack *source, ScopeStack *view);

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
SymResult symtable_add_var(ScopeStack *stack, const char *key, DataType data_type, bool is_mutable);

/**
 * @brief Adds function symbol to current scope.
 * @param stack Scope stack receiving the symbol.
 * @param key Function name.
 * @param return_type Function return data type.
 * @param parameter_types Function parameter data types.
 * @param list_sizes Number of parameters in each list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return Result code for the insertion.
 */
SymResult symtable_add_func(ScopeStack *stack, const char *key, DataType return_type,
                            const DataType *parameter_types, const size_t *list_sizes,
                            size_t list_count, bool return_type_declared);

/**
 * @brief Adds function symbol with formal parameter names to the global scope.
 * @param stack Scope stack receiving the symbol.
 * @param key Function name.
 * @param return_type Function return type.
 * @param parameter_names Formal names in flattened declaration order.
 * @param parameter_types Formal types in flattened declaration order.
 * @param list_sizes Number of parameters in each list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return Result code for the insertion.
 */
SymResult symtable_add_func_with_names(ScopeStack *stack, const char *key, DataType return_type,
                                       const char *const *parameter_names,
                                       const DataType *parameter_types, const size_t *list_sizes,
                                       size_t list_count, bool return_type_declared);

/**
 * @brief Adds a method on a receiver type to the global scope.
 * @param stack Scope stack receiving the symbol.
 * @param receiver Receiver data type.
 * @param name Method name.
 * @param return_type Method return type.
 * @param parameter_types Method parameter types.
 * @param list_sizes Number of parameters in each list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return Result code for the insertion.
 */
SymResult symtable_add_ext_method(ScopeStack *stack, DataType receiver, const char *name,
                                  DataType return_type, const DataType *parameter_types,
                                  const size_t *list_sizes, size_t list_count,
                                  bool return_type_declared);

/**
 * @brief Adds a named extension method to the global scope.
 * @param stack Scope stack receiving the symbol.
 * @param receiver Receiver data type.
 * @param name Method name.
 * @param return_type Method return type.
 * @param parameter_names Formal names in flattened declaration order.
 * @param parameter_types Formal types in flattened declaration order.
 * @param list_sizes Number of parameters in each list.
 * @param list_count Number of parameter lists.
 * @param return_type_declared Whether return type was explicitly declared.
 * @return Result code for the insertion.
 */
SymResult symtable_add_ext_method_with_names(ScopeStack *stack, DataType receiver, const char *name,
                                             DataType return_type,
                                             const char *const *parameter_names,
                                             const DataType *parameter_types,
                                             const size_t *list_sizes, size_t list_count,
                                             bool return_type_declared);

/**
 * @brief Finds extension method by receiver and method name.
 * @param stack Scope stack to search.
 * @param receiver Receiver type.
 * @param name Method name.
 * @return Matching function symbol, or `NULL` when absent.
 */
SymbolData *symtable_find_ext_method(const ScopeStack *stack, DataType receiver, const char *name);

/**
 * @brief Updates a function return type and marks it resolved.
 * @param symbol Function symbol to update.
 * @param type New return type.
 * @return `true` when the function was updated, otherwise `false`.
 */
bool symtable_set_return_type(SymbolData *symbol, DataType type);

/**
 * @brief Updates a function state.
 * @param symbol Function symbol to update.
 * @param state New state.
 * @return `true` when the function state was updated, otherwise `false`.
 */
bool symtable_set_func_state(SymbolData *symbol, FuncState state);

/**
 * @brief Initializes the builtins in the global scope.
 * @param stack Scope stack to populate.
 * @return `true` when all builtins were inserted, otherwise `false`.
 */
bool symtable_init_builtins(ScopeStack *stack);

/**
 * @brief Finds symbol in the current scope only.
 * @param stack Scope stack to search.
 * @param key Symbol name.
 * @return Matching symbol payload, or `NULL` when absent or input is invalid.
 */
SymbolData *symtable_find_current(const ScopeStack *stack, const char *key);

/**
 * @brief Finds symbol using local-to-global shadowing order.
 * @param stack Scope stack to search.
 * @param key Symbol name.
 * @return First matching symbol payload, or `NULL` when absent or input is invalid.
 */
SymbolData *symtable_find_symbol(const ScopeStack *stack, const char *key);

#endif
