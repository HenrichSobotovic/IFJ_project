/**
 * @file test_expr.c
 * @brief Unit tests for expression parser, stack, and precedence table modules.
 */

#define _GNU_SOURCE
#include <assert.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/ast.h"
#include "../src/error.h"
#include "../src/expr_parser.h"
#include "../src/expr_stack.h"
#include "../src/expr_table.h"
#include "../src/lexer.h"
#include "../src/token.h"

// Forward declaration of get_next_token (provided by parser or test fallback)
Token get_next_token(void);
__attribute__((weak)) Token get_next_token(void) {
    return get_token();
}

// Simple test framework counters
static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(cond, msg)                                              \
    do {                                                                    \
        tests_run++;                                                        \
        if (cond) {                                                         \
            tests_passed++;                                                 \
        } else {                                                            \
            tests_failed++;                                                 \
            fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
        }                                                                   \
    } while (0)

// Helper: pipe string into stdin and run parse_expression
static ASTNode *parse_expression_from_string(const char *input, Token *out_trailing_token) {
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        perror("pipe");
        return NULL;
    }

    // Write input into pipe write-end
    size_t len = strlen(input);
    if (write(pipefd[1], input, len) != (ssize_t)len) {
        perror("write");
        close(pipefd[0]);
        close(pipefd[1]);
        return NULL;
    }
    close(pipefd[1]);

    // Save and redirect stdin
    int saved_stdin = dup(STDIN_FILENO);
    dup2(pipefd[0], STDIN_FILENO);
    close(pipefd[0]);

    // Clear stdio buffer and EOF flag on stdin
    clearerr(stdin);
    setvbuf(stdin, NULL, _IONBF, 0);

    // Prime the first token
    Token current_token = get_next_token();

    // Parse expression
    ASTNode *root = parse_expression_ast(&current_token);

    if (out_trailing_token != NULL) {
        *out_trailing_token = current_token;
    } else {
        free_token(&current_token);
    }

    // Drain remaining tokens until EOF so lexer resets internal state
    Token drain_tok;
    do {
        drain_tok = get_next_token();
        free_token(&drain_tok);
    } while (drain_tok.type != TOKEN_EOF);

    // Restore stdin
    dup2(saved_stdin, STDIN_FILENO);
    close(saved_stdin);

    return root;
}

/* ========================================================================= */
/*                      1. TEST EXPR_TABLE MODULE                            */
/* ========================================================================= */

static void test_expr_table_symbol_groups(void) {
    printf("Running test_expr_table_symbol_groups...\n");

    // Literals and identifiers -> PREC_I
    TEST_ASSERT(get_prec_symbol_group(TOKEN_INT_LITERAL, false) == PREC_I, "INT_LITERAL is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_DOUBLE_LITERAL, false) == PREC_I,
                "DOUBLE_LITERAL is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_STRING_LITERAL, false) == PREC_I,
                "STRING_LITERAL is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_BOOL_LITERAL, false) == PREC_I,
                "BOOL_LITERAL is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_IDENTIFIER, false) == PREC_I, "IDENTIFIER is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_STR_INTERP_QUOTE, false) == PREC_I,
                "STR_INTERP_QUOTE is PREC_I");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_KW_IF, true) == PREC_I, "Unary KW_IF is PREC_I");

    // Unary vs binary operators
    TEST_ASSERT(get_prec_symbol_group(TOKEN_NOT, false) == PREC_UNARY, "NOT is PREC_UNARY");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_MINUS, true) == PREC_UNARY,
                "Unary MINUS is PREC_UNARY");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_PLUS, true) == PREC_UNARY, "Unary PLUS is PREC_UNARY");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_MINUS, false) == PREC_ADD, "Binary MINUS is PREC_ADD");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_PLUS, false) == PREC_ADD, "Binary PLUS is PREC_ADD");

    // Multiplicative
    TEST_ASSERT(get_prec_symbol_group(TOKEN_MUL, false) == PREC_MUL, "MUL is PREC_MUL");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_DIV, false) == PREC_MUL, "DIV is PREC_MUL");

    // Relational & Equality
    TEST_ASSERT(get_prec_symbol_group(TOKEN_LT, false) == PREC_REL, "LT is PREC_REL");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_GT, false) == PREC_REL, "GT is PREC_REL");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_LTE, false) == PREC_REL, "LTE is PREC_REL");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_GTE, false) == PREC_REL, "GTE is PREC_REL");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_EQ, false) == PREC_EQ, "EQ is PREC_EQ");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_NEQ, false) == PREC_EQ, "NEQ is PREC_EQ");

    // Boolean
    TEST_ASSERT(get_prec_symbol_group(TOKEN_AND, false) == PREC_AND, "AND is PREC_AND");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_OR, false) == PREC_OR, "OR is PREC_OR");

    // Parentheses
    TEST_ASSERT(get_prec_symbol_group(TOKEN_LPAREN, false) == PREC_LPAREN, "LPAREN is PREC_LPAREN");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_RPAREN, false) == PREC_RPAREN, "RPAREN is PREC_RPAREN");

    // Delimiters -> PREC_DOLLAR
    TEST_ASSERT(get_prec_symbol_group(TOKEN_EOF, false) == PREC_DOLLAR, "EOF is PREC_DOLLAR");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_EOL, false) == PREC_DOLLAR, "EOL is PREC_DOLLAR");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_COMMA, false) == PREC_DOLLAR, "COMMA is PREC_DOLLAR");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_SEMICOLON, false) == PREC_DOLLAR,
                "SEMICOLON is PREC_DOLLAR");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_KW_THEN, false) == PREC_DOLLAR,
                "KW_THEN is PREC_DOLLAR");
    TEST_ASSERT(get_prec_symbol_group(TOKEN_KW_DO, false) == PREC_DOLLAR, "KW_DO is PREC_DOLLAR");
}

static void test_expr_table_precedence_rules(void) {
    printf("Running test_expr_table_precedence_rules...\n");

    // Precedence hierarchy
    // MUL has higher precedence than ADD
    TEST_ASSERT(get_prec_table_symbol(PREC_ADD, PREC_MUL) == '<', "ADD < MUL (shift MUL)");
    TEST_ASSERT(get_prec_table_symbol(PREC_MUL, PREC_ADD) == '>', "MUL > ADD (reduce MUL)");

    // Unary has higher precedence than MUL
    TEST_ASSERT(get_prec_table_symbol(PREC_MUL, PREC_UNARY) == '<', "MUL < UNARY (shift UNARY)");
    TEST_ASSERT(get_prec_table_symbol(PREC_UNARY, PREC_MUL) == '>', "UNARY > MUL (reduce UNARY)");

    // Left associativity of arithmetic operators
    TEST_ASSERT(get_prec_table_symbol(PREC_ADD, PREC_ADD) == '>', "ADD > ADD (left-assoc)");
    TEST_ASSERT(get_prec_table_symbol(PREC_MUL, PREC_MUL) == '>', "MUL > MUL (left-assoc)");

    // Right associativity of unary operators
    TEST_ASSERT(get_prec_table_symbol(PREC_UNARY, PREC_UNARY) == '<',
                "UNARY < UNARY (right-assoc)");

    // Non-associativity of relational and equality operators
    TEST_ASSERT(get_prec_table_symbol(PREC_REL, PREC_REL) == 'E', "REL vs REL is ERROR");
    TEST_ASSERT(get_prec_table_symbol(PREC_EQ, PREC_EQ) == 'E', "EQ vs EQ is ERROR");

    // Relational has higher precedence than Equality
    TEST_ASSERT(get_prec_table_symbol(PREC_REL, PREC_EQ) == '>', "REL > EQ (reduce REL)");
    TEST_ASSERT(get_prec_table_symbol(PREC_EQ, PREC_REL) == '<', "EQ < REL (shift REL)");

    // Logical AND and OR precedence & left-associativity
    TEST_ASSERT(get_prec_table_symbol(PREC_EQ, PREC_AND) == '>', "EQ > AND (reduce EQ)");
    TEST_ASSERT(get_prec_table_symbol(PREC_AND, PREC_EQ) == '<', "AND < EQ (shift EQ)");
    TEST_ASSERT(get_prec_table_symbol(PREC_AND, PREC_AND) == '>', "AND > AND (left-assoc)");
    TEST_ASSERT(get_prec_table_symbol(PREC_AND, PREC_OR) == '>', "AND > OR (reduce AND)");
    TEST_ASSERT(get_prec_table_symbol(PREC_OR, PREC_AND) == '<', "OR < AND (shift AND)");
    TEST_ASSERT(get_prec_table_symbol(PREC_OR, PREC_OR) == '>', "OR > OR (left-assoc)");

    // Invalid adjacent operand / paren combinations
    TEST_ASSERT(get_prec_table_symbol(PREC_I, PREC_I) == 'E', "I vs I is ERROR");
    TEST_ASSERT(get_prec_table_symbol(PREC_I, PREC_LPAREN) == 'E', "I vs LPAREN is ERROR");
    TEST_ASSERT(get_prec_table_symbol(PREC_RPAREN, PREC_I) == 'E', "RPAREN vs I is ERROR");

    // Parentheses matching
    TEST_ASSERT(get_prec_table_symbol(PREC_LPAREN, PREC_RPAREN) == '=',
                "LPAREN meets RPAREN is '='");
    TEST_ASSERT(get_prec_table_symbol(PREC_LPAREN, PREC_DOLLAR) == 'E',
                "Unclosed LPAREN at DOLLAR is ERROR");
    TEST_ASSERT(get_prec_table_symbol(PREC_DOLLAR, PREC_RPAREN) == 'E',
                "Unexpected RPAREN at DOLLAR is ERROR");

    // Accept condition
    TEST_ASSERT(get_prec_table_symbol(PREC_DOLLAR, PREC_DOLLAR) == 'O',
                "DOLLAR at DOLLAR is ACCEPT ('O')");
}

/* ========================================================================= */
/*                      2. TEST EXPR_STACK MODULE                            */
/* ========================================================================= */

static void test_expr_stack_operations(void) {
    printf("Running test_expr_stack_operations...\n");

    ExprStack stack;
    expr_stack_init(&stack);
    TEST_ASSERT(expr_stack_top(&stack) == NULL, "Empty stack top is NULL");
    TEST_ASSERT(expr_stack_find_top_term(&stack) == NULL, "Empty stack find_top_term is NULL");

    // Push Terminal '$'
    ExprStackItem dollar = {.type = EXPR_STACK_TERM, .prec_symbol_group = PREC_DOLLAR};
    TEST_ASSERT(expr_stack_push(&stack, dollar), "Push dollar succeeds");
    TEST_ASSERT(expr_stack_top(&stack) != NULL, "Top after push is not NULL");
    TEST_ASSERT(expr_stack_top(&stack)->type == EXPR_STACK_TERM, "Top is TERM");
    TEST_ASSERT(expr_stack_top(&stack)->prec_symbol_group == PREC_DOLLAR, "Top is DOLLAR");

    // Push Nonterminal 'E'
    ASTNode *dummy_node = create_int_literal_node(123);
    ExprStackItem nonterm = {.type = EXPR_STACK_NONTERM, .ast_node = dummy_node};
    TEST_ASSERT(expr_stack_push(&stack, nonterm), "Push nonterminal succeeds");
    TEST_ASSERT(expr_stack_top(&stack)->type == EXPR_STACK_NONTERM, "Top is now NONTERM");

    // find_top_term must skip NONTERM and find '$'
    ExprStackItem *top_term = expr_stack_find_top_term(&stack);
    TEST_ASSERT(top_term != NULL, "find_top_term found terminal");
    TEST_ASSERT(top_term->type == EXPR_STACK_TERM, "Found terminal is TERM");
    TEST_ASSERT(top_term->prec_symbol_group == PREC_DOLLAR, "Found terminal is DOLLAR");

    // Test insert shift '<' after top terminal
    // Stack is currently: $ (term) -> E (nonterm, top)
    // Inserting shift must place '<' between '$' and 'E'
    TEST_ASSERT(expr_stack_insert_shift_after_top_term(&stack), "Insert shift succeeds");

    // Top should still be nonterminal E
    TEST_ASSERT(expr_stack_top(&stack)->type == EXPR_STACK_NONTERM,
                "Top is still NONTERM after shift insert");

    // Pop nonterm E
    expr_stack_pop(&stack);
    free_ast(dummy_node);

    // Top should now be SHIFT '<'
    TEST_ASSERT(expr_stack_top(&stack)->type == EXPR_STACK_SHIFT, "Top is now SHIFT");

    // Pop SHIFT '<'
    expr_stack_pop(&stack);

    // Top should now be DOLLAR
    TEST_ASSERT(expr_stack_top(&stack)->type == EXPR_STACK_TERM, "Top is now DOLLAR");

    // Pop DOLLAR
    expr_stack_pop(&stack);
    TEST_ASSERT(expr_stack_top(&stack) == NULL, "Stack is empty again");

    expr_stack_free(&stack);
}

static void test_expr_stack_memory_cleanup(void) {
    printf("Running test_expr_stack_memory_cleanup...\n");

    ExprStack stack;
    expr_stack_init(&stack);

    // Push a nonterminal with allocated AST
    ASTNode *node = create_string_literal_node("test string");
    ExprStackItem item_nonterm = {.type = EXPR_STACK_NONTERM, .ast_node = node};
    expr_stack_push(&stack, item_nonterm);

    // Push a unit literal node
    ASTNode *unit_node = create_unit_literal_node();
    ExprStackItem item_unit = {.type = EXPR_STACK_NONTERM, .ast_node = unit_node};
    expr_stack_push(&stack, item_unit);

    // Push a terminal with allocated token string
    Token tok;
    init_token(&tok);
    tok.type = TOKEN_IDENTIFIER;
    tok.attribute.string_value = strdup("identifier_name");
    ExprStackItem item_term = {.type = EXPR_STACK_TERM, .token = tok, .prec_symbol_group = PREC_I};
    expr_stack_push(&stack, item_term);

    // expr_stack_free should recursively free AST and token string without leaks
    expr_stack_free(&stack);
    TEST_ASSERT(stack.top == NULL, "Stack top is NULL after free");

    // Defensive NULL and terminal-less stack handling
    expr_stack_init(NULL);
    expr_stack_free(NULL);
    TEST_ASSERT(expr_stack_top(NULL) == NULL, "top(NULL) is NULL");
    TEST_ASSERT(!expr_stack_pop(NULL), "pop(NULL) returns false");
    TEST_ASSERT(!expr_stack_pop(&stack), "pop(empty) returns false");
    TEST_ASSERT(!expr_stack_push(NULL, item_nonterm), "push(NULL) returns false");
    TEST_ASSERT(expr_stack_find_top_term(NULL) == NULL, "find_top_term(NULL) is NULL");
    TEST_ASSERT(!expr_stack_insert_shift_after_top_term(NULL), "insert_shift(NULL) returns false");

    // Stack with only a nonterminal (no terminal)
    ASTNode *only_nonterm = create_int_literal_node(7);
    ExprStackItem only_item = {.type = EXPR_STACK_NONTERM, .ast_node = only_nonterm};
    TEST_ASSERT(expr_stack_push(&stack, only_item), "Push single nonterm");
    TEST_ASSERT(expr_stack_find_top_term(&stack) == NULL,
                "find_top_term returns NULL when no terminal present");
    TEST_ASSERT(!expr_stack_insert_shift_after_top_term(&stack),
                "insert_shift fails when no terminal present");
    expr_stack_free(&stack);
}

/* ========================================================================= */
/*                      3. TEST EXPR_PARSER MODULE                           */
/* ========================================================================= */

static void test_parser_literals(void) {
    printf("Running test_parser_literals...\n");

    // Integer literal
    ASTNode *ast = parse_expression_from_string("42\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse integer literal");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_INT, "AST node is AST_LITERAL_INT");
    TEST_ASSERT(ast != NULL && ast->data.int_val == 42, "Value is 42");
    free_ast(ast);

    // Double literal
    ast = parse_expression_from_string("3.14\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse double literal");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_DOUBLE, "AST node is AST_LITERAL_DOUBLE");
    TEST_ASSERT(ast != NULL && ast->data.double_val > 3.13 && ast->data.double_val < 3.15,
                "Value is 3.14");
    free_ast(ast);

    // String literal
    ast = parse_expression_from_string("\"hello world\"\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse string literal");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_STRING, "AST node is AST_LITERAL_STRING");
    TEST_ASSERT(ast != NULL && strcmp(ast->data.string_val, "hello world") == 0,
                "String matches 'hello world'");
    free_ast(ast);

    // Boolean literal
    ast = parse_expression_from_string("true\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse boolean true");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_BOOLEAN, "AST node is AST_LITERAL_BOOLEAN");
    TEST_ASSERT(ast != NULL && ast->data.boolean_val == true, "Value is true");
    free_ast(ast);

    ast = parse_expression_from_string("false\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse boolean false");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_BOOLEAN, "AST node is AST_LITERAL_BOOLEAN");
    TEST_ASSERT(ast != NULL && ast->data.boolean_val == false, "Value is false");
    free_ast(ast);

    // Identifier
    ast = parse_expression_from_string("myVariable\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse identifier");
    TEST_ASSERT(ast != NULL && ast->type == AST_IDENTIFIER, "AST node is AST_IDENTIFIER");
    TEST_ASSERT(ast != NULL && strcmp(ast->data.identifier.name, "myVariable") == 0,
                "Name is 'myVariable'");
    free_ast(ast);

    // Unit literal: '()'
    ast = parse_expression_from_string("()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse unit literal '()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_UNIT, "AST node is AST_LITERAL_UNIT");
    free_ast(ast);

    // Unit literal with whitespace: '(   )'
    ast = parse_expression_from_string("(   )\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse unit literal '(   )' with whitespace");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_UNIT, "AST node is AST_LITERAL_UNIT");
    free_ast(ast);

    // Nested parenthesized unit literal: '(())'
    ast = parse_expression_from_string("(())\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse parenthesized unit literal '(())'");
    TEST_ASSERT(ast != NULL && ast->type == AST_LITERAL_UNIT, "AST node is AST_LITERAL_UNIT");
    free_ast(ast);
}

static void test_parser_arithmetic_precedence(void) {
    printf("Running test_parser_arithmetic_precedence...\n");

    // 1 + 2
    ASTNode *ast = parse_expression_from_string("1 + 2\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '1 + 2'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_PLUS, "Op is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.int_val == 1, "Left operand is 1");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.int_val == 2, "Right operand is 2");
    free_ast(ast);

    // 2 + 3 * 4 -> '+' should be root, '*' should be right child
    ast = parse_expression_from_string("2 + 3 * 4\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '2 + 3 * 4'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_PLUS, "Root is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.int_val == 2, "Left is 2");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->type == AST_BINARY_OP,
                "Right is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.binary_op.op == TOKEN_MUL,
                "Right op is MUL");
    free_ast(ast);

    // 2 * 3 + 4 -> '+' should be root, '*' should be left child
    ast = parse_expression_from_string("2 * 3 + 4\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '2 * 3 + 4'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_PLUS, "Root is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_BINARY_OP,
                "Left is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.op == TOKEN_MUL,
                "Left op is MUL");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.int_val == 4, "Right is 4");
    free_ast(ast);

    // Parentheses override: (2 + 3) * 4 -> '*' should be root, '+' should be left child
    ast = parse_expression_from_string("(2 + 3) * 4\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '(2 + 3) * 4'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_MUL, "Root is MUL");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_BINARY_OP,
                "Left is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.op == TOKEN_PLUS,
                "Left op is PLUS");
    free_ast(ast);

    // Left associativity: 10 - 4 - 2 -> left should be (10 - 4), right should be 2
    ast = parse_expression_from_string("10 - 4 - 2\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '10 - 4 - 2'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_MINUS, "Root is MINUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_BINARY_OP,
                "Left is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.left->data.int_val == 10,
                "Left.Left is 10");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.right->data.int_val == 4,
                "Left.Right is 4");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.int_val == 2, "Right is 2");
    free_ast(ast);

    // Left associativity of division: 20 / 4 / 2 -> (20 / 4) / 2
    ast = parse_expression_from_string("20 / 4 / 2\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '20 / 4 / 2'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP && ast->data.binary_op.op == TOKEN_DIV,
                "Root is DIV");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_BINARY_OP &&
                    ast->data.binary_op.left->data.binary_op.op == TOKEN_DIV,
                "Left is DIV");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.int_val == 2, "Right is 2");
    free_ast(ast);
}

static void test_parser_unary_operators(void) {
    printf("Running test_parser_unary_operators...\n");

    // Unary minus: -5
    ASTNode *ast = parse_expression_from_string("-5\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '-5'");
    TEST_ASSERT(ast != NULL && ast->type == AST_UNARY_OP, "Root is unary op");
    TEST_ASSERT(ast != NULL && ast->data.unary_op.op == TOKEN_MINUS, "Op is MINUS");
    TEST_ASSERT(ast != NULL && ast->data.unary_op.operand->data.int_val == 5, "Operand is 5");
    free_ast(ast);

    // Chained unary minus: - - 5
    ast = parse_expression_from_string("- - 5\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '- - 5'");
    TEST_ASSERT(ast != NULL && ast->type == AST_UNARY_OP, "Root is unary op");
    TEST_ASSERT(ast != NULL && ast->data.unary_op.operand->type == AST_UNARY_OP,
                "Operand is unary op");
    free_ast(ast);

    // Unary NOT: !flag
    ast = parse_expression_from_string("!flag\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '!flag'");
    TEST_ASSERT(ast != NULL && ast->type == AST_UNARY_OP, "Root is unary op");
    TEST_ASSERT(ast != NULL && ast->data.unary_op.op == TOKEN_NOT, "Op is NOT");
    free_ast(ast);

    // Unary minus with multiplication: -2 * 3 -> '*' is root, left is '-2'
    ast = parse_expression_from_string("-2 * 3\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '-2 * 3'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_MUL, "Op is MUL");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_UNARY_OP, "Left is unary op");
    free_ast(ast);

    // Unary plus: +5 and 1 + +2
    ast = parse_expression_from_string("+5\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_UNARY_OP && ast->data.unary_op.op == TOKEN_PLUS,
                "Parse '+5' as unary PLUS");
    free_ast(ast);

    ast = parse_expression_from_string("1 + +2\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP && ast->data.binary_op.op == TOKEN_PLUS &&
                    ast->data.binary_op.right->type == AST_UNARY_OP &&
                    ast->data.binary_op.right->data.unary_op.op == TOKEN_PLUS,
                "Parse '1 + +2' as binary + unary PLUS");
    free_ast(ast);
}

static void test_parser_relational_and_boolean(void) {
    printf("Running test_parser_relational_and_boolean...\n");

    // a < b
    ASTNode *ast = parse_expression_from_string("a < b\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'a < b'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_LT, "Op is LT");
    free_ast(ast);

    // a == b
    ast = parse_expression_from_string("a == b\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'a == b'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_EQ, "Op is EQ");
    free_ast(ast);

    // Unit equality: '() == ()'
    ast = parse_expression_from_string("() == ()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '() == ()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_EQ, "Op is EQ");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left != NULL &&
                    ast->data.binary_op.left->type == AST_LITERAL_UNIT,
                "Left operand is AST_LITERAL_UNIT");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right != NULL &&
                    ast->data.binary_op.right->type == AST_LITERAL_UNIT,
                "Right operand is AST_LITERAL_UNIT");
    free_ast(ast);

    // Unit inequality: '() != ()'
    ast = parse_expression_from_string("() != ()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '() != ()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_NEQ, "Op is NEQ");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left != NULL &&
                    ast->data.binary_op.left->type == AST_LITERAL_UNIT,
                "Left operand is AST_LITERAL_UNIT");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right != NULL &&
                    ast->data.binary_op.right->type == AST_LITERAL_UNIT,
                "Right operand is AST_LITERAL_UNIT");
    free_ast(ast);

    // a + 1 >= b * 2 -> '>=' is root, left is 'a + 1', right is 'b * 2'
    ast = parse_expression_from_string("a + 1 >= b * 2\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'a + 1 >= b * 2'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_GTE, "Root is GTE");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.op == TOKEN_PLUS,
                "Left is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.binary_op.op == TOKEN_MUL,
                "Right is MUL");
    free_ast(ast);

    // a && b || c -> '||' is root, left is 'a && b' (AND has higher priority than OR)
    ast = parse_expression_from_string("a && b || c\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'a && b || c'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_OR, "Root is OR");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->data.binary_op.op == TOKEN_AND,
                "Left is AND");
    free_ast(ast);
}

static void test_parser_outer_delimiters(void) {
    printf("Running test_parser_outer_delimiters...\n");

    // Expression stopped by outer ')'
    Token trailing_token;
    ASTNode *ast = parse_expression_from_string("1 + 2)\n", &trailing_token);
    TEST_ASSERT(ast != NULL, "Parse '1 + 2)' terminates cleanly");
    TEST_ASSERT(trailing_token.type == TOKEN_RPAREN, "Trailing token is RPAREN");
    free_ast(ast);
    free_token(&trailing_token);

    // Expression stopped by comma ','
    ast = parse_expression_from_string("x * 5, y\n", &trailing_token);
    TEST_ASSERT(ast != NULL, "Parse 'x * 5, y' terminates cleanly");
    TEST_ASSERT(trailing_token.type == TOKEN_COMMA, "Trailing token is COMMA");
    free_ast(ast);
    free_token(&trailing_token);

    // Expression stopped by 'then' keyword
    ast = parse_expression_from_string("x > 0 then\n", &trailing_token);
    TEST_ASSERT(ast != NULL, "Parse 'x > 0 then' terminates cleanly");
    TEST_ASSERT(trailing_token.type == TOKEN_KW_THEN, "Trailing token is KW_THEN");
    free_ast(ast);
    free_token(&trailing_token);

    // Expression stopped by 'do' keyword
    ast = parse_expression_from_string("i < 10 do\n", &trailing_token);
    TEST_ASSERT(ast != NULL, "Parse 'i < 10 do' terminates cleanly");
    TEST_ASSERT(trailing_token.type == TOKEN_KW_DO, "Trailing token is KW_DO");
    free_ast(ast);
    free_token(&trailing_token);

    // Contextual for-loop delimiters 'to', 'until', 'by'
    ast = parse_expression_from_string("1 + 2 to 10\n", &trailing_token);
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP && ast->data.binary_op.op == TOKEN_PLUS,
                "Parse '1 + 2 to 10' terminates at 'to'");
    TEST_ASSERT(trailing_token.type == TOKEN_IDENTIFIER &&
                    strcmp(trailing_token.attribute.string_value, "to") == 0,
                "Trailing token is identifier 'to'");
    free_ast(ast);
    free_token(&trailing_token);

    ast = parse_expression_from_string("a until n\n", &trailing_token);
    TEST_ASSERT(ast != NULL && ast->type == AST_IDENTIFIER,
                "Parse 'a until n' terminates at 'until'");
    TEST_ASSERT(trailing_token.type == TOKEN_IDENTIFIER &&
                    strcmp(trailing_token.attribute.string_value, "until") == 0,
                "Trailing token is identifier 'until'");
    free_ast(ast);
    free_token(&trailing_token);

    ast = parse_expression_from_string("limit by 2\n", &trailing_token);
    TEST_ASSERT(ast != NULL && ast->type == AST_IDENTIFIER,
                "Parse 'limit by 2' terminates at 'by'");
    TEST_ASSERT(trailing_token.type == TOKEN_IDENTIFIER &&
                    strcmp(trailing_token.attribute.string_value, "by") == 0,
                "Trailing token is identifier 'by'");
    free_ast(ast);
    free_token(&trailing_token);

    // 'to', 'until', 'by' remain valid identifiers in operand position or inside parens
    ast = parse_expression_from_string("to + until * by\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP && ast->data.binary_op.op == TOKEN_PLUS,
                "Parse 'to + until * by' as variable identifiers");
    free_ast(ast);

    ast = parse_expression_from_string("(1 + to)\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP && ast->data.binary_op.op == TOKEN_PLUS,
                "Parse '(1 + to)' with 'to' inside parens");
    free_ast(ast);
}

static void test_parser_syntax_errors(void) {
    printf("Running test_parser_syntax_errors...\n");

    // Trailing operator: '1 + '
    ASTNode *ast = parse_expression_from_string("1 +\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject '1 +' (trailing operator)");

    // Consecutive operators: '1 + * 2'
    ast = parse_expression_from_string("1 + * 2\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject '1 + * 2' (consecutive operators)");

    // Unclosed parenthesis: '(1 + 2'
    ast = parse_expression_from_string("(1 + 2\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject '(1 + 2' (unclosed parenthesis)");

    // Non-associative relational chaining: 'a < b < c'
    ast = parse_expression_from_string("a < b < c\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'a < b < c' (non-associative chaining)");

    // Non-associative equality chaining: 'a == b == c'
    ast = parse_expression_from_string("a == b == c\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'a == b == c' (non-associative chaining)");

    // Non-associative mixed relational chaining: 'a < b <= c'
    ast = parse_expression_from_string("a < b <= c\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'a < b <= c' (non-associative chaining)");

    // Non-associative inequality chaining: 'a != b != c'
    ast = parse_expression_from_string("a != b != c\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'a != b != c' (non-associative chaining)");

    // Mixed non-associative equality chaining: 'a == b != c'
    ast = parse_expression_from_string("a == b != c\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'a == b != c' (non-associative chaining)");

    // Missing else branch in if-expression
    ast = parse_expression_from_string("if x > 0 then 1\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'if x > 0 then 1' (missing else in expression)");

    // Same-line trailing comma in call arguments
    ast = parse_expression_from_string("foo(1, )\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject 'foo(1, )' (same-line trailing comma)");

    // Empty input / stray RPAREN / trailing dot / missing operator after unit
    ast = parse_expression_from_string("\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject empty expression");

    ast = parse_expression_from_string(")\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject stray ')'");

    ast = parse_expression_from_string("x.\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject trailing '.'");

    ast = parse_expression_from_string("() 1\n", NULL);
    TEST_ASSERT(ast == NULL, "Reject '() 1'");
}

/* ========================================================================= */
/*                      4. TEST EXTENSIONS IN EXPR_PARSER                    */
/* ========================================================================= */

static void test_parser_function_calls(void) {
    printf("Running test_parser_function_calls (5.1 FUNEXP, 5.10 PARAMLISTS)...\n");

    // foo() - 0-argument call
    ASTNode *ast = parse_expression_from_string("foo()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'foo()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL, "Root is func call");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.func_call.name, "foo"), "Name is 'foo'");
    TEST_ASSERT(ast != NULL && ast->data.func_call.arg_lists != NULL, "Arg list exists");
    TEST_ASSERT(ast != NULL && ast->data.func_call.arg_lists->data.arg_list.arguments == NULL,
                "0 arguments");
    free_ast(ast);

    // foo(a, b) - 2-argument call
    ast = parse_expression_from_string("foo(a, b)\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'foo(a, b)'");
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL, "Root is func call");
    TEST_ASSERT(ast != NULL && ast->data.func_call.arg_lists != NULL, "Arg list exists");
    ASTNode *first_arg = ast ? ast->data.func_call.arg_lists->data.arg_list.arguments : NULL;
    TEST_ASSERT(first_arg != NULL && first_arg->type == AST_IDENTIFIER &&
                    !strcmp(first_arg->data.identifier.name, "a"),
                "First arg is 'a'");
    ASTNode *second_arg = first_arg ? first_arg->next : NULL;
    TEST_ASSERT(second_arg != NULL && second_arg->type == AST_IDENTIFIER &&
                    !strcmp(second_arg->data.identifier.name, "b"),
                "Second arg is 'b'");
    free_ast(ast);

    // 2 * factorial(readInt() + 1) - nested calls in arithmetic
    ast = parse_expression_from_string("2 * factorial(readInt() + 1)\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '2 * factorial(readInt() + 1)'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_MUL, "Root op is MUL");
    ASTNode *call_fact = ast ? ast->data.binary_op.right : NULL;
    TEST_ASSERT(call_fact != NULL && call_fact->type == AST_FUNC_CALL &&
                    !strcmp(call_fact->data.func_call.name, "factorial"),
                "Right is factorial call");
    ASTNode *fact_arg =
        call_fact ? call_fact->data.func_call.arg_lists->data.arg_list.arguments : NULL;
    TEST_ASSERT(fact_arg != NULL && fact_arg->type == AST_BINARY_OP &&
                    fact_arg->data.binary_op.op == TOKEN_PLUS,
                "Factorial arg is binary PLUS");
    ASTNode *fact_arg_left = fact_arg ? fact_arg->data.binary_op.left : NULL;
    TEST_ASSERT(fact_arg_left != NULL && fact_arg_left->type == AST_FUNC_CALL &&
                    !strcmp(fact_arg_left->data.func_call.name, "readInt"),
                "fact arg left is readInt() call");
    free_ast(ast);

    // add(x)(y)(1) - 5.10 PARAMLISTS multiple parameter lists
    ast = parse_expression_from_string("add(x)(y)(1)\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'add(x)(y)(1)'");
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL, "Root is func call");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.func_call.name, "add"), "Name is 'add'");
    ASTNode *list1 = ast ? ast->data.func_call.arg_lists : NULL;
    TEST_ASSERT(list1 != NULL && list1->data.arg_list.arguments != NULL, "List 1 exists");
    ASTNode *list2 = list1 ? list1->next : NULL;
    TEST_ASSERT(list2 != NULL && list2->data.arg_list.arguments != NULL, "List 2 exists");
    ASTNode *list3 = list2 ? list2->next : NULL;
    TEST_ASSERT(list3 != NULL && list3->data.arg_list.arguments != NULL, "List 3 exists");
    TEST_ASSERT(list3 != NULL && list3->next == NULL, "Only 3 lists");
    free_ast(ast);

    // foo(()) - call with unit argument
    ast = parse_expression_from_string("foo(())\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'foo(())'");
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL, "Root is func call");
    ASTNode *unit_arg = ast ? ast->data.func_call.arg_lists->data.arg_list.arguments : NULL;
    TEST_ASSERT(unit_arg != NULL && unit_arg->type == AST_LITERAL_UNIT,
                "Argument is AST_LITERAL_UNIT");
    free_ast(ast);

    // Trailing comma before newline and ')' (Spec 1.2)
    ast = parse_expression_from_string("foo(1,\n  2,\n  )\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL,
                "Parse 'foo(1,\\n  2,\\n  )' with newline trailing comma");
    ASTNode *tc_arg1 = ast ? ast->data.func_call.arg_lists->data.arg_list.arguments : NULL;
    ASTNode *tc_arg2 = tc_arg1 ? tc_arg1->next : NULL;
    TEST_ASSERT(tc_arg1 != NULL && tc_arg2 != NULL && tc_arg2->next == NULL,
                "Trailing comma call has exactly 2 arguments");
    free_ast(ast);
}

static void test_parser_member_access(void) {
    printf("Running test_parser_member_access (5.4 VALMEM, 5.9 EXTKW)...\n");

    // "abc".length
    ASTNode *ast = parse_expression_from_string("\"abc\".length\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '\"abc\".length'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "length"),
                "Member is 'length'");
    TEST_ASSERT(ast != NULL && ast->data.member_access.object->type == AST_LITERAL_STRING,
                "Object is string literal");
    TEST_ASSERT(ast != NULL && ast->data.member_access.arg_lists == NULL, "No arg lists");
    free_ast(ast);

    // number.floor.toInt - chained member access
    ast = parse_expression_from_string("number.floor.toInt\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'number.floor.toInt'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "toInt"),
                "Outer member is 'toInt'");
    ASTNode *inner = ast ? ast->data.member_access.object : NULL;
    TEST_ASSERT(inner != NULL && inner->type == AST_MEMBER_ACCESS, "Inner is member access");
    TEST_ASSERT(inner != NULL && !strcmp(inner->data.member_access.member_name, "floor"),
                "Inner member is 'floor'");
    free_ast(ast);

    // (a + b).toString - member access on parenthesized expression
    ast = parse_expression_from_string("(a + b).toString\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '(a + b).toString'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "toString"),
                "Member is 'toString'");
    TEST_ASSERT(ast != NULL && ast->data.member_access.object->type == AST_BINARY_OP,
                "Object is binary op 'a + b'");
    free_ast(ast);

    // x.twice - 5.9 EXTKW without parens
    ast = parse_expression_from_string("x.twice\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'x.twice'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "twice"),
                "Member is 'twice'");
    TEST_ASSERT(ast != NULL && ast->data.member_access.arg_lists == NULL, "No arg lists");
    free_ast(ast);

    // x.foo() - 5.9 EXTKW with empty parens
    ast = parse_expression_from_string("x.foo()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'x.foo()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "foo"),
                "Member is 'foo'");
    TEST_ASSERT(ast != NULL && ast->data.member_access.arg_lists != NULL, "Arg lists present");
    free_ast(ast);

    // x.plus(12) - 5.9 EXTKW with arguments
    ast = parse_expression_from_string("x.plus(12)\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'x.plus(12)'");
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS, "Root is member access");
    TEST_ASSERT(ast != NULL && !strcmp(ast->data.member_access.member_name, "plus"),
                "Member is 'plus'");
    TEST_ASSERT(ast != NULL && ast->data.member_access.arg_lists != NULL, "Arg lists present");
    ASTNode *plus_arg = ast ? ast->data.member_access.arg_lists->data.arg_list.arguments : NULL;
    TEST_ASSERT(
        plus_arg != NULL && plus_arg->type == AST_LITERAL_INT && plus_arg->data.int_val == 12,
        "Argument is 12");
    free_ast(ast);

    // Combined postfix chain: foo(1).bar(2)(3).baz
    ast = parse_expression_from_string("foo(1).bar(2)(3).baz\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_MEMBER_ACCESS &&
                    !strcmp(ast->data.member_access.member_name, "baz") &&
                    ast->data.member_access.arg_lists == NULL,
                "Outer postfix member is '.baz'");
    ASTNode *mid = ast ? ast->data.member_access.object : NULL;
    TEST_ASSERT(mid != NULL && mid->type == AST_MEMBER_ACCESS &&
                    !strcmp(mid->data.member_access.member_name, "bar") &&
                    mid->data.member_access.arg_lists != NULL &&
                    mid->data.member_access.arg_lists->next != NULL,
                "Middle postfix member is '.bar(2)(3)' with 2 arg lists");
    ASTNode *base = mid ? mid->data.member_access.object : NULL;
    TEST_ASSERT(
        base != NULL && base->type == AST_FUNC_CALL && !strcmp(base->data.func_call.name, "foo"),
        "Base postfix node is 'foo(1)'");
    free_ast(ast);
}

static void test_parser_interpolated_strings(void) {
    printf("Running test_parser_interpolated_strings (5.6 INTERPOLATEDS)...\n");

    // s"plain"
    ASTNode *ast = parse_expression_from_string("s\"plain\"\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 's\"plain\"'");
    TEST_ASSERT(ast != NULL && ast->type == AST_INTERPOLATED_STRING, "Root is interp string");
    TEST_ASSERT(ast != NULL && ast->data.interpolated_string.parts != NULL, "Parts exist");
    TEST_ASSERT(ast != NULL && ast->data.interpolated_string.parts->type == AST_LITERAL_STRING,
                "First part is string literal");
    free_ast(ast);

    // s"hello $name"
    ast = parse_expression_from_string("s\"hello $name\"\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 's\"hello $name\"'");
    TEST_ASSERT(ast != NULL && ast->type == AST_INTERPOLATED_STRING, "Root is interp string");
    ASTNode *p1 = ast ? ast->data.interpolated_string.parts : NULL;
    TEST_ASSERT(
        p1 != NULL && p1->type == AST_LITERAL_STRING && !strcmp(p1->data.string_val, "hello "),
        "Part 1 is 'hello '");
    ASTNode *p2 = p1 ? p1->next : NULL;
    TEST_ASSERT(
        p2 != NULL && p2->type == AST_IDENTIFIER && !strcmp(p2->data.identifier.name, "name"),
        "Part 2 is identifier 'name'");
    free_ast(ast);

    // s"res: ${a + b}"
    ast = parse_expression_from_string("s\"res: ${a + b}\"\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 's\"res: ${a + b}\"'");
    TEST_ASSERT(ast != NULL && ast->type == AST_INTERPOLATED_STRING, "Root is interp string");
    p1 = ast ? ast->data.interpolated_string.parts : NULL;
    TEST_ASSERT(p1 != NULL && p1->type == AST_LITERAL_STRING, "Part 1 is string");
    p2 = p1 ? p1->next : NULL;
    TEST_ASSERT(p2 != NULL && p2->type == AST_BINARY_OP && p2->data.binary_op.op == TOKEN_PLUS,
                "Part 2 is binary op PLUS");
    free_ast(ast);

    // Concatenation with interpolated string: s"hi $name" + "!"
    ast = parse_expression_from_string("s\"hi $name\" + \"!\"\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 's\"hi $name\" + \"!\"'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_PLUS, "Root op is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_INTERPOLATED_STRING,
                "Left is interp string");
    free_ast(ast);

    // Multiline interpolated string
    ast = parse_expression_from_string("s\"\"\"hello\n$name ${1 + 2}\"\"\"\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_INTERPOLATED_STRING,
                "Parse multiline interpolated string");
    free_ast(ast);
}

static void test_parser_if_expressions(void) {
    printf("Running test_parser_if_expressions (5.3 CONTROL)...\n");

    // if x < 0 then 0 - x else x
    ASTNode *ast = parse_expression_from_string("if x < 0 then 0 - x else x\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'if x < 0 then 0 - x else x'");
    TEST_ASSERT(ast != NULL && ast->type == AST_IF_STATEMENT, "Root is IF statement");
    TEST_ASSERT(ast != NULL && ast->data.if_statement.condition != NULL, "Condition exists");
    TEST_ASSERT(ast != NULL && ast->data.if_statement.then_block != NULL, "Then block exists");
    TEST_ASSERT(ast != NULL && ast->data.if_statement.else_block != NULL, "Else block exists");
    free_ast(ast);

    // (if x < 0 then 0 - x else x) + 10 - parenthesized if-expression with arithmetic
    ast = parse_expression_from_string("(if x < 0 then 0 - x else x) + 10\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse '(if x < 0 then 0 - x else x) + 10'");
    TEST_ASSERT(ast != NULL && ast->type == AST_BINARY_OP, "Root is binary op");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.op == TOKEN_PLUS, "Op is PLUS");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.left->type == AST_IF_STATEMENT,
                "Left is IF statement");
    TEST_ASSERT(ast != NULL && ast->data.binary_op.right->data.int_val == 10, "Right is 10");
    free_ast(ast);

    // foo(if a then b else c) - if-expression inside function call
    ast = parse_expression_from_string("foo(if a then b else c)\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'foo(if a then b else c)'");
    TEST_ASSERT(ast != NULL && ast->type == AST_FUNC_CALL, "Root is func call");
    ASTNode *arg = ast ? ast->data.func_call.arg_lists->data.arg_list.arguments : NULL;
    TEST_ASSERT(arg != NULL && arg->type == AST_IF_STATEMENT, "Arg is IF statement");
    free_ast(ast);

    // if cond then () else () - if-expression with unit literals
    ast = parse_expression_from_string("if cond then () else ()\n", NULL);
    TEST_ASSERT(ast != NULL, "Parse 'if cond then () else ()'");
    TEST_ASSERT(ast != NULL && ast->type == AST_IF_STATEMENT, "Root is IF statement");
    TEST_ASSERT(ast != NULL && ast->data.if_statement.then_block != NULL &&
                    ast->data.if_statement.then_block->type == AST_LITERAL_UNIT,
                "Then branch is AST_LITERAL_UNIT");
    TEST_ASSERT(ast != NULL && ast->data.if_statement.else_block != NULL &&
                    ast->data.if_statement.else_block->type == AST_LITERAL_UNIT,
                "Else branch is AST_LITERAL_UNIT");
    free_ast(ast);

    // Multiline/indented if-else-if expression
    ast = parse_expression_from_string(
        "if x < 0 then\n  0 - x\nelse if x == 0 then\n  0\nelse\n  x\n", NULL);
    TEST_ASSERT(ast != NULL && ast->type == AST_IF_STATEMENT &&
                    ast->data.if_statement.else_block != NULL &&
                    ast->data.if_statement.else_block->type == AST_IF_STATEMENT,
                "Parse multiline if / else-if / else expression");
    free_ast(ast);
}

static bool is_running_under_valgrind(void) {
    if (getenv("IFJ_IN_VALGRIND") != NULL) {
        return true;
    }
    const char *ld_preload = getenv("LD_PRELOAD");
    return ld_preload != NULL &&
           (strstr(ld_preload, "valgrind") != NULL || strstr(ld_preload, "vgpreload") != NULL);
}

static void test_valgrind_memory_check(const char *prog_path) {
    printf("Running test_valgrind_memory_check...\n");
    TEST_ASSERT(prog_path != NULL, "argv[0] is non-NULL for valgrind check");
    if (prog_path == NULL) {
        return;
    }

    fflush(NULL);
    pid_t pid = fork();
    TEST_ASSERT(pid >= 0, "fork for valgrind check succeeded");
    if (pid < 0) {
        return;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            close(devnull);
        }
        setenv("IFJ_IN_VALGRIND", "1", 1);
        execlp("valgrind", "valgrind", "-q", "--leak-check=full", "--show-leak-kinds=all",
               "--errors-for-leak-kinds=all", "--error-exitcode=42", prog_path, (char *)NULL);
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    TEST_ASSERT(WIFEXITED(status) && WEXITSTATUS(status) == 0,
                "Valgrind memory and leak check passed with 0 errors");
}

/* ========================================================================= */
/*                                MAIN                                       */
/* ========================================================================= */

int main(int argc, char **argv) {
    (void)argc;
    printf("=== RUNNING EXPRESSION PARSER UNIT TESTS ===\n\n");

    // 1. Table tests
    test_expr_table_symbol_groups();
    test_expr_table_precedence_rules();

    // 2. Stack tests
    test_expr_stack_operations();
    test_expr_stack_memory_cleanup();

    // 3. Parser tests
    test_parser_literals();
    test_parser_arithmetic_precedence();
    test_parser_unary_operators();
    test_parser_relational_and_boolean();
    test_parser_outer_delimiters();
    test_parser_syntax_errors();

    // 4. Extensions tests
    test_parser_function_calls();
    test_parser_member_access();
    test_parser_interpolated_strings();
    test_parser_if_expressions();

    // 5. Valgrind memory check
    if (!is_running_under_valgrind()) {
        test_valgrind_memory_check(argv[0]);
    }

    printf("\n=== SUMMARY: %d/%d tests passed (%d failed) ===\n", tests_passed, tests_run,
           tests_failed);

    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
