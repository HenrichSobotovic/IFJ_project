#include "src/symtable.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

static void test_paramlists(void) {
    SymbolData *plain = create_symbol_data(FUNCTION, INT, false, NULL, NULL, 0, false);
    static const size_t empty_list[] = {0};
    SymbolData *empty_call = create_symbol_data(FUNCTION, INT, false, NULL, empty_list, 1, false);
    static const DataType params[] = {INT, INT, INT};
    static const size_t list_sizes[] = {1, 1, 1};
    SymbolData *multi = create_symbol_data(FUNCTION, INT, false, params, list_sizes, 3, false);

    assert(plain != NULL);
    assert(empty_call != NULL);
    assert(multi != NULL);
    assert(plain->details.function.list_count == 0);
    assert(!plain->details.function.has_parentheses);
    assert(plain->details.function.parameter_count == 0);
    assert(empty_call->details.function.list_count == 1);
    assert(empty_call->details.function.has_parentheses);
    assert(empty_call->details.function.list_sizes[0] == 0);
    assert(multi->details.function.list_count == 3);
    assert(multi->details.function.parameter_count == 3);
    assert(multi->details.function.list_sizes[0] == 1);
    assert(multi->details.function.list_sizes[1] == 1);
    assert(multi->details.function.list_sizes[2] == 1);
    assert(multi->details.function.parameter_types[0] == INT);
    assert(multi->details.function.parameter_types[1] == INT);
    assert(multi->details.function.parameter_types[2] == INT);

    free_symbol_data(plain);
    free_symbol_data(empty_call);
    free_symbol_data(multi);
}

static void test_named_parameters(void) {
    static const char *const names[] = {"first", "second"};
    static const char *const invalid_names[] = {"first", "second", NULL};
    static const DataType types[] = {INT, STRING};
    static const DataType invalid_types[] = {INT, STRING, INT};
    static const size_t list_sizes[] = {1, 1};
    static const size_t invalid_list_sizes[] = {3};
    SymbolData *symbol =
        create_symbol_data_with_names(FUNCTION, UNIT, false, names, types, list_sizes, 2, true);

    assert(symbol != NULL);
    assert(strcmp(symbol->details.function.parameter_names[0], "first") == 0);
    assert(strcmp(symbol->details.function.parameter_names[1], "second") == 0);
    assert(symbol->details.function.has_parentheses);
    free_symbol_data(symbol);

    assert(create_symbol_data_with_names(FUNCTION, UNIT, false, invalid_names, invalid_types,
                                         invalid_list_sizes, 1, true) == NULL);
}

static void test_extension_methods(void) {
    ScopeStack stack;
    SymbolData *found;
    char long_name[256];

    assert(scope_init(&stack));
    assert(symtable_add_ext_method(&stack, INT, "foo", STRING, NULL, NULL, 0, true) == SYM_OK);
    assert(symtable_add_ext_method(&stack, STRING, "foo", STRING, NULL, NULL, 0, true) == SYM_OK);
    assert(symtable_add_ext_method(&stack, INT, "foo", STRING, NULL, NULL, 0, true) ==
           SYM_DUPLICATE);

    found = symtable_find_ext_method(&stack, INT, "foo");
    assert(found != NULL);
    assert(found->details.function.receiver_type == INT);
    found = symtable_find_ext_method(&stack, STRING, "foo");
    assert(found != NULL);
    assert(found->details.function.receiver_type == STRING);
    found = symtable_find_ext_method(&stack, DOUBLE, "foo");
    assert(found == NULL);

    memset(long_name, 'x', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(symtable_add_ext_method(&stack, INT, long_name, STRING, NULL, NULL, 0, true) == SYM_OK);
    assert(symtable_find_ext_method(&stack, INT, long_name) != NULL);

    scope_destroy(&stack);
}

static void test_builtins(void) {
    ScopeStack stack;
    SymbolData *symbol;
    static const DataType print_params[] = {ANY};
    static const size_t print_list_sizes[] = {1};

    assert(scope_init(&stack));
    assert(symtable_init_builtins(&stack));

    symbol = symtable_find_symbol(&stack, "print");
    assert(symbol != NULL);
    assert(symbol->details.function.parameter_count == 1);
    assert(symbol->details.function.parameter_types[0] == ANY);
    assert(symtable_find_symbol(&stack, "subStr") != NULL);
    assert(symtable_find_symbol(&stack, "substr") == NULL);

    assert(symtable_add_func(&stack, "print", UNIT, print_params, print_list_sizes, 1, true) ==
           SYM_DUPLICATE);

    symbol = symtable_find_ext_method(&stack, INT, "toString");
    assert(symbol != NULL);
    assert(symbol->details.function.receiver_type == ANY);
    assert(symtable_find_ext_method(&stack, DOUBLE, "unknown") == NULL);

    scope_destroy(&stack);
}

static void test_return_type_and_shadowing(void) {
    ScopeStack stack;
    SymbolData *symbol;

    assert(scope_init(&stack));
    symbol = create_symbol_data(FUNCTION, INT, false, NULL, NULL, 0, false);
    assert(symbol != NULL);
    assert(symtable_set_return_type(symbol, DOUBLE));
    assert(symbol->data_type == DOUBLE);
    assert(symbol->details.function.return_type == DOUBLE);
    assert(symbol->details.function.state == FUNC_STATE_RESOLVED);
    free_symbol_data(symbol);

    assert(symtable_add_var(&stack, "value", INT, true) == SYM_OK);
    assert(symtable_add_var(&stack, "value", INT, false) == SYM_DUPLICATE);
    assert(scope_push(&stack));
    assert(symtable_add_var(&stack, "value", STRING, false) == SYM_OK);
    assert(symtable_find_symbol(&stack, "value") != NULL);
    assert(symtable_find_symbol(&stack, "value")->data_type == STRING);
    assert(scope_pop(&stack));
    assert(symtable_find_symbol(&stack, "value") != NULL);
    assert(symtable_find_symbol(&stack, "value")->data_type == INT);

    scope_destroy(&stack);
}

int main(void) {
    test_paramlists();
    test_named_parameters();
    test_extension_methods();
    test_builtins();
    test_return_type_and_shadowing();
    return 0;
}
