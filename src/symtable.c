/**
 * @file symtable.c
 * @brief Implementation of the symbol table and scope management.
 *
 * @author Henrich Sobotovic (xsoboth00)
 * @date 3.10.2026
 */

#include "symtable.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Node of an AVL binary search tree.
 */
struct SymTableNode {
    char *key;
    void *value;
    struct SymTableNode *left;
    struct SymTableNode *right;
    int height;
};

/**
 * @brief Generic AVL symbol table.
 */
struct SymTable {
    SymTableNode *root;
    SymTableValueDestructor value_destructor;
};

/**
 * @brief One scope entry in the scope-management stack.
 */
struct ScopeNode {
    SymTable *table;
    struct ScopeNode *next;
};

/**
 * @brief Returns node height, treating an empty subtree as height zero.
 * @param node Node whose height is queried.
 * @return Node height or zero for `NULL`.
 */
static int node_height(const SymTableNode *node) {
    if (node == NULL) {
        return 0;
    }
    return node->height;
}

/**
 * @brief Returns larger of two integer values.
 * @param first First value.
 * @param second Second value.
 * @return Larger value.
 */
static int max_int(int first, int second) {
    if (first > second) {
        return first;
    }
    return second;
}

/**
 * @brief Updates cached height of one node.
 * @param node Node to update.
 */
static void update_height(SymTableNode *node) {
    node->height = 1 + max_int(node_height(node->left), node_height(node->right));
}

/**
 * @brief Rotates subtree right.
 * @param node Subtree root.
 * @return New subtree root.
 */
static SymTableNode *rotate_right(SymTableNode *node) {
    SymTableNode *new_root = node->left;
    SymTableNode *transferred_subtree = new_root->right;

    new_root->right = node;
    node->left = transferred_subtree;
    update_height(node);
    update_height(new_root);
    return new_root;
}

/**
 * @brief Rotates subtree left.
 * @param node Subtree root.
 * @return New subtree root.
 */
static SymTableNode *rotate_left(SymTableNode *node) {
    SymTableNode *new_root = node->right;
    SymTableNode *transferred_subtree = new_root->left;

    new_root->left = node;
    node->right = transferred_subtree;
    update_height(node);
    update_height(new_root);
    return new_root;
}

/**
 * @brief Restores AVL balance for one node.
 * @param node Node to balance.
 * @return Balanced subtree root.
 */
static SymTableNode *balance_node(SymTableNode *node) {
    int balance_factor = node_height(node->left) - node_height(node->right);

    if (balance_factor > 1) {
        if (node_height(node->left->left) < node_height(node->left->right)) {
            node->left = rotate_left(node->left);
        }
        return rotate_right(node);
    }
    if (balance_factor < -1) {
        if (node_height(node->right->right) < node_height(node->right->left)) {
            node->right = rotate_right(node->right);
        }
        return rotate_left(node);
    }
    return node;
}

/**
 * @brief Duplicates a C string using allocation.
 * @param source String to duplicate.
 * @return Allocated copy, or `NULL` on allocation failure.
 */
static char *duplicate_string(const char *source) {
    size_t length = strlen(source) + 1;
    char *copy = malloc(length);

    if (copy != NULL) {
        memcpy(copy, source, length);
    }
    return copy;
}

/**
 * @brief Inserts node recursively into an AVL subtree.
 * @param node Current subtree root.
 * @param new_node Node to insert.
 * @param inserted Set to `true` only when insertion succeeds.
 * @return Updated subtree root.
 */
static SymTableNode *insert_node(SymTableNode *node, SymTableNode *new_node, bool *inserted) {
    int comparison;

    if (node == NULL) {
        *inserted = true;
        return new_node;
    }

    comparison = strcmp(new_node->key, node->key);
    if (comparison == 0) {
        return node;
    }

    // first string is less than the second string
    if (comparison < 0) {
        node->left = insert_node(node->left, new_node, inserted);
    } else {
        node->right = insert_node(node->right, new_node, inserted);
    }
    if (!*inserted) {
        return node;
    }

    update_height(node);
    return balance_node(node);
}

/**
 * @brief Recursively releases one subtree.
 * @param node Subtree root.
 * @param value_destructor Callback used to release node values.
 */
static void destroy_nodes(SymTableNode *node, SymTableValueDestructor value_destructor) {
    if (node == NULL) {
        return;
    }
    destroy_nodes(node->left, value_destructor);
    destroy_nodes(node->right, value_destructor);
    if (value_destructor != NULL) {
        value_destructor(node->value);
    }
    free(node->key);
    free(node);
}

bool symtable_init(SymTable *table, SymTableValueDestructor value_destructor) {
    if (table == NULL) {
        return false;
    }
    table->root = NULL;
    table->value_destructor = value_destructor;
    return true;
}

void symtable_destroy(SymTable *table) {
    if (table == NULL) {
        return;
    }
    destroy_nodes(table->root, table->value_destructor);
    table->root = NULL;
    table->value_destructor = NULL;
}

SymResult symtable_insert(SymTable *table, const char *key, void *value) {
    SymTableNode *new_node;
    bool inserted = false;

    if (table == NULL || key == NULL) {
        return SYM_INVALID;
    }

    new_node = malloc(sizeof(*new_node));
    if (new_node == NULL) {
        return SYM_ALLOC_ERROR;
    }

    new_node->key = duplicate_string(key);
    if (new_node->key == NULL) {
        free(new_node);
        return SYM_ALLOC_ERROR;
    }

    new_node->value = value;
    new_node->left = NULL;
    new_node->right = NULL;
    new_node->height = 1;
    table->root = insert_node(table->root, new_node, &inserted);

    if (!inserted) {
        free(new_node->key);
        free(new_node);
        return SYM_DUPLICATE;
    }
    return SYM_OK;
}

void *symtable_find(const SymTable *table, const char *key) {
    const SymTableNode *node;
    int comparison;

    if (table == NULL || key == NULL) {
        return NULL;
    }

    node = table->root;

    while (node != NULL) {
        comparison = strcmp(key, node->key);

        if (comparison == 0) {
            return node->value;
        }
        if (comparison < 0) {
            node = node->left;
        } else {
            node = node->right;
        }
    }
    return NULL;
}

const char *datatype_name(DataType type) {
    switch (type) {
        case INT:
            return "Int";
        case DOUBLE:
            return "Double";
        case STRING:
            return "String";
        case UNIT:
            return "Unit";
        case ANY:
            return "Any";
        case BOOLEAN:
            return "Boolean";
        case UNKNOWN:
            return "Unknown";
        default:
            return "Unknown";
    }
}

bool symtable_make_ext_key(char *buf, size_t size, DataType receiver, const char *name) {
    int written;

    if (buf == NULL || name == NULL || size == 0) {
        return false;
    }

    written = snprintf(buf, size, "%s.%s", datatype_name(receiver), name);
    if (written < 0 || (size_t)written >= size) {
        return false;
    }
    return true;
}

/**
 * @brief Allocates a complete mangled extension-method key.
 * @param receiver Receiver type.
 * @param name Method name.
 * @return Allocated key, or `NULL` on invalid input or allocation failure.
 */
static char *make_ext_key_alloc(DataType receiver, const char *name) {
    const char *type_name;
    size_t type_length;
    size_t name_length;
    size_t total_length;
    char *key;

    if (name == NULL) {
        return NULL;
    }
    type_name = datatype_name(receiver);
    type_length = strlen(type_name);
    name_length = strlen(name);
    // Check for potential overflow in size calculation
    if (name_length > SIZE_MAX - 2 || type_length > SIZE_MAX - name_length - 2) {
        return NULL;
    }
    // Calculate total length including dot and null terminator
    total_length = type_length + name_length + 2;
    key = malloc(total_length);
    if (key == NULL) {
        return NULL;
    }
    if (snprintf(key, total_length, "%s.%s", type_name, name) < 0) {
        free(key);
        return NULL;
    }
    return key;
}

SymbolData *create_symbol_data_with_names(SymbolType symbol_type, DataType data_type,
                                          bool is_mutable, const char *const *parameter_names,
                                          const DataType *parameter_types, const size_t *list_sizes,
                                          size_t list_count, bool return_type_declared) {
    SymbolData *symbol_data;
    // variable to hold the total number of parameters across all lists
    size_t total = 0;
    size_t index;

    if (symbol_type != VARIABLE && symbol_type != FUNCTION) {
        return NULL;
    }
    if (symbol_type == FUNCTION) {
        if (list_count > 0 && list_sizes == NULL) {
            return NULL;
        }
        for (index = 0; index < list_count; index++) {
            if (SIZE_MAX - total < list_sizes[index]) {
                return NULL;
            }
            total += list_sizes[index];
        }
        if (total > 0 && parameter_types == NULL) {
            return NULL;
        }
    }

    symbol_data = calloc(1, sizeof(*symbol_data));
    if (symbol_data == NULL) {
        return NULL;
    }

    // Set the basic properties that both variables and functions share
    symbol_data->symbol_type = symbol_type;
    symbol_data->data_type = data_type;

    if (symbol_type == VARIABLE) {
        symbol_data->details.variable.is_mutable = is_mutable;
        return symbol_data;
    }

    symbol_data->details.function.parameter_count = total;
    symbol_data->details.function.list_count = list_count;
    symbol_data->details.function.has_parentheses = list_count > 0;
    symbol_data->details.function.return_type = data_type;
    symbol_data->details.function.return_type_declared = return_type_declared;
    if (return_type_declared) {
        symbol_data->details.function.state = FUNC_STATE_RESOLVED;
    } else {
        symbol_data->details.function.state = FUNC_STATE_UNRESOLVED;
    };
    // Default to false; will be set to true for extension methods
    symbol_data->details.function.is_extension = false;
    symbol_data->details.function.receiver_type = UNKNOWN;

    if (list_count > 0) {
        symbol_data->details.function.list_sizes = malloc(list_count * sizeof(*list_sizes));
        if (symbol_data->details.function.list_sizes == NULL) {
            free(symbol_data);
            return NULL;
        }
        memcpy(symbol_data->details.function.list_sizes, list_sizes,
               list_count * sizeof(*list_sizes));
    }

    if (total > 0) {
        if (parameter_names != NULL) {
            symbol_data->details.function.parameter_names = calloc(total, sizeof(char *));
            if (symbol_data->details.function.parameter_names == NULL) {
                free(symbol_data->details.function.list_sizes);
                free(symbol_data);
                return NULL;
            }
        }
        symbol_data->details.function.parameter_types = malloc(total * sizeof(*parameter_types));
        if (symbol_data->details.function.parameter_types == NULL) {
            free(symbol_data->details.function.parameter_names);
            free(symbol_data->details.function.list_sizes);
            free(symbol_data);
            return NULL;
        }
        if (parameter_names != NULL) {
            for (index = 0; index < total; index++) {
                if (parameter_names[index] != NULL) {
                    symbol_data->details.function.parameter_names[index] =
                        duplicate_string(parameter_names[index]);
                }
                if (parameter_names[index] == NULL ||
                    symbol_data->details.function.parameter_names[index] == NULL) {
                    while (index > 0) {
                        index--;
                        free(symbol_data->details.function.parameter_names[index]);
                    }
                    free(symbol_data->details.function.parameter_names);
                    free(symbol_data->details.function.parameter_types);
                    free(symbol_data->details.function.list_sizes);
                    free(symbol_data);
                    return NULL;
                }
            }
        }
        memcpy(symbol_data->details.function.parameter_types, parameter_types,
               total * sizeof(*parameter_types));
    }
    return symbol_data;
}

SymbolData *create_symbol_data(SymbolType symbol_type, DataType data_type, bool is_mutable,
                               const DataType *parameter_types, const size_t *list_sizes,
                               size_t list_count, bool return_type_declared) {
    return create_symbol_data_with_names(symbol_type, data_type, is_mutable, NULL, parameter_types,
                                         list_sizes, list_count, return_type_declared);
}

void free_symbol_data(void *value) {
    SymbolData *symbol_data = value;

    if (symbol_data == NULL) {
        return;
    }
    if (symbol_data->symbol_type == FUNCTION) {
        if (symbol_data->details.function.parameter_names != NULL) {
            for (size_t index = 0; index < symbol_data->details.function.parameter_count; index++) {
                free(symbol_data->details.function.parameter_names[index]);
            }
        }
        free(symbol_data->details.function.parameter_names);
        free(symbol_data->details.function.parameter_types);
        free(symbol_data->details.function.list_sizes);
    }
    free(symbol_data);
}

bool scope_init(ScopeStack *stack) {
    if (stack == NULL) {
        return false;
    }
    stack->top = NULL;
    return scope_push(stack);
}

/**
 * @brief Creates a borrowed view of the global scope.
 */
bool scope_global_view(const ScopeStack *source, ScopeStack *view) {
    if (source == NULL || source->top == NULL || view == NULL || source == view ||
        view->top != NULL) {
        return false;
    }

    ScopeNode *global = source->top;

    while (global->next != NULL) {
        global = global->next;
    }

    view->top = global;
    return true;
}

bool scope_push(ScopeStack *stack) {
    ScopeNode *scope_node;

    if (stack == NULL) {
        return false;
    }

    scope_node = malloc(sizeof(*scope_node));

    if (scope_node == NULL) {
        return false;
    }

    scope_node->table = malloc(sizeof(*scope_node->table));

    if (scope_node->table == NULL) {
        free(scope_node);
        return false;
    }
    if (!symtable_init(scope_node->table, free_symbol_data)) {
        free(scope_node->table);
        free(scope_node);
        return false;
    }
    scope_node->next = stack->top;
    stack->top = scope_node;
    return true;
}

bool scope_pop(ScopeStack *stack) {
    ScopeNode *scope_node;

    if (stack == NULL || stack->top == NULL) {
        return false;
    }
    scope_node = stack->top;
    stack->top = scope_node->next;
    symtable_destroy(scope_node->table);
    free(scope_node->table);
    free(scope_node);
    return true;
}

void scope_destroy(ScopeStack *stack) {
    if (stack == NULL) {
        return;
    }
    while (stack->top != NULL) {
        scope_pop(stack);
    }
}

SymResult symtable_add_var(ScopeStack *stack, const char *key, DataType data_type,
                           bool is_mutable) {
    SymbolData *symbol_data;
    SymResult result;

    if (stack == NULL || stack->top == NULL || key == NULL) {
        return SYM_INVALID;
    }

    symbol_data = create_symbol_data(VARIABLE, data_type, is_mutable, NULL, NULL, 0, false);
    if (symbol_data == NULL) {
        return SYM_ALLOC_ERROR;
    }

    result = symtable_insert(stack->top->table, key, symbol_data);
    if (result != SYM_OK) {
        free_symbol_data(symbol_data);
    }
    return result;
}

SymResult symtable_add_func(ScopeStack *stack, const char *key, DataType return_type,
                            const DataType *parameter_types, const size_t *list_sizes,
                            size_t list_count, bool return_type_declared) {
    return symtable_add_func_with_names(stack, key, return_type, NULL, parameter_types, list_sizes,
                                        list_count, return_type_declared);
}

SymResult symtable_add_func_with_names(ScopeStack *stack, const char *key, DataType return_type,
                                       const char *const *parameter_names,
                                       const DataType *parameter_types, const size_t *list_sizes,
                                       size_t list_count, bool return_type_declared) {
    SymbolData *symbol_data;
    ScopeNode *global_scope;
    SymResult result;

    if (stack == NULL || stack->top == NULL || key == NULL) {
        return SYM_INVALID;
    }
    if (list_count > 0 && list_sizes == NULL) {
        return SYM_INVALID;
    }
    global_scope = stack->top;
    while (global_scope->next != NULL) {
        global_scope = global_scope->next;
    }

    symbol_data = create_symbol_data_with_names(FUNCTION, return_type, false, parameter_names,
                                                parameter_types, list_sizes, list_count,
                                                return_type_declared);
    if (symbol_data == NULL) {
        return SYM_ALLOC_ERROR;
    }

    result = symtable_insert(global_scope->table, key, symbol_data);
    if (result != SYM_OK) {
        free_symbol_data(symbol_data);
    }
    return result;
}

SymResult symtable_add_ext_method(ScopeStack *stack, DataType receiver, const char *name,
                                  DataType return_type, const DataType *parameter_types,
                                  const size_t *list_sizes, size_t list_count,
                                  bool return_type_declared) {
    return symtable_add_ext_method_with_names(stack, receiver, name, return_type, NULL,
                                              parameter_types, list_sizes, list_count,
                                              return_type_declared);
}

SymResult symtable_add_ext_method_with_names(ScopeStack *stack, DataType receiver, const char *name,
                                             DataType return_type,
                                             const char *const *parameter_names,
                                             const DataType *parameter_types,
                                             const size_t *list_sizes, size_t list_count,
                                             bool return_type_declared) {
    SymbolData *symbol_data;
    ScopeNode *global_scope;
    SymResult result;
    char *key;

    if (stack == NULL || stack->top == NULL || name == NULL) {
        return SYM_INVALID;
    }
    if (list_count > 0 && list_sizes == NULL) {
        return SYM_INVALID;
    }
    key = make_ext_key_alloc(receiver, name);
    if (key == NULL) {
        return SYM_ALLOC_ERROR;
    }

    global_scope = stack->top;
    while (global_scope->next != NULL) {
        global_scope = global_scope->next;
    }

    symbol_data = create_symbol_data_with_names(FUNCTION, return_type, false, parameter_names,
                                                parameter_types, list_sizes, list_count,
                                                return_type_declared);
    if (symbol_data == NULL) {
        free(key);
        return SYM_ALLOC_ERROR;
    }

    symbol_data->details.function.is_extension = true;
    symbol_data->details.function.receiver_type = receiver;

    result = symtable_insert(global_scope->table, key, symbol_data);
    free(key);
    if (result != SYM_OK) {
        free_symbol_data(symbol_data);
    }
    return result;
}

SymbolData *symtable_find_ext_method(const ScopeStack *stack, DataType receiver, const char *name) {
    const ScopeNode *scope_node;
    char *key;
    SymbolData *symbol_data;

    if (stack == NULL || name == NULL) {
        return NULL;
    }

    key = make_ext_key_alloc(receiver, name);
    if (key == NULL) {
        return NULL;
    }
    scope_node = stack->top;
    while (scope_node != NULL) {
        symbol_data = symtable_find(scope_node->table, key);
        if (symbol_data != NULL) {
            free(key);
            return symbol_data;
        }
        scope_node = scope_node->next;
    }
    free(key);

    if (receiver == ANY) {
        return NULL;
    }
    key = make_ext_key_alloc(ANY, name);
    if (key == NULL) {
        return NULL;
    }
    scope_node = stack->top;
    while (scope_node != NULL) {
        symbol_data = symtable_find(scope_node->table, key);
        if (symbol_data != NULL) {
            free(key);
            return symbol_data;
        }
        scope_node = scope_node->next;
    }
    free(key);
    return NULL;
}

bool symtable_set_return_type(SymbolData *symbol, DataType type) {
    if (symbol == NULL || symbol->symbol_type != FUNCTION) {
        return false;
    }

    symbol->data_type = type;
    symbol->details.function.return_type = type;
    symbol->details.function.state = FUNC_STATE_RESOLVED;
    return true;
}

bool symtable_set_func_state(SymbolData *symbol, FuncState state) {
    if (symbol == NULL || symbol->symbol_type != FUNCTION) {
        return false;
    }
    symbol->details.function.state = state;
    return true;
}

bool symtable_init_builtins(ScopeStack *stack) {
    static const DataType print_params[] = {ANY};
    static const size_t print_list_sizes[] = {1};
    static const DataType to_str_params[] = {ANY};
    static const size_t to_str_list_sizes[] = {1};
    static const DataType to_int_params[] = {DOUBLE};
    static const size_t to_int_list_sizes[] = {1};
    static const DataType str_length_params[] = {STRING};
    static const size_t str_length_list_sizes[] = {1};
    static const DataType sub_str_params[] = {STRING, INT, INT};
    static const size_t sub_str_list_sizes[] = {3};
    static const DataType ord_params[] = {STRING, INT};
    static const size_t ord_list_sizes[] = {2};
    static const DataType chr_params[] = {INT};
    static const size_t chr_list_sizes[] = {1};
    static const size_t empty_list[] = {0};
    SymResult result;

    if (stack == NULL || stack->top == NULL) {
        return false;
    }

    result = symtable_add_func(stack, "print", UNIT, print_params, print_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "readLine", STRING, NULL, empty_list, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "readInt", INT, NULL, empty_list, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "readDouble", DOUBLE, NULL, empty_list, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "readBoolean", BOOLEAN, NULL, empty_list, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "toStr", STRING, to_str_params, to_str_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "toInt", INT, to_int_params, to_int_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "strLength", INT, str_length_params, str_length_list_sizes, 1,
                               true);
    if (result != SYM_OK) {
        return false;
    }
    result =
        symtable_add_func(stack, "subStr", STRING, sub_str_params, sub_str_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "ord", INT, ord_params, ord_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_func(stack, "chr", STRING, chr_params, chr_list_sizes, 1, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_ext_method(stack, ANY, "toString", STRING, NULL, NULL, 0, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_ext_method(stack, DOUBLE, "toInt", INT, NULL, NULL, 0, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_ext_method(stack, DOUBLE, "floor", DOUBLE, NULL, NULL, 0, true);
    if (result != SYM_OK) {
        return false;
    }
    result = symtable_add_ext_method(stack, STRING, "length", INT, NULL, NULL, 0, true);
    return result == SYM_OK;
}

SymbolData *symtable_find_current(const ScopeStack *stack, const char *key) {
    if (stack == NULL || stack->top == NULL || key == NULL) {
        return NULL;
    }
    return symtable_find(stack->top->table, key);
}

SymbolData *symtable_find_symbol(const ScopeStack *stack, const char *key) {
    const ScopeNode *scope_node;
    SymbolData *symbol_data;

    if (stack == NULL || key == NULL) {
        return NULL;
    }
    scope_node = stack->top;
    while (scope_node != NULL) {
        symbol_data = symtable_find(scope_node->table, key);
        if (symbol_data != NULL) {
            return symbol_data;
        }
        scope_node = scope_node->next;
    }
    return NULL;
}
