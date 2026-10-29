/**
 * @file test_expr.c
 * @brief Unit tests for expression parser, stack, and precedence table modules.
 */

#define _GNU_SOURCE
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../src/ast.h"
#include "../src/error.h"
#include "../src/expr_parser.h"
#include "../src/expr_stack.h"
#include "../src/expr_table.h"
#include "../src/lexer.h"
#include "../src/token.h"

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
    Token current_token = get_token();

    // Parse expression
    ASTNode *root = parse_expression(&current_token);

    if (out_trailing_token != NULL) {
        *out_trailing_token = current_token;
    } else {
        free_token(&current_token);
    }

    // Drain remaining tokens until EOF so lexer resets internal state
    Token drain_tok;
    do {
        drain_tok = get_token();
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

    // Push a terminal with allocated token string
    Token tok;
    initToken(&tok);
    tok.type = TOKEN_IDENTIFIER;
    tok.attribute.stringValue = strdup("identifier_name");
    ExprStackItem item_term = {.type = EXPR_STACK_TERM, .token = tok, .prec_symbol_group = PREC_I};
    expr_stack_push(&stack, item_term);

    // expr_stack_free should recursively free AST and token string without leaks
    expr_stack_free(&stack);
    TEST_ASSERT(stack.top == NULL, "Stack top is NULL after free");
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
}

/* ========================================================================= */
/*                                MAIN                                       */
/* ========================================================================= */

int main(void) {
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

    printf("\n=== SUMMARY: %d/%d tests passed (%d failed) ===\n", tests_passed, tests_run,
           tests_failed);

    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
