/**
 * @author  Henrich Sobotovic (xsoboth00)
 * @date    10.3.2026
 * @brief   The configuration file for symtable, containing the implementation of the symbol table 
 *          and scope management.
 */

#include "symtable.h"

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

bool symtable_insert(SymTable *table, const char *key, void *value) {
    SymTableNode *new_node;
    bool inserted = false;

    if (table == NULL || key == NULL) {
        return false;
    }

    new_node = malloc(sizeof(*new_node));

    if (new_node == NULL) {
        return false;
    }

    new_node->key = duplicate_string(key);

    if (new_node->key == NULL) {
        free(new_node);
        return false;
    }

    new_node->value = value;
    new_node->left = NULL;
    new_node->right = NULL;
    new_node->height = 1;
    table->root = insert_node(table->root, new_node, &inserted);

    if (!inserted) {
        free(new_node->key);
        free(new_node);
    }
    return inserted;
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

SymbolData *create_symbol_data(SymbolType symbol_type, DataType data_type, bool is_mutable,
                               const DataType *parameter_types, size_t parameter_count,
                               bool return_type_declared) {
    SymbolData *symbol_data;

    if (symbol_type != VARIABLE && symbol_type != FUNCTION) {
        return NULL;
    }
    if (symbol_type == FUNCTION && parameter_count > 0 && parameter_types == NULL) {
        return NULL;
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

    // If it is a function, store its specific function metadata
    symbol_data->details.function.parameter_count = parameter_count;
    symbol_data->details.function.return_type = data_type;
    symbol_data->details.function.return_type_declared = return_type_declared;

    //  If the function has parameters, allocate a new array to copy them into
    if (parameter_count > 0) {
        symbol_data->details.function.parameter_types =
            malloc(parameter_count * sizeof(*parameter_types));

        if (symbol_data->details.function.parameter_types == NULL) {
            free(symbol_data);
            return NULL;
        }

        memcpy(symbol_data->details.function.parameter_types, parameter_types,
               parameter_count * sizeof(*parameter_types));
    }
    return symbol_data;
}

void free_symbol_data(void *value) {
    SymbolData *symbol_data = value;

    if (symbol_data == NULL) {
        return;
    }
    if (symbol_data->symbol_type == FUNCTION) {
        free(symbol_data->details.function.parameter_types);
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

bool symtable_add_var(ScopeStack *stack, const char *key, DataType data_type, bool is_mutable) {
    SymbolData *symbol_data;

    if (stack == NULL || stack->top == NULL || key == NULL) {
        return false;
    }

    symbol_data = create_symbol_data(VARIABLE, data_type, is_mutable, NULL, 0, false);

    if (symbol_data == NULL) {
        return false;
    }
    if (!symtable_insert(stack->top->table, key, symbol_data)) {
        free_symbol_data(symbol_data);
        return false;
    }
    return true;
}

bool symtable_add_func(ScopeStack *stack, const char *key, DataType return_type,
                       const DataType *parameter_types, size_t parameter_count,
                       bool return_type_declared) {
    SymbolData *symbol_data;
    ScopeNode *global_scope;

    if (stack == NULL || stack->top == NULL || key == NULL) {
        return false;
    }
    global_scope = stack->top;
    while (global_scope->next != NULL) {
        global_scope = global_scope->next;
    }
    symbol_data = create_symbol_data(FUNCTION, return_type, false, parameter_types, parameter_count,
                                     return_type_declared);
    if (symbol_data == NULL) {
        return false;
    }
    if (!symtable_insert(global_scope->table, key, symbol_data)) {
        free_symbol_data(symbol_data);
        return false;
    }
    return true;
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
