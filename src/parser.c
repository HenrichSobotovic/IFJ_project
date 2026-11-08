/**
 * @file parser.c
 * @brief Implementation of the syntax analyzer.
 *
 * @author Matej Sedliak (xsedlim00) and Henrich Sobotovic (xsoboth00)
 * @date 17.10.2026
 */

#include "parser.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "expr_parser.h"
#include "lexer.h"
#include "token.h"

Token current_token;

TokenType previous_token_type = TOKEN_EOF;
static TokenType last_token_type = TOKEN_EOF;

static Token held_token;
static bool has_held_token = false;

typedef struct ParserStringNode {
    char *value;
    struct ParserStringNode *next;
} ParserStringNode;

static ParserStringNode *parser_strings;

typedef struct ParserASTNode {
    ASTNode *node;
    bool is_root;
    struct ParserASTNode *next;
} ParserASTNode;

static ParserASTNode *parser_ast_nodes;

static ASTNode *parse_expression_node(void);
static ASTNode *parse_more_ifs_ast(void);
static ASTNode *parse_more_ifs_multiline_ast(void);
static void parser_syntax_error(void);
static void match(TokenType expected_token_type);

static ASTNode *track_ast_node(ASTNode *node) {
    ParserASTNode *entry;

    if (node == NULL) {
        return NULL;
    }
    entry = malloc(sizeof(*entry));
    if (entry == NULL) {
        print_error(ERR_INTERNAL);
    }
    entry->node = node;
    entry->is_root = true;
    entry->next = parser_ast_nodes;
    parser_ast_nodes = entry;
    return node;
}

static void untrack_ast_node(ASTNode *node) {
    ParserASTNode **entry = &parser_ast_nodes;

    while (*entry != NULL) {
        if ((*entry)->node == node) {
            ParserASTNode *released = *entry;
            *entry = released->next;
            free(released);
            return;
        }
        entry = &(*entry)->next;
    }
}

static bool ast_contains_node(const ASTNode *root, const ASTNode *target) {
    if (root == NULL) {
        return false;
    }
    if (root == target) {
        return true;
    }
    if (ast_contains_node(root->next, target)) {
        return true;
    }
    switch (root->type) {
        case AST_PROGRAM:
            return ast_contains_node(root->data.program.declarations, target);
        case AST_FUNCTION_DEF:
            return ast_contains_node(root->data.function_def.param_lists, target) ||
                   ast_contains_node(root->data.function_def.body, target) ||
                   ast_contains_node(root->data.function_def.extension_receiver, target);
        case AST_RETURN:
            return ast_contains_node(root->data.return_stmt.expression, target);
        case AST_VAR_DEF:
            return ast_contains_node(root->data.var_def.expression, target);
        case AST_VAR_ASSIGN:
            return ast_contains_node(root->data.var_assign.expression, target);
        case AST_IF_STATEMENT:
            return ast_contains_node(root->data.if_statement.condition, target) ||
                   ast_contains_node(root->data.if_statement.then_block, target) ||
                   ast_contains_node(root->data.if_statement.else_block, target);
        case AST_WHILE_LOOP:
            return ast_contains_node(root->data.while_loop.condition, target) ||
                   ast_contains_node(root->data.while_loop.body, target);
        case AST_FOR_LOOP:
            return ast_contains_node(root->data.for_loop.from, target) ||
                   ast_contains_node(root->data.for_loop.to_or_until, target) ||
                   ast_contains_node(root->data.for_loop.step, target) ||
                   ast_contains_node(root->data.for_loop.guards, target) ||
                   ast_contains_node(root->data.for_loop.body, target);
        case AST_BLOCK:
            return ast_contains_node(root->data.block.statements, target);
        case AST_BINARY_OP:
            return ast_contains_node(root->data.binary_op.left, target) ||
                   ast_contains_node(root->data.binary_op.right, target);
        case AST_UNARY_OP:
            return ast_contains_node(root->data.unary_op.operand, target);
        case AST_FUNC_CALL:
            return ast_contains_node(root->data.func_call.arg_lists, target);
        case AST_MEMBER_ACCESS:
            return ast_contains_node(root->data.member_access.object, target) ||
                   ast_contains_node(root->data.member_access.arg_lists, target);
        case AST_PARAM_LIST:
            return ast_contains_node(root->data.param_list.parameters, target);
        case AST_ARG_LIST:
            return ast_contains_node(root->data.arg_list.arguments, target);
        case AST_INTERPOLATED_STRING:
            return ast_contains_node(root->data.interpolated_string.parts, target);
        case AST_LITERAL_UNIT:
            return false;
        default:
            return false;
    }
}

static void clear_ast_tracking(void) {
    while (parser_ast_nodes != NULL) {
        ParserASTNode *entry = parser_ast_nodes;
        parser_ast_nodes = entry->next;
        free(entry);
    }
}

static void free_tracked_ast(void) {
    ParserASTNode *entry;
    ParserASTNode *other;
    bool is_child;

    for (entry = parser_ast_nodes; entry != NULL; entry = entry->next) {
        is_child = false;
        for (other = parser_ast_nodes; other != NULL; other = other->next) {
            if (other != entry && ast_contains_node(other->node, entry->node)) {
                is_child = true;
                break;
            }
        }
        entry->is_root = !is_child;
    }
    for (entry = parser_ast_nodes; entry != NULL; entry = entry->next) {
        if (entry->is_root) {
            free_ast(entry->node);
        }
    }
    clear_ast_tracking();
}

/**
 * @brief Copies a token string while registering it for parser-error cleanup.
 * @param value Source string.
 * @return Allocated copy.
 */
static char *duplicate_parser_string(const char *value) {
    size_t length;
    char *copy;
    ParserStringNode *entry;

    if (value == NULL) {
        parser_syntax_error();
    }
    length = strlen(value) + 1;
    copy = malloc(length);
    if (copy == NULL) {
        print_error(ERR_INTERNAL);
    }
    memcpy(copy, value, length);
    entry = malloc(sizeof(*entry));
    if (entry == NULL) {
        free(copy);
        print_error(ERR_INTERNAL);
    }
    entry->value = copy;
    entry->next = parser_strings;
    parser_strings = entry;
    return copy;
}

static void release_parser_string(char *value) {
    ParserStringNode **entry = &parser_strings;

    while (*entry != NULL) {
        if ((*entry)->value == value) {
            ParserStringNode *released = *entry;
            *entry = released->next;
            free(released->value);
            free(released);
            return;
        }
        entry = &(*entry)->next;
    }
}

static char *consume_identifier(void) {
    char *name;

    if (current_token.type != TOKEN_IDENTIFIER) {
        parser_syntax_error();
    }
    name = duplicate_parser_string(current_token.attribute.string_value);
    match(TOKEN_IDENTIFIER);
    return name;
}

/**
 * @brief Releases parser tokens and reports a syntax error.
 */
static void parser_syntax_error(void) {
    parser_cleanup_tokens();
    print_error(ERR_SYNTAX);
}

/**
 * @brief remembers the type of the token before the returned one.
 * At the start there is no previous token, so TOKEN_EOF is used as an initial value.
 * @param token token that is returned to the parser.
 * @return the same token.
 */
static Token remember_token(Token token) {
    previous_token_type = last_token_type;
    last_token_type = token.type;
    return token;
}

/**
 * @brief returns the next token from the lexer.
 * EOL is skipped if the next token is else, because else cannot start a new statement.
 * Otherwise the token after EOL is saved and returned in the next call.
 * @return next token for the parser.
 */
Token get_next_token(void) {
    if (has_held_token) {
        has_held_token = false;
        return remember_token(held_token);
    }

    Token token = get_token();

    if (token.type == TOKEN_EOL) {
        Token next = get_token();
        while (next.type == TOKEN_EOL) {
            free_token(&next);
            next = get_token();
        }
        if (next.type == TOKEN_KW_ELSE) {
            free_token(&token);
            return remember_token(next);
        }

        held_token = next;
        has_held_token = true;
    }

    return remember_token(token);
}

void parser_cleanup_tokens(void) {
    free_token(&current_token);
    current_token.type = TOKEN_EOF;
    if (has_held_token) {
        free_token(&held_token);
        has_held_token = false;
    }
    held_token.type = TOKEN_EOF;
    previous_token_type = TOKEN_EOF;
    last_token_type = TOKEN_EOF;
    while (parser_strings != NULL) {
        ParserStringNode *released = parser_strings;
        parser_strings = released->next;
        free(released->value);
        free(released);
    }
    free_tracked_ast();
}

/**
 * @brief checks if the current token has the expected type and loads the next token.
 * If the type is different, the syntax error is printed.
 * @param expected_token_type type that the current token must have.
 */
static void match(TokenType expected_token_type) {
    if (current_token.type == expected_token_type) {
        free_token(&current_token);
        current_token = get_next_token();
    } else {
        parser_syntax_error();
    }
}

/**
 * @brief starts the syntax analysis of the whole program.
 */
ASTNode *parse_program(void) {
    static bool cleanup_registered = false;
    ASTNode *program;

    if (!cleanup_registered) {
        if (atexit(parser_cleanup_tokens) != 0) {
            print_error(ERR_INTERNAL);
        }
        cleanup_registered = true;
    }
    current_token = get_next_token();
    parse_prolog();
    program = track_ast_node(create_program_node(parse_functions()));
    match(TOKEN_EOF);
    clear_ast_tracking();
    parser_cleanup_tokens();
    return program;
}

/**
 * @brief parses the prolog of the program, it must be exactly "import ifj26.*" and the end of line.
 * Syntax error if the identifier is not ifj26.
 */
void parse_prolog(void) {
    while (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    }
    match(TOKEN_KW_IMPORT);

    if (current_token.type == TOKEN_IDENTIFIER && current_token.attribute.string_value != NULL &&
        strcmp(current_token.attribute.string_value, "ifj26") == 0) {
        match(TOKEN_IDENTIFIER);
    } else {
        parser_syntax_error();
    }

    match(TOKEN_DOT);
    match(TOKEN_MUL);
    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else if (current_token.type != TOKEN_EOF) {
        parser_syntax_error();
    }
}

/**
 * @brief parses the list of top level definitions.
 * Each definition is a function or an extension. The list ends on any other token.
 */
ASTNode *parse_functions(void) {
    ASTNode *functions;
    ASTNode *tail;
    bool is_main;

    while (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    }
    if (current_token.type == TOKEN_ANNOT_MAIN || current_token.type == TOKEN_KW_DEF) {
        is_main = parse_main_annotation();
        functions = parse_function_def(is_main, NULL);
        functions->next = parse_functions();
        return functions;
    }
    if (current_token.type == TOKEN_KW_EXT) {
        functions = parse_extension_def();
        if (functions == NULL) {
            return parse_functions();
        }
        tail = functions;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = parse_functions();
        return functions;
    }
    return NULL;
}

/**
 * @brief parses the extension definition.
 */
ASTNode *parse_extension_def(void) {
    char *receiver_name;
    DataType receiver_type;
    ASTNode *receiver;
    ASTNode *functions;

    match(TOKEN_KW_EXT);
    match(TOKEN_LPAREN);
    receiver_name = consume_identifier();
    match(TOKEN_COLON);
    receiver_type = parse_type();
    match(TOKEN_RPAREN);
    receiver = track_ast_node(create_parameter_node(receiver_name, receiver_type));
    release_parser_string(receiver_name);
    functions = parse_body_of_extension(receiver);
    untrack_ast_node(receiver);
    free_ast(receiver);
    return functions;
}

/**
 * @brief parses the definition of one function.
 */
ASTNode *parse_function_def(bool is_main, ASTNode *extension_receiver) {
    char *name;
    ASTNode *parameters;
    ASTNode *body;
    ASTNode *receiver_copy = NULL;
    DataType return_type;
    bool return_type_declared;

    match(TOKEN_KW_DEF);
    name = consume_identifier();
    parameters = parse_types_of_bracketing();
    return_type = parse_optional_return_type(&return_type_declared);
    match(TOKEN_ASSIGN);
    body = parse_function_types_of_lining();
    if (extension_receiver != NULL) {
        receiver_copy = track_ast_node(create_parameter_node(
            extension_receiver->data.parameter.name, extension_receiver->data.parameter.type));
    }
    ASTNode *function = track_ast_node(create_function_def_node(
        name, parameters, return_type, body, return_type_declared, receiver_copy, is_main));
    release_parser_string(name);
    return function;
}

/**
 * @brief chooses the form of the function body.
 */
ASTNode *parse_function_types_of_lining(void) {
    if (current_token.type == TOKEN_EOL) {
        return parse_function_multiline();
    } else {
        ASTNode *expression = parse_expression_or_if();
        parse_eol_or_not();
        return expression;
    }
}

/**
 * @brief parses the function body written as an indented block.
 */
ASTNode *parse_function_multiline(void) {
    ASTNode *first;
    ASTNode *rest;

    match(TOKEN_EOL);
    match(TOKEN_INDENT);
    if (current_token.type == TOKEN_DEDENT) {
        parser_syntax_error();
    }
    first = parse_statement();
    parse_end_of_statement();
    rest = parse_statement_list();
    first->next = rest;
    match(TOKEN_DEDENT);
    return track_ast_node(create_block_node(first));
}

/**
 * @brief parses the optional return type of the function (colon and type).
 */
DataType parse_optional_return_type(bool *out_declared) {
    *out_declared = false;
    if (current_token.type == TOKEN_COLON) {
        match(TOKEN_COLON);
        *out_declared = true;
        return parse_type();
    }
    return UNKNOWN;
}

/**
 * @brief parses zero or more parameter lists in brackets after the function name.
 * Every list is parsed recursively, so more lists can follow each other.
 */
ASTNode *parse_types_of_bracketing(void) {
    ASTNode *head = NULL;
    ASTNode *tail = NULL;

    if (current_token.type == TOKEN_LPAREN) {
        match(TOKEN_LPAREN);
        ASTNode *list = track_ast_node(create_param_list_node(parse_parameters_non_empty()));
        match(TOKEN_RPAREN);
        head = list;
        tail = list;
        tail->next = parse_types_of_bracketing();
    }
    return head;
}

/**
 * @brief parses the optional annotation @main before the function.
 */
bool parse_main_annotation(void) {
    if (current_token.type == TOKEN_ANNOT_MAIN) {
        match(TOKEN_ANNOT_MAIN);
        parse_main_types_of_lining();
        return true;
    }
    return false;
}

/**
 * @brief parses the optional end of line after the annotation @main.
 */
void parse_main_types_of_lining(void) {
    while (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    }
}

/**
 * @brief parses the parameter list if it is not empty.
 */
ASTNode *parse_parameters_non_empty(void) {
    char *name;
    DataType type;
    ASTNode *parameter;

    if (current_token.type == TOKEN_IDENTIFIER) {
        name = consume_identifier();
        match(TOKEN_COLON);
        type = parse_type();
        parameter = track_ast_node(create_parameter_node(name, type));
        release_parser_string(name);
        if (current_token.type == TOKEN_COMMA) {
            int comma_line = current_token.line;
            match(TOKEN_COMMA);
            if (current_token.type == TOKEN_IDENTIFIER) {
                parameter->next = parse_parameters_non_empty();
            } else if (current_token.type != TOKEN_RPAREN || current_token.line <= comma_line) {
                parser_syntax_error();
            }
        }
        return parameter;
    }
    return NULL;
}

/**
 * @brief parses a data type.
 * Allowed types are String, Int, Double, Unit and Boolean, otherwise the syntax error is printed.
 */
DataType parse_type(void) {
    switch (current_token.type) {
        case TOKEN_KW_STRING:
            match(current_token.type);
            return STRING;
        case TOKEN_KW_INT:
            match(current_token.type);
            return INT;
        case TOKEN_KW_DOUBLE:
            match(current_token.type);
            return DOUBLE;
        case TOKEN_KW_UNIT:
            match(current_token.type);
            return UNIT;
        case TOKEN_KW_BOOLEAN:
            match(current_token.type);
            return BOOLEAN;
        default:
            parser_syntax_error();
            return UNKNOWN;
    }
}

/**
 * @brief parses the body of the extension.
 */
ASTNode *parse_body_of_extension(ASTNode *receiver) {
    ASTNode *functions;
    ASTNode *tail;

    if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
        match(TOKEN_INDENT);
        functions = parse_function_def(false, receiver);
        tail = functions;
        tail->next = parse_extension_methods(receiver);
        match(TOKEN_DEDENT);
    } else {
        functions = parse_function_def(false, receiver);
    }
    return functions;
}

/**
 * @brief parses the other methods inside the block of the extension.
 */
ASTNode *parse_extension_methods(ASTNode *receiver) {
    ASTNode *function;

    while (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    }
    if (current_token.type == TOKEN_KW_DEF) {
        function = parse_function_def(false, receiver);
        function->next = parse_extension_methods(receiver);
        return function;
    }
    return NULL;
}

/**
 * @brief parses the statements of a block until the token DEDENT.
 * Every statement is followed by its end.
 */
ASTNode *parse_statement_list(void) {
    ASTNode *statement;
    ASTNode *rest;

    while (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    }
    if (current_token.type == TOKEN_DEDENT) {
        return NULL;
    }
    statement = parse_statement();
    parse_end_of_statement();
    rest = parse_statement_list();
    if (statement == NULL) {
        return rest;
    }
    statement->next = rest;
    return statement;
}

/**
 * @brief chooses the kind of the statement by the first token and parses it.
 * Any token that is not a keyword of a statement starts an expression statement.
 */
ASTNode *parse_statement(void) {
    switch (current_token.type) {
        case TOKEN_KW_IF:
            return parse_if_statement();
        case TOKEN_KW_WHILE:
            return parse_while_statement();
        case TOKEN_KW_VAL:
            return parse_val_statement();
        case TOKEN_KW_VAR:
            return parse_var_statement();
        case TOKEN_KW_RETURN:
            return parse_return_statement();
        case TOKEN_KW_FOR:
            return parse_for_statement();
        default:
            return parse_expression_statement();
    }
}

/**
 * @brief parses the if statement, it is a condition, the keyword then, a body and the optional
 * else.
 */
ASTNode *parse_if_statement(void) {
    ASTNode *condition;
    ASTNode *then_block;

    match(TOKEN_KW_IF);
    condition = parse_expression_node();
    match(TOKEN_KW_THEN);
    then_block = parse_body_of_statement();
    return track_ast_node(create_if_node(condition, then_block, parse_else_or_not()));
}

/**
 * @brief parses the if used as an expression, the part else is required.
 * If else is followed by another if, it is parsed as an if expression too,
 * so every level must have its own else.
 */
static ASTNode *parse_if_expression(void) {
    ASTNode *condition;
    ASTNode *then_block;
    ASTNode *else_block;

    match(TOKEN_KW_IF);
    condition = parse_expression_node();
    match(TOKEN_KW_THEN);
    then_block = parse_body_of_statement();
    match(TOKEN_KW_ELSE);

    if (current_token.type == TOKEN_KW_IF) {
        else_block = parse_if_expression();
    } else {
        else_block = parse_body_of_statement();
    }
    return track_ast_node(create_if_node(condition, then_block, else_block));
}

/**
 * @brief parses the optional else part of the if statement.
 */
ASTNode *parse_else_or_not(void) {
    if (current_token.type == TOKEN_KW_ELSE) {
        match(TOKEN_KW_ELSE);
        return parse_body_of_statement();
    }
    return NULL;
}

/**
 * @brief parses the while loop, it is a condition, the keyword do and a body.
 */
ASTNode *parse_while_statement(void) {
    ASTNode *condition;

    match(TOKEN_KW_WHILE);
    condition = parse_expression_node();
    match(TOKEN_KW_DO);
    return track_ast_node(create_while_node(condition, parse_body_of_statement()));
}

/**
 * @brief parses the definition of an immutable variable.
 */
ASTNode *parse_val_statement(void) {
    char *name;
    DataType type;
    ASTNode *initializer;

    match(TOKEN_KW_VAL);
    name = consume_identifier();
    type = parse_type_of_val_var();
    match(TOKEN_ASSIGN);
    initializer = parse_expression_or_if();
    ASTNode *node = track_ast_node(create_var_def_node(name, false, type, initializer));
    release_parser_string(name);
    return node;
}

/**
 * @brief parses the definition of a mutable variable.
 */
ASTNode *parse_var_statement(void) {
    char *name;
    DataType type;
    ASTNode *initializer;

    match(TOKEN_KW_VAR);
    name = consume_identifier();
    type = parse_type_of_val_var();
    match(TOKEN_ASSIGN);
    initializer = parse_expression_or_if();
    ASTNode *node = track_ast_node(create_var_def_node(name, true, type, initializer));
    release_parser_string(name);
    return node;
}

/**
 * @brief parses the optional type of a variable (colon and type).
 */
DataType parse_type_of_val_var(void) {
    if (current_token.type == TOKEN_COLON) {
        match(TOKEN_COLON);
        return parse_type();
    }
    return UNKNOWN;
}

/**
 * @brief parses the return statement with the optional return value.
 */
ASTNode *parse_return_statement(void) {
    match(TOKEN_KW_RETURN);
    return track_ast_node(create_return_node(parse_return_value()));
}

/**
 * @brief parses the optional value of return.
 */
ASTNode *parse_return_value(void) {
    if (current_token.type == TOKEN_EOL || current_token.type == TOKEN_SEMICOLON ||
        current_token.type == TOKEN_DEDENT || current_token.type == TOKEN_KW_ELSE) {
        return NULL;
    } else {
        return parse_expression_or_if();
    }
}

/**
 * @brief parses the for loop, it is a header, the keyword do and a body.
 */
ASTNode *parse_for_statement(void) {
    char *iterator_name;
    ASTNode *from;
    ASTNode *to_or_until;
    ASTNode *step = NULL;
    ASTNode *guards;
    ASTNode *body;
    bool is_until;
    bool multiline = false;

    match(TOKEN_KW_FOR);
    if (current_token.type == TOKEN_EOL) {
        multiline = true;
        match(TOKEN_EOL);
        match(TOKEN_INDENT);
    }
    iterator_name = consume_identifier();
    match(TOKEN_LARROW);
    from = parse_expression_node();
    if (current_token.type != TOKEN_IDENTIFIER || current_token.attribute.string_value == NULL ||
        (strcmp(current_token.attribute.string_value, "to") != 0 &&
         strcmp(current_token.attribute.string_value, "until") != 0)) {
        parser_syntax_error();
    }
    is_until = strcmp(current_token.attribute.string_value, "until") == 0;
    match(TOKEN_IDENTIFIER);
    to_or_until = parse_expression_node();
    if (current_token.type == TOKEN_IDENTIFIER && current_token.attribute.string_value != NULL &&
        strcmp(current_token.attribute.string_value, "by") == 0) {
        match(TOKEN_IDENTIFIER);
        step = parse_expression_node();
    }
    if (multiline) {
        match(TOKEN_EOL);
        guards = parse_more_ifs_multiline_ast();
        match(TOKEN_DEDENT);
    } else {
        guards = parse_more_ifs_ast();
    }
    match(TOKEN_KW_DO);
    body = parse_body_of_statement();
    ASTNode *node = track_ast_node(
        create_for_loop_node(iterator_name, from, to_or_until, is_until, step, guards, body));
    release_parser_string(iterator_name);
    return node;
}

/**
 * @brief parses zero or more guards of the for loop (if and an expression).
 */
static ASTNode *parse_more_ifs_ast(void) {
    ASTNode *condition;
    ASTNode *rest;

    if (current_token.type == TOKEN_KW_IF) {
        match(TOKEN_KW_IF);
        condition = parse_expression_node();
        rest = parse_more_ifs_ast();
        condition->next = rest;
        return condition;
    }
    return NULL;
}

/**
 * @brief parses zero or more guards of the multi-line for loop.
 * Every guard is on its own line.
 */
static ASTNode *parse_more_ifs_multiline_ast(void) {
    ASTNode *condition;
    ASTNode *rest;

    if (current_token.type != TOKEN_KW_IF) {
        return NULL;
    }
    match(TOKEN_KW_IF);
    condition = parse_expression_node();
    match(TOKEN_EOL);
    rest = parse_more_ifs_multiline_ast();
    condition->next = rest;
    return condition;
}

/**
 * @brief parses a statement that is only an expression and if '=' follows, it is an assignment.
 */
ASTNode *parse_expression_statement(void) {
    ASTNode *expression = parse_expression_node();

    if (current_token.type == TOKEN_ASSIGN) {
        ASTNode *assignment;
        if (expression->type != AST_IDENTIFIER) {
            untrack_ast_node(expression);
            free_ast(expression);
            parser_syntax_error();
        }
        match(TOKEN_ASSIGN);
        assignment = track_ast_node(
            create_var_assign_node(expression->data.identifier.name, parse_expression_or_if()));
        untrack_ast_node(expression);
        free_ast(expression);
        return assignment;
    }
    return expression;
}

/**
 * @brief parses the right side where an if can be used as an expression.
 */
ASTNode *parse_expression_or_if(void) {
    if (current_token.type == TOKEN_KW_IF) {
        return parse_if_expression();
    }
    return parse_expression_node();
}

/**
 * @brief parses the body of if, while or for.
 */
ASTNode *parse_body_of_statement(void) {
    if (current_token.type == TOKEN_EOL) {
        ASTNode *first;
        ASTNode *rest;

        match(TOKEN_EOL);
        match(TOKEN_INDENT);
        if (current_token.type == TOKEN_DEDENT) {
            parser_syntax_error();
        }
        first = parse_statement();
        parse_end_of_statement();
        rest = parse_statement_list();
        first->next = rest;
        match(TOKEN_DEDENT);
        return track_ast_node(create_block_node(first));
    }
    return parse_statement();
}

/**
 * @brief parses the end of a statement.
 * It is a semicolon with the optional end of line, or the end of line.
 * No additional separator is required after a block (DEDENT), before DEDENT, or before EOF.
 */
void parse_end_of_statement(void) {
    if (current_token.type == TOKEN_SEMICOLON) {
        match(TOKEN_SEMICOLON);
        if (current_token.type == TOKEN_EOL) {
            match(TOKEN_EOL);
        }
    } else if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else if (current_token.type != TOKEN_DEDENT && current_token.type != TOKEN_EOF &&
               previous_token_type != TOKEN_DEDENT) {
        parser_syntax_error();
    }
}

/**
 * @brief parses the optional end of line after a single-line function body.
 * No additional separator is required after a block (DEDENT), before DEDENT, or before EOF.
 */
void parse_eol_or_not(void) {
    if (current_token.type == TOKEN_SEMICOLON) {
        match(TOKEN_SEMICOLON);
        if (current_token.type == TOKEN_EOL) {
            match(TOKEN_EOL);
        }
    } else if (current_token.type == TOKEN_EOL) {
        match(TOKEN_EOL);
    } else if (current_token.type != TOKEN_DEDENT && current_token.type != TOKEN_EOF &&
               previous_token_type != TOKEN_DEDENT) {
        parser_syntax_error();
    }
}

/**
 * @brief Parses one expression using the precedence parser.
 * @return Parsed expression node, or NULL on syntax failure.
 */
static ASTNode *parse_expression_node(void) {
    ASTNode *expression = parse_expression_ast(&current_token);

    if (expression == NULL) {
        parser_syntax_error();
    }
    return track_ast_node(expression);
}
