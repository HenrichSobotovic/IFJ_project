/**
 * @file semantic.c
 *
 * @author Filip Simor (xsimorf00)
 * @date 6.11.2026
 */

#include "semantic.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"

/**
 * @brief Tracks a resource owned by the active semantic analysis.
 */
typedef struct SemanticCleanup {
    void *resource;
    void (*release)(void *);
    struct SemanticCleanup *next;
} SemanticCleanup;

static SemanticCleanup *semantic_cleanup = NULL;
static bool semantic_cleanup_registered = false;

/**
 * @brief Releases remaining semantic resources when print_error exits.
 */
static void semantic_cleanup_all(void) {
    while (semantic_cleanup != NULL) {
        SemanticCleanup *item = semantic_cleanup;
        semantic_cleanup = item->next;
        item->release(item->resource);
        free(item);
    }
}

/**
 * @brief Registers a resource or releases it if tracking fails.
 * @param resource Owned resource to track; NULL is ignored.
 * @param release Callback that releases the resource during error cleanup.
 */
static void semantic_track(void *resource, void (*release)(void *)) {
    if (resource == NULL)
        return;
    if (!semantic_cleanup_registered) {
        if (atexit(semantic_cleanup_all) != 0) {
            release(resource);
            print_error(ERR_INTERNAL);
            return;
        }
        semantic_cleanup_registered = true;
    }
    SemanticCleanup *item = malloc(sizeof(*item));
    if (item == NULL) {
        release(resource);
        print_error(ERR_INTERNAL);
        return;
    }
    *item = (SemanticCleanup){resource, release, semantic_cleanup};
    semantic_cleanup = item;
}

/**
 * @brief Removes a resource from cleanup without releasing it.
 * @param resource Resource whose ownership is released from cleanup tracking.
 */
static void semantic_untrack(void *resource) {
    SemanticCleanup **link = &semantic_cleanup;
    while (*link != NULL) {
        if ((*link)->resource == resource) {
            SemanticCleanup *item = *link;
            *link = item->next;
            free(item);
            return;
        }
        link = &(*link)->next;
    }
}

/**
 * @brief Allocates tracked temporary memory.
 * @return Tracked memory, or NULL if allocation fails.
 */
static void *semantic_malloc(size_t size) {
    void *memory = malloc(size);
    semantic_track(memory, free);
    return memory;
}

/**
 * @brief Allocates tracked zero-initialized temporary memory.
 * @return Tracked zero-initialized memory, or NULL if allocation fails.
 */
static void *semantic_calloc(size_t count, size_t size) {
    void *memory = calloc(count, size);
    semantic_track(memory, free);
    return memory;
}

/**
 * @brief Releases temporary memory and its cleanup record.
 * @param memory Tracked allocation to release; NULL is allowed.
 */
static void semantic_free(void *memory) {
    semantic_untrack(memory);
    free(memory);
}

/**
 * @brief Releases one owned scope, keeping its borrowed parent alive.
 * @param node Owned ScopeNode; its borrowed parent is not released.
 */
static void semantic_release_scope(void *node) {
    ScopeStack view = {.top = node};
    (void)scope_pop(&view);
}

/**
 * @brief Creates a local scope and registers it for error cleanup.
 * @return true if the scope was created; false if scope allocation fails.
 */
static bool semantic_scope_push(ScopeStack *scopes) {
    if (!scope_push(scopes))
        return false;
    semantic_track(scopes->top, semantic_release_scope);
    return true;
}

/**
 * @brief Removes a local scope and its cleanup record.
 * @return true if a scope was removed, otherwise false.
 */
static bool semantic_scope_pop(ScopeStack *scopes) {
    if (scopes == NULL || scopes->top == NULL)
        return false;
    semantic_untrack(scopes->top);
    return scope_pop(scopes);
}

/*
 * AI assistance: ChatGPT.
 * Prompt summary:
 * "Help me extend the existing semantic analysis to track both the
 *  result type and whether evaluation can continue normally.
 *  Explain how return statements affect expressions, blocks,
 *  branches and loops, and help adapt the existing implementation."
 *
 * Scope: SemanticFlow and the related control-flow changes
 * in the semantic_*_flow functions.
 */

/**
 * @brief Describes the value and normal completion of an analyzed node.
 */
typedef struct {
    DataType type;
    bool can_complete;
} SemanticFlow;

static SemanticFlow semantic_current_body_flow(ASTNode *node, SemanticContext *context,
                                               bool value_required);
static SemanticFlow semantic_member_flow(ASTNode *node, SemanticContext *context);
static SemanticFlow semantic_expression_flow(ASTNode *node, SemanticContext *context);
static SemanticFlow semantic_statement_flow(ASTNode *node, SemanticContext *context,
                                            bool value_required);
static SemanticFlow semantic_block_flow(ASTNode *node, SemanticContext *context,
                                        bool value_required);
static SemanticFlow semantic_body_flow(ASTNode *node, SemanticContext *context,
                                       bool value_required);
static SemanticFlow semantic_if_flow(ASTNode *node, SemanticContext *context, bool value_required,
                                     bool require_else);
static SemanticFlow semantic_while_flow(ASTNode *node, SemanticContext *context);
static SemanticFlow semantic_for_flow(ASTNode *node, SemanticContext *context);
static SemanticFlow semantic_interpolation_flow(ASTNode *node, SemanticContext *context);
static TypeCompatibility semantic_assignment_flow(ASTNode *node, SemanticContext *context,
                                                  bool *can_complete);
static TypeCompatibility semantic_definition_flow(ASTNode *node, SemanticContext *context,
                                                  bool *can_complete);

/*
 * AI assistance: ChatGPT.
 * Prompt summary:
 * "Help me understand how to represent calls between user-defined
 *  functions as a graph. Help add the structures and functions
 *  needed to record these calls and release the graph afterwards."
 *
 * Scope: SemanticCallEdge, SemanticCallNode, SemanticCallGraph,
 * semantic_record_call and semantic_free_call_graph.
 */

/**
 * @brief One outgoing call to a user-defined function.
 */
typedef struct SemanticCallEdge {
    size_t target;
    struct SemanticCallEdge *next;
} SemanticCallEdge;

/**
 * @brief A function definition and its outgoing calls.
 */
typedef struct {
    SymbolData *symbol;
    ASTNode *definition;
    SemanticCallEdge *calls;
} SemanticCallNode;

/**
 * @brief Shared call graph collected during function body analysis.
 */
struct SemanticCallGraph {
    SemanticCallNode *nodes;
    size_t count;
};

static bool semantic_check_arguments(ASTNode *arg_lists, const FunctionData *function,
                                     SemanticContext *context);

static SymbolData *semantic_require_function(const ScopeStack *scopes, const char *name);

static DataType semantic_resolve_function(SymbolData *symbol, const char *name,
                                          SemanticContext *context);
/**
 * @brief Stores the resolved static type into an AST node for code generation.
 * @param node Analyzed node.
 * @param type Resolved type.
 */
static void semantic_annotate(ASTNode *node, DataType type) {
    if (node != NULL) {
        node->value_type = type;
    }
}

/**
 * @brief distinguishes actual language value types from internal
 * markers such as UNKNOWN and ANY.
 * @return true for a language value type, excluding UNKNOWN and ANY.
 */
static bool semantic_is_concrete_type(DataType type) {
    switch (type) {
        case INT:
        case DOUBLE:
        case STRING:
        case BOOLEAN:
        case UNIT:
            return true;

        default:
            return false;
    }
}

/**
 * @brief Checks whether a type is numeric.
 * @return true for INT or DOUBLE, otherwise false.
 */
bool semantic_is_numeric(DataType type) {
    return type == INT || type == DOUBLE;
}

/**
 * @brief Checks compatibility of resolved concrete types.
 * @param expected Required destination type.
 * @param actual Type of the supplied value.
 * @return Compatibility result, including any required INT-to-DOUBLE conversion.
 */
TypeCompatibility semantic_compatibility(DataType expected, DataType actual) {
    if (!semantic_is_concrete_type(expected) || !semantic_is_concrete_type(actual)) {
        return TYPE_INCOMPATIBLE;
    }

    if (expected == actual) {
        return TYPE_COMPATIBLE;
    }

    if (expected == DOUBLE && actual == INT) {
        return TYPE_REQUIRES_INT_TO_DOUBLE;
    }

    return TYPE_INCOMPATIBLE;
}

/**
 * @brief Finds a common type for two resolved concrete types.
 * @param[out] result Common type or UNKNOWN if incompatible; NULL causes a false return.
 * @return true if a common type exists, otherwise false.
 */
bool semantic_common_type(DataType left, DataType right, DataType *result) {
    if (result == NULL) {
        return false;
    }

    *result = UNKNOWN;

    if (!semantic_is_concrete_type(left) || !semantic_is_concrete_type(right)) {
        return false;
    }

    if (left == right) {
        *result = left;
        return true;
    }

    if (semantic_is_numeric(left) && semantic_is_numeric(right)) {
        *result = DOUBLE;
        return true;
    }

    return false;
}

/**
 * @brief Finds a visible symbol, searching from the current scope outwards.
 * @return Borrowed pointer to the visible symbol; reports an error if not found.
 */
SymbolData *semantic_require_symbol(const ScopeStack *scopes, const char *name) {
    if (scopes == NULL || scopes->top == NULL || name == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    SymbolData *symbol = symtable_find_symbol(scopes, name);

    if (symbol == NULL) {
        print_error(ERR_UNDEFINED);
        return NULL;
    }

    return symbol;
}

/**
 * @brief Checks whether a name is available in the current scope.
 */
void semantic_check_new_local_name(const ScopeStack *scopes, const char *name) {
    if (scopes == NULL || scopes->top == NULL || name == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (symtable_find_current(scopes, name) != NULL) {
        print_error(ERR_REDEFINITION);
    }
}

/**
 * @brief Finds an assignment target and checks its mutability.
 * @return Borrowed pointer to the mutable variable symbol.
 */
SymbolData *semantic_require_assignment_target(const ScopeStack *scopes, const char *name) {
    SymbolData *symbol = semantic_require_symbol(scopes, name);

    if (symbol->symbol_type != VARIABLE) {
        print_error(ERR_SEMANTIC);
        return NULL;
    }

    if (!symbol->details.variable.is_mutable) {
        print_error(ERR_IMMUTABLE);
        return NULL;
    }

    return symbol;
}
/**
 * @brief Validates resolved assignment types.
 * @param expected Type of the assignment target.
 * @param actual Type of the assigned value.
 * @return Compatibility result, including any required conversion.
 */
TypeCompatibility semantic_check_assignment_type(DataType expected, DataType actual) {
    TypeCompatibility compatibility = semantic_compatibility(expected, actual);

    if (compatibility == TYPE_INCOMPATIBLE) {
        print_error(ERR_TYPE);
    }

    return compatibility;
}
/**
 * @brief Checks binary operand types and determines the result type.
 * @return Result type of the binary operation.
 */
DataType semantic_binary_result_type(TokenType op, DataType left, DataType right) {
    switch (op) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_MUL:
        case TOKEN_DIV: {
            if (op == TOKEN_PLUS && left == STRING && right == STRING) {
                return STRING;
            }

            if (!semantic_is_numeric(left) || !semantic_is_numeric(right)) {
                print_error(ERR_TYPE);
                return UNKNOWN;
            }

            DataType result = UNKNOWN;

            if (!semantic_common_type(left, right, &result)) {
                print_error(ERR_INTERNAL);
                return UNKNOWN;
            }

            return result;
        }

        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE: {
            bool both_numeric = semantic_is_numeric(left) && semantic_is_numeric(right);
            bool both_strings = right == STRING && left == STRING;

            if (both_numeric || both_strings) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }

        case TOKEN_EQ:
        case TOKEN_NEQ: {
            bool same_concrete_type = right == left && semantic_is_concrete_type(left);

            bool both_numeric = semantic_is_numeric(left) && semantic_is_numeric(right);

            if (same_concrete_type || both_numeric) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }

        case TOKEN_AND:
        case TOKEN_OR: {
            if (left == BOOLEAN && right == BOOLEAN) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;
        }
        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}
/**
 * @brief Checks a unary operand and determines the result type.
 * @return Result type of the unary operation.
 */
DataType semantic_unary_result_type(TokenType op, DataType operand) {
    switch (op) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
            if (semantic_is_numeric(operand)) {
                return operand;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;

        case TOKEN_NOT:
            if (operand == BOOLEAN) {
                return BOOLEAN;
            }

            print_error(ERR_TYPE);
            return UNKNOWN;

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }
}

/**
 * @brief Analyzes an expression and returns its data type.
 */
DataType semantic_analyze_expression(ASTNode *node, SemanticContext *context) {
    return semantic_expression_flow(node, context).type;
}
/**
 * @brief Checks an assignment and returns its type compatibility.
 */
TypeCompatibility semantic_analyze_assignment(ASTNode *node, SemanticContext *context) {
    bool can_complete;
    return semantic_assignment_flow(node, context, &can_complete);
}

/**
 * @brief Checks a variable definition and registers its symbol.
 */
TypeCompatibility semantic_analyze_var_definition(ASTNode *node, SemanticContext *context) {
    bool can_complete;
    return semantic_definition_flow(node, context, &can_complete);
}
/**
 * @brief Analyzes a block and returns its last statement type.
 */
DataType semantic_analyze_block(ASTNode *node, SemanticContext *context, bool value_required) {
    return semantic_block_flow(node, context, value_required).type;
}
/**
 * @brief Analyzes a statement and returns its result type.
 */
DataType semantic_analyze_statement(ASTNode *node, SemanticContext *context, bool value_required) {
    return semantic_statement_flow(node, context, value_required).type;
}
/**
 * @brief Analyzes a body in its own scope and returns its type.
 */
DataType semantic_analyze_body(ASTNode *node, SemanticContext *context, bool value_required) {
    return semantic_body_flow(node, context, value_required).type;
}
/**
 * @brief Checks a while condition and analyzes its body.
 */
void semantic_analyze_while(ASTNode *node, SemanticContext *context) {
    (void)semantic_while_flow(node, context);
}
/**
 * @brief Checks an if and determines its type when a value is required.
 */
DataType semantic_analyze_if(ASTNode *node, SemanticContext *context, bool value_required) {
    return semantic_if_flow(node, context, value_required, value_required).type;
}
/**
 * @brief Checks the types of range bounds and an optional step.
 * @return true if all supplied bounds and the step can complete normally.
 */
static bool semantic_check_for_range(ASTNode *node, SemanticContext *context) {
    SemanticFlow from = semantic_expression_flow(node->data.for_loop.from, context);
    SemanticFlow end = semantic_expression_flow(node->data.for_loop.to_or_until, context);

    if ((from.can_complete && from.type != INT) || (end.can_complete && end.type != INT)) {
        print_error(ERR_TYPE);
        return false;
    }

    bool can_complete = from.can_complete && end.can_complete;
    ASTNode *step = node->data.for_loop.step;

    if (step != NULL) {
        SemanticFlow step_flow = semantic_expression_flow(step, context);
        if (step_flow.can_complete && step_flow.type != INT) {
            print_error(ERR_TYPE);
            return false;
        }
        can_complete = can_complete && step_flow.can_complete;

        while (step->type == AST_UNARY_OP &&
               (step->data.unary_op.op == TOKEN_PLUS || step->data.unary_op.op == TOKEN_MINUS)) {
            step = step->data.unary_op.operand;
        }
        if (step->type == AST_LITERAL_INT && step->data.int_val == 0) {
            print_error(ERR_SEMANTIC);
            return false;
        }
    }

    return can_complete;
}
/**
 * @brief Checks a for range, iterator, guards and body.
 */
void semantic_analyze_for(ASTNode *node, SemanticContext *context) {
    (void)semantic_for_flow(node, context);
}
/**
 * @brief Counts parameter lists and their parameters.
 * @param lists Linked parameter lists, or NULL for a parameterless function.
 * @param[out] list_count Number of lists, including empty lists.
 * @param[out] parameter_count Total number of parameters across all lists.
 */
static void semantic_count_parameters(const ASTNode *lists, size_t *list_count,
                                      size_t *parameter_count) {
    *list_count = 0;
    *parameter_count = 0;

    const ASTNode *list = lists;

    while (list != NULL) {
        if (list->type != AST_PARAM_LIST) {
            print_error(ERR_INTERNAL);
            return;
        }

        (*list_count)++;

        const ASTNode *parameter = list->data.param_list.parameters;

        while (parameter != NULL) {
            if (parameter->type != AST_PARAMETER) {
                print_error(ERR_INTERNAL);
                return;
            }

            (*parameter_count)++;
            parameter = parameter->next;
        }

        list = list->next;
    }
}
/**
 * @brief Collects parameter names, types and list sizes into prepared arrays.
 * @param[out] parameter_names Prepared array for borrowed names from the AST.
 * @param[out] parameter_types Prepared array for flattened parameter types.
 * @param[out] list_sizes Prepared array with one parameter count per list.
 */
static void semantic_collect_parameters(const ASTNode *lists, const char **parameter_names,
                                        DataType *parameter_types, size_t *list_sizes) {
    size_t list_index = 0;
    size_t parameter_index = 0;

    const ASTNode *list = lists;

    while (list != NULL) {
        if (list->type != AST_PARAM_LIST) {
            print_error(ERR_INTERNAL);
            return;
        }

        list_sizes[list_index] = 0;

        const ASTNode *parameter = list->data.param_list.parameters;

        while (parameter != NULL) {
            if (parameter->type != AST_PARAMETER || parameter->data.parameter.name == NULL) {
                print_error(ERR_INTERNAL);
                return;
            }

            DataType type = parameter->data.parameter.type;

            if (!semantic_is_concrete_type(type)) {
                print_error(ERR_TYPE);
                return;
            }

            parameter_names[parameter_index] = parameter->data.parameter.name;
            parameter_types[parameter_index] = type;

            list_sizes[list_index]++;
            parameter_index++;

            parameter = parameter->next;
        }

        list_index++;
        list = list->next;
    }
}
/**
 * @brief Rejects duplicate parameter names across all parameter lists.
 */
static void semantic_check_parameter_names(const char *const *names, size_t parameter_count) {
    for (size_t i = 0; i < parameter_count; i++) {
        for (size_t j = 0; j < i; j++) {
            if (strcmp(names[i], names[j]) == 0) {
                print_error(ERR_REDEFINITION);
                return;
            }
        }
    }
}
/**
 * @brief Registers a function signature without analyzing its body.
 */
void semantic_register_function(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_FUNCTION_DEF || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTFunctionDef *function = &node->data.function_def;

    if (function->name == NULL || function->body == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    DataType return_type = UNKNOWN;

    if (function->return_type_declared) {
        return_type = function->return_type;

        if (!semantic_is_concrete_type(return_type)) {
            print_error(ERR_TYPE);
            return;
        }
    }

    const ASTNode *receiver = function->extension_receiver;

    if (receiver != NULL) {
        if (receiver->type != AST_PARAMETER || receiver->data.parameter.name == NULL) {
            print_error(ERR_INTERNAL);
            return;
        }

        if (!semantic_is_concrete_type(receiver->data.parameter.type)) {
            print_error(ERR_TYPE);
            return;
        }
    }

    /* Lookup includes methods available for ANY, such as builtin toString. */
    if (receiver != NULL &&
        symtable_find_ext_method(scopes, receiver->data.parameter.type, function->name) != NULL) {
        print_error(ERR_REDEFINITION);
        return;
    }

    size_t list_count = 0;
    size_t parameter_count = 0;

    semantic_count_parameters(function->param_lists, &list_count, &parameter_count);

    const char **parameter_names = NULL;
    DataType *parameter_types = NULL;
    size_t *list_sizes = NULL;

    if (parameter_count > 0) {
        parameter_names = semantic_calloc(parameter_count, sizeof(*parameter_names));
        parameter_types = semantic_calloc(parameter_count, sizeof(*parameter_types));
    }

    if (list_count > 0) {
        list_sizes = semantic_calloc(list_count, sizeof(*list_sizes));
    }

    if ((parameter_count > 0 && (parameter_names == NULL || parameter_types == NULL)) ||
        (list_count > 0 && list_sizes == NULL)) {
        semantic_free(parameter_names);
        semantic_free(parameter_types);
        semantic_free(list_sizes);
        print_error(ERR_INTERNAL);
        return;
    }

    semantic_collect_parameters(function->param_lists, parameter_names, parameter_types,
                                list_sizes);

    semantic_check_parameter_names(parameter_names, parameter_count);

    if (receiver != NULL) {
        for (size_t i = 0; i < parameter_count; i++) {
            if (strcmp(receiver->data.parameter.name, parameter_names[i]) == 0) {
                semantic_free(parameter_names);
                semantic_free(parameter_types);
                semantic_free(list_sizes);
                print_error(ERR_REDEFINITION);
                return;
            }
        }
    }

    SymResult result;

    if (receiver == NULL) {
        result = symtable_add_func_with_names(scopes, function->name, return_type, parameter_names,
                                              parameter_types, list_sizes, list_count,
                                              function->return_type_declared);
    } else {
        result = symtable_add_ext_method_with_names(
            scopes, receiver->data.parameter.type, function->name, return_type, parameter_names,
            parameter_types, list_sizes, list_count, function->return_type_declared);
    }

    semantic_free(parameter_names);
    semantic_free(parameter_types);
    semantic_free(list_sizes);

    if (result == SYM_DUPLICATE) {
        print_error(ERR_REDEFINITION);
        return;
    }

    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return;
    }
    SymbolData *symbol;

    if (receiver == NULL) {
        symbol = symtable_find_symbol(scopes, function->name);
    } else {
        symbol = symtable_find_ext_method(scopes, receiver->data.parameter.type, function->name);
    }

    if (symbol == NULL || !symtable_set_func_state(symbol, FUNC_STATE_UNRESOLVED)) {
        print_error(ERR_INTERNAL);
        return;
    }
}
/**
 * @brief Registers all top-level function signatures before body analysis.
 */
void semantic_register_functions(const ASTNode *node, ScopeStack *scopes) {
    if (node == NULL || node->type != AST_PROGRAM || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    const ASTNode *declaration = node->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF) {
            semantic_register_function(declaration, scopes);
        }

        declaration = declaration->next;
    }
}
/*
 * AI assistance: ChatGPT/Codex.
 * Prompt summary:
 * "Help me extend function call analysis to check arguments against
 *  the registered function signature. Explain how to validate parameter
 *  list grouping, argument counts and type compatibility, and help
 *  implement the missing checks."
 *
 * Scope: semantic_check_arguments.
 */

/**
 * @brief Checks argument lists against a registered function signature.
 * @param arg_lists Argument lists, or NULL for a call without parentheses.
 * @param function Registered signature, preserving parameter-list boundaries.
 * @return true if all arguments can complete normally; invalid calls report an error.
 */
static bool semantic_check_arguments(ASTNode *arg_lists, const FunctionData *function,
                                     SemanticContext *context) {
    if (context == NULL || context->scopes == NULL) {
        print_error(ERR_INTERNAL);
        return false;
    }

    ScopeStack *scopes = context->scopes;

    if (function == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return false;
    }

    if ((function->list_count > 0 && function->list_sizes == NULL) ||
        (function->parameter_count > 0 && function->parameter_types == NULL)) {
        print_error(ERR_INTERNAL);
        return false;
    }

    bool can_complete = true;
    size_t list_index = 0;
    size_t parameter_index = 0;
    ASTNode *list = arg_lists;

    while (list != NULL) {
        if (list->type != AST_ARG_LIST) {
            print_error(ERR_INTERNAL);
            return false;
        }

        if (list_index >= function->list_count) {
            print_error(ERR_FUNCTION_CALL);
            return false;
        }

        size_t argument_count = 0;
        ASTNode *argument = list->data.arg_list.arguments;

        while (argument != NULL) {
            if (argument_count >= function->list_sizes[list_index]) {
                print_error(ERR_FUNCTION_CALL);
                return false;
            }

            if (parameter_index >= function->parameter_count) {
                print_error(ERR_INTERNAL);
                return false;
            }

            SemanticFlow actual = semantic_expression_flow(argument, context);
            can_complete = can_complete && actual.can_complete;
            DataType expected = function->parameter_types[parameter_index];

            bool compatible;

            if (!actual.can_complete) {
                compatible = true;
            } else if (expected == ANY) {
                compatible = semantic_is_concrete_type(actual.type);
            } else {
                compatible = semantic_compatibility(expected, actual.type) != TYPE_INCOMPATIBLE;
            }

            if (!compatible) {
                print_error(ERR_FUNCTION_CALL);
                return false;
            }

            argument_count++;
            parameter_index++;
            argument = argument->next;
        }

        if (argument_count != function->list_sizes[list_index]) {
            print_error(ERR_FUNCTION_CALL);
            return false;
        }

        list_index++;
        list = list->next;
    }

    if (list_index != function->list_count) {
        print_error(ERR_FUNCTION_CALL);
        return false;
    }

    if (parameter_index != function->parameter_count) {
        print_error(ERR_INTERNAL);
        return false;
    }
    return can_complete;
}
/**
 * @brief Finds a visible function and rejects non-callable symbols.
 * @return Borrowed pointer to the visible function symbol.
 */
static SymbolData *semantic_require_function(const ScopeStack *scopes, const char *name) {
    SymbolData *symbol = semantic_require_symbol(scopes, name);

    if (symbol->symbol_type != FUNCTION) {
        print_error(ERR_FUNCTION_CALL);
        return NULL;
    }

    return symbol;
}
/**
 * @brief Finds the AST definition matching a registered function.
 * @param function Registered signature, including the extension receiver type.
 * @return Borrowed pointer to the matching definition, or NULL if not found.
 */
static ASTNode *semantic_find_function_definition(const SemanticContext *context, const char *name,
                                                  const FunctionData *function) {
    if (context == NULL || context->program == NULL || context->program->type != AST_PROGRAM ||
        name == NULL || function == NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    ASTNode *declaration = context->program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type != AST_FUNCTION_DEF) {
            declaration = declaration->next;
            continue;
        }

        const ASTFunctionDef *definition = &declaration->data.function_def;

        if (definition->name == NULL) {
            print_error(ERR_INTERNAL);
            return NULL;
        }

        if (strcmp(definition->name, name) != 0) {
            declaration = declaration->next;
            continue;
        }

        const ASTNode *receiver = definition->extension_receiver;

        if (!function->is_extension) {
            if (receiver == NULL) {
                return declaration;
            }
        } else if (receiver != NULL) {
            if (receiver->type != AST_PARAMETER) {
                print_error(ERR_INTERNAL);
                return NULL;
            }

            if (receiver->data.parameter.type == function->receiver_type) {
                return declaration;
            }
        }

        declaration = declaration->next;
    }

    return NULL;
}
/**
 * @brief Registers an immutable parameter in the current scope.
 */
static void semantic_bind_parameter(const ASTNode *parameter, ScopeStack *scopes) {
    if (parameter == NULL || parameter->type != AST_PARAMETER ||
        parameter->data.parameter.name == NULL || scopes == NULL || scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (!semantic_is_concrete_type(parameter->data.parameter.type)) {
        print_error(ERR_TYPE);
        return;
    }

    SymResult result = symtable_add_var(scopes, parameter->data.parameter.name,
                                        parameter->data.parameter.type, false);

    if (result == SYM_DUPLICATE) {
        print_error(ERR_REDEFINITION);
        return;
    }

    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return;
    }
}
/*
 * AI assistance: ChatGPT.
 * Prompt summary:
 * "Help me complete function body analysis. Explain how parameters
 *  should be made visible in the function body and how the body's
 *  result determines the return type. Help implement the missing
 *  analysis and return type validation."
 *
 * Scope: semantic_analyze_function_body,
 * semantic_finish_function_type and semantic_resolve_function.
 */

/**
 * @brief Analyzes a function body with its own parameters and local scopes.
 * @return Body result type and whether execution can reach the end of the body.
 */
static SemanticFlow semantic_analyze_function_body(ASTNode *node, SemanticContext *context) {
    if (node == NULL || node->type != AST_FUNCTION_DEF || context == NULL ||
        context->scopes == NULL || context->scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    const ASTFunctionDef *function = &node->data.function_def;

    if (function->body == NULL) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    ScopeStack function_scopes = {0};

    if (!scope_global_view(context->scopes, &function_scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    if (!semantic_scope_push(&function_scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticContext function_context = *context;
    function_context.scopes = &function_scopes;

    if (function->extension_receiver != NULL) {
        semantic_bind_parameter(function->extension_receiver, &function_scopes);
    }

    const ASTNode *list = function->param_lists;

    while (list != NULL) {
        if (list->type != AST_PARAM_LIST) {
            print_error(ERR_INTERNAL);
            return (SemanticFlow){UNKNOWN, false};
        }

        const ASTNode *parameter = list->data.param_list.parameters;

        while (parameter != NULL) {
            semantic_bind_parameter(parameter, &function_scopes);
            parameter = parameter->next;
        }

        list = list->next;
    }

    bool value_required = !function->return_type_declared || function->return_type != UNIT;

    SemanticFlow result =
        semantic_current_body_flow(function->body, &function_context, value_required);

    if (!semantic_scope_pop(&function_scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    function_scopes.top = NULL;

    return result;
}
/*
 * AI assistance: ChatGPT.
 * Prompt summary:
 * "Help me understand how recursive calls affect return type inference.
 *  Help complete the checks for direct and indirect recursion so that
 *  functions in recursive cycles must have declared return types."
 *
 * Scope: semantic_check_recursion_cycle and
 * semantic_call_graph_is_valid.
 */

/**
 * @brief Checks that every function in a recursion cycle has a declared type.
 * @param target Active function closing the recursion cycle.
 */
static void semantic_check_recursion_cycle(const SemanticContext *context,
                                           const SymbolData *target) {
    if (context == NULL || target == NULL || target->symbol_type != FUNCTION) {
        print_error(ERR_INTERNAL);
        return;
    }

    const SemanticFunctionFrame *frame = context->active_function;

    while (frame != NULL) {
        const SymbolData *symbol = frame->symbol;

        if (symbol == NULL || symbol->symbol_type != FUNCTION) {
            print_error(ERR_INTERNAL);
            return;
        }

        if (!symbol->details.function.return_type_declared) {
            print_error(ERR_TYPE);
            return;
        }

        if (symbol == target) {
            return;
        }

        frame = frame->previous;
    }

    print_error(ERR_INTERNAL);
}

/* AI-assisted implementation; see the prompt summary above
 * semantic_analyze_function_body. */

/**
 * @brief Checks the body result and stores the function return type.
 * @param symbol Function symbol whose return type and resolution state are updated.
 * @param body Result type and normal completion of the analyzed body.
 * @return Resolved return type stored in the function symbol.
 */
static DataType semantic_finish_function_type(SymbolData *symbol, SemanticFlow body) {
    if (symbol == NULL || symbol->symbol_type != FUNCTION) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    if (body.can_complete && !semantic_is_concrete_type(body.type)) {
        print_error(ERR_TYPE);
        return UNKNOWN;
    }

    const FunctionData *function = &symbol->details.function;
    DataType result;

    if (function->return_type_declared) {
        result = function->return_type;
        if (!semantic_is_concrete_type(result)) {
            print_error(ERR_INTERNAL);
            return UNKNOWN;
        }
        if (result != UNIT && body.can_complete) {
            semantic_check_assignment_type(result, body.type);
        }
    } else {
        if (!body.can_complete) {
            print_error(ERR_TYPE);
            return UNKNOWN;
        }
        result = body.type;
    }

    if (!symtable_set_return_type(symbol, result)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    return result;
}

/* AI-assisted implementation; see the prompt summary above
 * SemanticCallEdge. */

/**
 * @brief Records a call from the current function, including resolved targets.
 * @param target Called function; builtins outside the user call graph are ignored.
 */
static void semantic_record_call(SemanticContext *context, SymbolData *target) {
    SemanticCallGraph *graph = context->call_graph;
    if (graph == NULL || context->active_function == NULL) {
        return;
    }

    size_t source_index = graph->count;
    size_t target_index = graph->count;

    for (size_t i = 0; i < graph->count; i++) {
        if (graph->nodes[i].symbol == context->active_function->symbol) {
            source_index = i;
        }
        if (graph->nodes[i].symbol == target) {
            target_index = i;
        }
    }

    if (source_index == graph->count) {
        print_error(ERR_INTERNAL);
        return;
    }

    /* Builtins cannot participate in user-function recursion. */
    if (target_index == graph->count) {
        return;
    }

    SemanticCallNode *source = &graph->nodes[source_index];
    for (SemanticCallEdge *edge = source->calls; edge != NULL; edge = edge->next) {
        if (edge->target == target_index) {
            return;
        }
    }

    SemanticCallEdge *edge = semantic_malloc(sizeof(*edge));
    if (edge == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    edge->target = target_index;
    edge->next = source->calls;
    source->calls = edge;
}

/* AI-assisted implementation; see the prompt summary above
 * semantic_check_recursion_cycle. */

/**
 * @brief Checks that functions without declared types cannot reach themselves.
 * @return false if a recursion cycle contains a function without a declared return type.
 */
static bool semantic_call_graph_is_valid(const SemanticCallGraph *graph) {
    if (graph->count == 0) {
        return true;
    }

    bool *visited = semantic_calloc(graph->count, sizeof(*visited));
    size_t *pending = semantic_calloc(graph->count, sizeof(*pending));
    if (visited == NULL || pending == NULL) {
        semantic_free(visited);
        semantic_free(pending);
        print_error(ERR_INTERNAL);
        return false;
    }

    for (size_t start = 0; start < graph->count; start++) {
        if (graph->nodes[start].symbol->details.function.return_type_declared) {
            continue;
        }

        memset(visited, 0, graph->count * sizeof(*visited));
        size_t pending_count = 0;
        pending[pending_count++] = start;
        visited[start] = true;

        while (pending_count > 0) {
            size_t current = pending[--pending_count];
            const SemanticCallEdge *edge = graph->nodes[current].calls;

            while (edge != NULL) {
                if (edge->target == start) {
                    semantic_free(visited);
                    semantic_free(pending);
                    return false;
                }

                if (!visited[edge->target]) {
                    visited[edge->target] = true;
                    pending[pending_count++] = edge->target;
                }

                edge = edge->next;
            }
        }
    }

    semantic_free(visited);
    semantic_free(pending);
    return true;
}

/* AI-assisted implementation; see the prompt summary above
 * SemanticCallEdge. */

/**
 * @brief Releases graph storage while preserving symbols and AST nodes.
 */
static void semantic_free_call_graph(SemanticCallGraph *graph) {
    for (size_t i = 0; i < graph->count; i++) {
        SemanticCallEdge *edge = graph->nodes[i].calls;
        while (edge != NULL) {
            SemanticCallEdge *next = edge->next;
            semantic_free(edge);
            edge = next;
        }
    }

    semantic_free(graph->nodes);
    graph->nodes = NULL;
    graph->count = 0;
}

/* AI-assisted implementation; see the prompt summary above
 * semantic_analyze_function_body. */

/**
 * @brief Analyzes a function when needed and returns its resolved type.
 * @return Resolved return type of the called function.
 */
static DataType semantic_resolve_function(SymbolData *symbol, const char *name,
                                          SemanticContext *context) {
    if (symbol == NULL || symbol->symbol_type != FUNCTION || name == NULL || context == NULL ||
        context->scopes == NULL || context->scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    semantic_record_call(context, symbol);

    FunctionData *function = &symbol->details.function;

    switch (function->state) {
        case FUNC_STATE_RESOLVED:
            if (!semantic_is_concrete_type(function->return_type)) {
                print_error(ERR_INTERNAL);
                return UNKNOWN;
            }
            return function->return_type;

        case FUNC_STATE_RESOLVING:
            semantic_check_recursion_cycle(context, symbol);
            if (!semantic_is_concrete_type(function->return_type)) {
                print_error(ERR_INTERNAL);
                return UNKNOWN;
            }
            return function->return_type;

        case FUNC_STATE_UNRESOLVED:
            break;

        default:
            print_error(ERR_INTERNAL);
            return UNKNOWN;
    }

    ASTNode *definition = semantic_find_function_definition(context, name, function);

    if (definition == NULL) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    if (!symtable_set_func_state(symbol, FUNC_STATE_RESOLVING)) {
        print_error(ERR_INTERNAL);
        return UNKNOWN;
    }

    SemanticFunctionFrame frame = {.symbol = symbol, .previous = context->active_function};

    SemanticContext body_context = *context;
    body_context.active_function = &frame;

    SemanticFlow body_type = semantic_analyze_function_body(definition, &body_context);

    DataType return_type = semantic_finish_function_type(symbol, body_type);
    semantic_annotate(definition, return_type);
    return return_type;
}

/**
 * @brief Analyzes every function body and validates the complete call graph.
 * @param context Program and registered symbols; no function analysis may be active.
 */
void semantic_analyze_functions(SemanticContext *context) {
    if (context == NULL || context->program == NULL || context->program->type != AST_PROGRAM ||
        context->scopes == NULL || context->scopes->top == NULL ||
        context->active_function != NULL || context->call_graph != NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    ScopeStack globals = {0};
    if (!scope_global_view(context->scopes, &globals)) {
        print_error(ERR_INTERNAL);
        return;
    }

    SemanticCallGraph graph = {0};
    ASTNode *declaration = context->program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF) {
            graph.count++;
        }
        declaration = declaration->next;
    }

    if (graph.count > 0) {
        graph.nodes = semantic_calloc(graph.count, sizeof(*graph.nodes));
        if (graph.nodes == NULL) {
            print_error(ERR_INTERNAL);
            return;
        }
    }

    size_t index = 0;
    declaration = context->program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type == AST_FUNCTION_DEF) {
            const ASTFunctionDef *function = &declaration->data.function_def;
            if (function->name == NULL) {
                semantic_free_call_graph(&graph);
                print_error(ERR_INTERNAL);
                return;
            }

            const ASTNode *receiver = function->extension_receiver;
            SymbolData *symbol;

            if (receiver == NULL) {
                symbol = symtable_find_symbol(&globals, function->name);
            } else {
                if (receiver->type != AST_PARAMETER) {
                    semantic_free_call_graph(&graph);
                    print_error(ERR_INTERNAL);
                    return;
                }
                symbol = symtable_find_ext_method(&globals, receiver->data.parameter.type,
                                                  function->name);
            }

            if (symbol == NULL || symbol->symbol_type != FUNCTION) {
                semantic_free_call_graph(&graph);
                print_error(ERR_INTERNAL);
                return;
            }

            graph.nodes[index].symbol = symbol;
            graph.nodes[index].definition = declaration;
            index++;

            /* Revisit previously resolved bodies to collect every call edge. */
            if (!symbol->details.function.return_type_declared) {
                if (!symtable_set_return_type(symbol, UNKNOWN)) {
                    semantic_free_call_graph(&graph);
                    print_error(ERR_INTERNAL);
                    return;
                }
            }

            if (!symtable_set_func_state(symbol, FUNC_STATE_UNRESOLVED)) {
                semantic_free_call_graph(&graph);
                print_error(ERR_INTERNAL);
                return;
            }
        }
        declaration = declaration->next;
    }

    SemanticContext global_context = *context;
    global_context.scopes = &globals;
    global_context.call_graph = &graph;

    for (size_t i = 0; i < graph.count; i++) {
        semantic_resolve_function(graph.nodes[i].symbol,
                                  graph.nodes[i].definition->data.function_def.name,
                                  &global_context);
    }

    bool valid = semantic_call_graph_is_valid(&graph);
    semantic_free_call_graph(&graph);
    globals.top = NULL;

    if (!valid) {
        print_error(ERR_TYPE);
    }
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks interpolation parts and returns the resulting string type.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_interpolation_flow(ASTNode *node, SemanticContext *context) {
    bool can_complete = true;
    ASTNode *part = node->data.interpolated_string.parts;

    while (part != NULL) {
        SemanticFlow result = semantic_expression_flow(part, context);
        if (result.can_complete && !semantic_is_concrete_type(result.type)) {
            print_error(ERR_TYPE);
            return (SemanticFlow){UNKNOWN, false};
        }
        can_complete = can_complete && result.can_complete;
        part = part->next;
    }

    return (SemanticFlow){STRING, can_complete};
}

/**
 * @brief Checks an explicit return against the enclosing function type.
 * @param context Analysis state identifying the enclosing active function.
 */
void semantic_analyze_return(ASTNode *node, SemanticContext *context) {
    if (node == NULL || node->type != AST_RETURN || context == NULL || context->scopes == NULL ||
        context->scopes->top == NULL) {
        print_error(ERR_INTERNAL);
        return;
    }

    if (context->active_function == NULL) {
        print_error(ERR_SEMANTIC);
        return;
    }

    const SymbolData *symbol = context->active_function->symbol;

    if (symbol == NULL || symbol->symbol_type != FUNCTION) {
        print_error(ERR_INTERNAL);
        return;
    }

    const FunctionData *function = &symbol->details.function;

    if (!function->return_type_declared) {
        print_error(ERR_TYPE);
        return;
    }

    if (!semantic_is_concrete_type(function->return_type)) {
        print_error(ERR_INTERNAL);
        return;
    }

    ASTNode *expression = node->data.return_stmt.expression;

    if (expression == NULL) {
        if (function->return_type != UNIT) {
            print_error(ERR_SEMANTIC);
        }
        return;
    }

    SemanticFlow actual = semantic_expression_flow(expression, context);

    if (actual.can_complete && function->return_type != UNIT) {
        semantic_check_assignment_type(function->return_type, actual.type);
    }
}

/**
 * @brief Checks the shared prerequisites for node analysis.
 * @return true if the node, context and active scope exist.
 */
static bool semantic_flow_context_valid(const ASTNode *node, const SemanticContext *context) {
    return node != NULL && context != NULL && context->scopes != NULL &&
           context->scopes->top != NULL;
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Analyzes an expression without storing its type.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_expression_flow_impl(ASTNode *node, SemanticContext *context) {
    if (!semantic_flow_context_valid(node, context)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    switch (node->type) {
        case AST_LITERAL_UNIT:
            return (SemanticFlow){UNIT, true};
        case AST_LITERAL_INT:
            return (SemanticFlow){INT, true};
        case AST_LITERAL_DOUBLE:
            return (SemanticFlow){DOUBLE, true};
        case AST_LITERAL_STRING:
            return (SemanticFlow){STRING, true};
        case AST_LITERAL_BOOLEAN:
            return (SemanticFlow){BOOLEAN, true};

        case AST_IDENTIFIER: {
            const char *name = node->data.identifier.name;
            SymbolData *symbol = semantic_require_symbol(context->scopes, name);
            if (symbol->symbol_type == VARIABLE) {
                return (SemanticFlow){symbol->data_type, true};
            }
            if (symbol->symbol_type != FUNCTION) {
                print_error(ERR_INTERNAL);
                return (SemanticFlow){UNKNOWN, false};
            }
            bool can_complete = semantic_check_arguments(NULL, &symbol->details.function, context);
            DataType type = semantic_resolve_function(symbol, name, context);
            return (SemanticFlow){type, can_complete};
        }

        case AST_FUNC_CALL: {
            const char *name = node->data.func_call.name;
            SymbolData *symbol = semantic_require_function(context->scopes, name);
            bool can_complete = semantic_check_arguments(node->data.func_call.arg_lists,
                                                         &symbol->details.function, context);
            DataType type = semantic_resolve_function(symbol, name, context);
            return (SemanticFlow){type, can_complete};
        }

        case AST_MEMBER_ACCESS:
            return semantic_member_flow(node, context);

        case AST_INTERPOLATED_STRING:
            return semantic_interpolation_flow(node, context);

        case AST_UNARY_OP: {
            SemanticFlow operand = semantic_expression_flow(node->data.unary_op.operand, context);
            TokenType op = node->data.unary_op.op;
            /* A terminating operand produces no value to constrain the operator. */
            DataType operand_type =
                operand.can_complete ? operand.type : (op == TOKEN_NOT ? BOOLEAN : INT);
            DataType type = semantic_unary_result_type(op, operand_type);
            return (SemanticFlow){type, operand.can_complete};
        }

        case AST_BINARY_OP: {
            SemanticFlow left = semantic_expression_flow(node->data.binary_op.left, context);
            SemanticFlow right = semantic_expression_flow(node->data.binary_op.right, context);
            TokenType op = node->data.binary_op.op;
            bool logical = op == TOKEN_AND || op == TOKEN_OR;
            DataType fallback = logical ? BOOLEAN : INT;
            DataType left_type =
                left.can_complete ? left.type : (right.can_complete ? right.type : fallback);
            DataType right_type =
                right.can_complete ? right.type : (left.can_complete ? left.type : fallback);
            DataType type = semantic_binary_result_type(op, left_type, right_type);
            /* The right operand of && and || may be skipped. */
            bool can_complete = left.can_complete && (logical || right.can_complete);
            return (SemanticFlow){type, can_complete};
        }

        case AST_IF_STATEMENT:
            return semantic_if_flow(node, context, true, true);

        default:
            print_error(ERR_INTERNAL);
            return (SemanticFlow){UNKNOWN, false};
    }
}

/**
 * @brief Analyzes an expression and stores its resulting type into the node.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_expression_flow(ASTNode *node, SemanticContext *context) {
    SemanticFlow flow = semantic_expression_flow_impl(node, context);
    semantic_annotate(node, flow.type);
    return flow;
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks an assignment and reports whether its value evaluation completes.
 * @param[out] can_complete Whether the right-hand expression can complete normally.
 * @return Assignment compatibility; a terminating value needs no conversion.
 */
static TypeCompatibility semantic_assignment_flow(ASTNode *node, SemanticContext *context,
                                                  bool *can_complete) {
    *can_complete = false;
    if (!semantic_flow_context_valid(node, context) || node->type != AST_VAR_ASSIGN) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    SymbolData *target =
        semantic_require_assignment_target(context->scopes, node->data.var_assign.name);
    SemanticFlow actual = semantic_expression_flow(node->data.var_assign.expression, context);
    *can_complete = actual.can_complete;

    if (!actual.can_complete) {
        return TYPE_COMPATIBLE;
    }

    return semantic_check_assignment_type(target->data_type, actual.type);
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Registers a variable and tracks completion of its initializer.
 * @param[out] can_complete Whether the right-hand expression can complete normally.
 * @return Compatibility of the initializer with the registered variable type.
 */
static TypeCompatibility semantic_definition_flow(ASTNode *node, SemanticContext *context,
                                                  bool *can_complete) {
    *can_complete = false;
    if (!semantic_flow_context_valid(node, context) || node->type != AST_VAR_DEF) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    ScopeStack *scopes = context->scopes;
    semantic_check_new_local_name(scopes, node->data.var_def.name);
    SemanticFlow actual = semantic_expression_flow(node->data.var_def.expression, context);
    *can_complete = actual.can_complete;

    DataType declared = node->data.var_def.explicit_type;
    DataType variable_type = declared;
    TypeCompatibility compatibility = TYPE_COMPATIBLE;

    if (declared == UNKNOWN) {
        /* No normal result means no concrete initializer type can be inferred. */
        if (!actual.can_complete || !semantic_is_concrete_type(actual.type)) {
            print_error(ERR_TYPE);
            return TYPE_INCOMPATIBLE;
        }
        variable_type = actual.type;
    } else {
        if (!semantic_is_concrete_type(declared)) {
            print_error(ERR_TYPE);
            return TYPE_INCOMPATIBLE;
        }
        if (actual.can_complete) {
            compatibility = semantic_check_assignment_type(declared, actual.type);
        }
    }

    semantic_annotate(node, variable_type);

    SymResult result = symtable_add_var(scopes, node->data.var_def.name, variable_type,
                                        node->data.var_def.is_mutable);
    if (result == SYM_DUPLICATE) {
        print_error(ERR_REDEFINITION);
        return TYPE_INCOMPATIBLE;
    }
    if (result != SYM_OK) {
        print_error(ERR_INTERNAL);
        return TYPE_INCOMPATIBLE;
    }

    return compatibility;
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks every block statement and tracks its reachable normal result.
 * @param value_required Whether the caller needs the result value.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_current_body_flow(ASTNode *node, SemanticContext *context,
                                               bool value_required) {
    if (!semantic_flow_context_valid(node, context)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }
    if (node->type != AST_BLOCK) {
        return semantic_statement_flow(node, context, value_required);
    }
    SemanticFlow result = {UNIT, true};
    ASTNode *statement = node->data.block.statements;

    while (statement != NULL) {
        bool needs_value = value_required && result.can_complete && statement->next == NULL;
        SemanticFlow current = semantic_statement_flow(statement, context, needs_value);

        /* Unreachable statements are checked but cannot change the block result. */
        if (result.can_complete) {
            result = current;
        }
        statement = statement->next;
    }

    return result;
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks a block in a newly created local scope.
 * @param value_required Whether the caller needs the result value.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_block_flow(ASTNode *node, SemanticContext *context,
                                        bool value_required) {
    if (!semantic_flow_context_valid(node, context) || node->type != AST_BLOCK) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }
    if (!semantic_scope_push(context->scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }
    SemanticFlow result = semantic_current_body_flow(node, context, value_required);
    if (!semantic_scope_pop(context->scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }
    return result;
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks a statement and whether execution can continue after it.
 * @param value_required Whether the caller needs the result value.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_statement_flow(ASTNode *node, SemanticContext *context,
                                            bool value_required) {
    if (!semantic_flow_context_valid(node, context)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    switch (node->type) {
        case AST_RETURN:
            semantic_analyze_return(node, context);
            return (SemanticFlow){UNIT, false};

        case AST_VAR_DEF: {
            bool can_complete;
            semantic_definition_flow(node, context, &can_complete);
            return (SemanticFlow){UNIT, can_complete};
        }

        case AST_VAR_ASSIGN: {
            bool can_complete;
            semantic_assignment_flow(node, context, &can_complete);
            return (SemanticFlow){UNIT, can_complete};
        }

        case AST_BLOCK:
            return semantic_block_flow(node, context, value_required);
        case AST_IF_STATEMENT:
            return semantic_if_flow(node, context, value_required, false);
        case AST_WHILE_LOOP:
            return semantic_while_flow(node, context);
        case AST_FOR_LOOP:
            return semantic_for_flow(node, context);

        case AST_LITERAL_INT:
        case AST_LITERAL_DOUBLE:
        case AST_LITERAL_STRING:
        case AST_LITERAL_BOOLEAN:
        case AST_LITERAL_UNIT:
        case AST_IDENTIFIER:
        case AST_UNARY_OP:
        case AST_BINARY_OP:
        case AST_FUNC_CALL:
        case AST_INTERPOLATED_STRING:
        case AST_MEMBER_ACCESS:
            return semantic_expression_flow(node, context);

        default:
            print_error(ERR_INTERNAL);
            return (SemanticFlow){UNKNOWN, false};
    }
}

/**
 * @brief Analyzes a body in its own scope while preserving completion information.
 * @param value_required Whether the caller needs the result value.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_body_flow(ASTNode *node, SemanticContext *context,
                                       bool value_required) {
    if (!semantic_flow_context_valid(node, context)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    if (node->type == AST_BLOCK) {
        return semantic_block_flow(node, context, value_required);
    }

    ScopeStack *scopes = context->scopes;
    if (!semantic_scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticFlow result = semantic_statement_flow(node, context, value_required);
    if (!semantic_scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    return result;
}

/**
 * @brief Merges only branches that complete normally into the conditional value.
 * @param value_required Whether the caller needs the result value.
 * @param require_else Whether an else branch is mandatory for this use of if.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_if_flow(ASTNode *node, SemanticContext *context, bool value_required,
                                     bool require_else) {
    if (!semantic_flow_context_valid(node, context) || node->type != AST_IF_STATEMENT) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticFlow condition = semantic_expression_flow(node->data.if_statement.condition, context);
    if (condition.can_complete && condition.type != BOOLEAN) {
        print_error(ERR_TYPE);
        return (SemanticFlow){UNKNOWN, false};
    }
    if (require_else && node->data.if_statement.else_block == NULL) {
        print_error(ERR_SYNTAX);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticFlow then_result =
        semantic_body_flow(node->data.if_statement.then_block, context, value_required);
    SemanticFlow else_result = {UNIT, true};
    if (node->data.if_statement.else_block != NULL) {
        else_result =
            semantic_body_flow(node->data.if_statement.else_block, context, value_required);
    }

    DataType type = UNIT;
    if (value_required) {
        if (then_result.can_complete && else_result.can_complete) {
            if (!semantic_common_type(then_result.type, else_result.type, &type)) {
                print_error(ERR_TYPE);
                return (SemanticFlow){UNKNOWN, false};
            }
        } else if (then_result.can_complete) {
            type = then_result.type;
        } else if (else_result.can_complete) {
            type = else_result.type;
        }
    }

    bool can_complete =
        condition.can_complete && (then_result.can_complete || else_result.can_complete);
    return (SemanticFlow){type, can_complete};
}

/**
 * @brief Checks a while body without assuming the loop executes.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_while_flow(ASTNode *node, SemanticContext *context) {
    if (!semantic_flow_context_valid(node, context) || node->type != AST_WHILE_LOOP) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticFlow condition = semantic_expression_flow(node->data.while_loop.condition, context);
    if (condition.can_complete && condition.type != BOOLEAN) {
        print_error(ERR_TYPE);
        return (SemanticFlow){UNKNOWN, false};
    }

    (void)semantic_body_flow(node->data.while_loop.body, context, false);
    return (SemanticFlow){UNIT, condition.can_complete};
}

/**
 * @brief Checks a for loop without treating a body return as guaranteed.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_for_flow(ASTNode *node, SemanticContext *context) {
    if (!semantic_flow_context_valid(node, context) || node->type != AST_FOR_LOOP) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    bool can_complete = semantic_check_for_range(node, context);
    ScopeStack *scopes = context->scopes;
    if (!semantic_scope_push(scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    if (symtable_add_var(scopes, node->data.for_loop.iterator_name, INT, false) != SYM_OK) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    ASTNode *guard = node->data.for_loop.guards;
    while (guard != NULL) {
        SemanticFlow result = semantic_expression_flow(guard, context);
        if (result.can_complete && result.type != BOOLEAN) {
            print_error(ERR_TYPE);
            return (SemanticFlow){UNKNOWN, false};
        }
        guard = guard->next;
    }

    (void)semantic_current_body_flow(node->data.for_loop.body, context, false);
    if (!semantic_scope_pop(scopes)) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    return (SemanticFlow){UNIT, can_complete};
}

/* AI-assisted control-flow changes; see the prompt summary
 * above SemanticFlow. */

/**
 * @brief Checks a member receiver, arguments and resulting type.
 * @return Result type and whether evaluation can complete normally.
 */
static SemanticFlow semantic_member_flow(ASTNode *node, SemanticContext *context) {
    if (!semantic_flow_context_valid(node, context) || node->type != AST_MEMBER_ACCESS ||
        node->data.member_access.member_name == NULL) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    SemanticFlow receiver = semantic_expression_flow(node->data.member_access.object, context);

    if (!receiver.can_complete) {
        /* No receiver value exists, but argument expressions still need checking. */
        ASTNode *list = node->data.member_access.arg_lists;
        while (list != NULL) {
            if (list->type != AST_ARG_LIST) {
                print_error(ERR_INTERNAL);
                return (SemanticFlow){UNKNOWN, false};
            }
            ASTNode *argument = list->data.arg_list.arguments;
            while (argument != NULL) {
                (void)semantic_expression_flow(argument, context);
                argument = argument->next;
            }
            list = list->next;
        }
        return (SemanticFlow){UNKNOWN, false};
    }

    if (!semantic_is_concrete_type(receiver.type)) {
        print_error(ERR_TYPE);
        return (SemanticFlow){UNKNOWN, false};
    }

    const char *name = node->data.member_access.member_name;
    SymbolData *symbol = symtable_find_ext_method(context->scopes, receiver.type, name);

    if (symbol == NULL) {
        print_error(ERR_UNDEFINED);
        return (SemanticFlow){UNKNOWN, false};
    }

    if (symbol->symbol_type != FUNCTION || !symbol->details.function.is_extension) {
        print_error(ERR_INTERNAL);
        return (SemanticFlow){UNKNOWN, false};
    }

    bool arguments_complete = semantic_check_arguments(node->data.member_access.arg_lists,
                                                       &symbol->details.function, context);

    DataType type = semantic_resolve_function(symbol, name, context);

    return (SemanticFlow){type, receiver.can_complete && arguments_complete};
}

/**
 * @brief Finds the single entry function and rejects entry parameters.
 * @return Borrowed pointer to the validated entry function in the AST.
 */
static ASTNode *semantic_require_main(ASTNode *program, const ScopeStack *scopes) {
    ASTNode *entry = NULL;
    ASTNode *declaration = program->data.program.declarations;

    while (declaration != NULL) {
        if (declaration->type != AST_FUNCTION_DEF) {
            print_error(ERR_SYNTAX);
            return NULL;
        }

        if (declaration->data.function_def.is_main) {
            if (entry != NULL) {
                print_error(ERR_REDEFINITION);
                return NULL;
            }
            entry = declaration;
        }

        declaration = declaration->next;
    }

    if (entry == NULL) {
        print_error(ERR_UNDEFINED);
        return NULL;
    }

    if (entry->data.function_def.extension_receiver != NULL) {
        print_error(ERR_FUNCTION_CALL);
        return NULL;
    }

    SymbolData *symbol = semantic_require_symbol(scopes, entry->data.function_def.name);

    if (symbol->symbol_type != FUNCTION) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    if (symbol->details.function.parameter_count != 0) {
        print_error(ERR_FUNCTION_CALL);
        return NULL;
    }

    return entry;
}

/**
 * @brief Initializes symbols, checks the program and returns its entry function.
 * @param program Program AST.
 * @param scopes Empty, zero-initialized stack; caller destroys it after successful use.
 * @return Borrowed pointer to the entry function in the AST.
 */
ASTNode *semantic_analyze_program(ASTNode *program, ScopeStack *scopes) {
    if (program == NULL || program->type != AST_PROGRAM || scopes == NULL || scopes->top != NULL) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    if (!scope_init(scopes)) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    semantic_track(scopes->top, semantic_release_scope);

    if (!symtable_init_builtins(scopes)) {
        print_error(ERR_INTERNAL);
        return NULL;
    }

    semantic_register_functions(program, scopes);
    ASTNode *entry = semantic_require_main(program, scopes);

    SemanticContext context = {.scopes = scopes, .program = program};

    semantic_analyze_functions(&context);

    SymbolData *symbol = semantic_require_symbol(scopes, entry->data.function_def.name);

    if (symbol->details.function.return_type != UNIT) {
        print_error(ERR_TYPE);
        return NULL;
    }

    /* Successful analysis transfers the global scope to the caller. */
    semantic_untrack(scopes->top);

    return entry;
}
