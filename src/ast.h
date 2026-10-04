/**
 * @file ast.h
 * @brief Abstract Syntax Tree declarations
 * @author Henrich Sobotovic
 * @date 4.10.2026
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>

#include "symtable.h"
#include "token.h"

/**
 * @brief Kind of construct represented by an AST node.
 */
typedef enum {
    AST_PROGRAM,
    AST_FUNCTION_DEF,
    AST_VAR_DEF,
    AST_VAR_ASSIGN,
    AST_IF_STATEMENT,
    AST_WHILE_LOOP,
    // Block of statements / declarations
    AST_BLOCK,
    AST_BINARY_OP,
    AST_UNARY_OP,
    AST_LITERAL_INT,
    AST_LITERAL_DOUBLE,
    AST_LITERAL_STRING,
    AST_LITERAL_BOOLEAN,
    AST_IDENTIFIER,
    AST_FUNC_CALL,
    AST_PARAMETER
} ASTNodeType;

/**
 * @brief Forward declaration of an AST node.
 */
// Forward declaration to allow recursive structures
typedef struct ASTNode ASTNode;

/**
 * @brief Variable definition payload.
 */
typedef struct {
    char *name;
    bool is_mutable;
    // Explicit variable type, or DATA_TYPE_UNKNOWN if not specified.
    DataType explicit_type;
    // Initializer expression.
    ASTNode *expression;
} ASTVarDef;

/**
 * @brief Variable assignment payload.
 */
typedef struct {
    char *name;
    ASTNode *expression;
} ASTVarAssign;

/**
 * @brief Conditional statement payload.
 */
typedef struct {
    ASTNode *condition;
    ASTNode *then_block;
    ASTNode *else_block;
} ASTIfStatement;

/**
 * @brief While-loop payload.
 */
typedef struct {
    ASTNode *condition;
    ASTNode *body;
} ASTWhileLoop;

/**
 * @brief Binary op payload.
 */
typedef struct {
    TokenType op;
    ASTNode *left;
    ASTNode *right;
} ASTBinaryOp;

/**
 * @brief Unary op payload.
 */
typedef struct {
    TokenType op;
    ASTNode *operand;
} ASTUnaryOp;

/**
 * @brief Function-call payload.
 */
typedef struct {
    char *name;
    ASTNode *arguments;
} ASTFuncCall;

/**
 * @brief Function-definition payload.
 */
typedef struct {
    char *name;
    ASTNode *parameters;
    DataType return_type;
    ASTNode *body;
    bool return_type_declared;
} ASTFunctionDef;

/**
 * @brief Program payload.
 */
typedef struct {
    // Linked list of top-level declarations (functions, variables)
    ASTNode *declarations;
} ASTProgram;

/**
 * @brief Block payload.
 */
typedef struct {
    // Linked list of declarations / statements within the block
    ASTNode *statements;
} ASTBlock;

/**
 * @brief Identifier payload.
 */
typedef struct {
    char *name;
} ASTIdentifier;

/**
 * @brief Parameter payload.
 */
typedef struct {
    char *name;
    DataType type;
} ASTParameter;

/**
 * @brief Universal AST node wrapper.
 */
struct ASTNode {
    ASTNodeType type;
    // Union to hold the specific data for each node type
    union {
        ASTProgram program;
        ASTFunctionDef function_def;
        ASTVarDef var_def;
        ASTVarAssign var_assign;
        ASTIfStatement if_statement;
        ASTWhileLoop while_loop;
        ASTBlock block;
        ASTBinaryOp binary_op;
        ASTUnaryOp unary_op;
        ASTFuncCall func_call;
        ASTIdentifier identifier;
        ASTParameter parameter;
        int int_val;
        double double_val;
        bool boolean_val;
        char *string_val;
    } data;
    ASTNode *next;
};

/**
 * @brief Creates a program node.
 * @param declarations Linked list of top-level declarations.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_program_node(ASTNode *declarations);

/**
 * @brief Creates a function definition node.
 * @param name Function name.
 * @param parameters Linked list of parameter nodes.
 * @param return_type Function return type.
 * @param body Function body.
 * @param return_type_declared Whether the return type is explicitly declared.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_function_def_node(char *name, ASTNode *parameters, DataType return_type,
                                  ASTNode *body, bool return_type_declared);

/**
 * @brief Creates a variable definition node.
 * @param name Variable name.
 * @param is_mutable Whether the definition uses var semantics.
 * @param explicit_type Explicit variable type.
 * @param expression Initializer expression.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_var_def_node(char *name, bool is_mutable, DataType explicit_type,
                             ASTNode *expression);

/**
 * @brief Creates a variable assignment node.
 * @param name Variable name.
 * @param expression Assigned expression.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_var_assign_node(char *name, ASTNode *expression);

/**
 * @brief Creates an if statement node.
 * @param condition Condition expression.
 * @param then_block Block evaluated when condition is true.
 * @param else_block Mandatory else block.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_if_node(ASTNode *condition, ASTNode *then_block, ASTNode *else_block);

/**
 * @brief Creates a while loop node.
 * @param condition Loop condition.
 * @param body Loop body.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_while_node(ASTNode *condition, ASTNode *body);

/**
 * @brief Creates a block node.
 * @param statements Linked list of statements.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_block_node(ASTNode *statements);

/**
 * @brief Creates a binary operation node.
 * @param op Binary operator token.
 * @param left Left operand.
 * @param right Right operand.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_binary_op_node(TokenType op, ASTNode *left, ASTNode *right);

/**
 * @brief Creates a unary operation node.
 * @param op Unary operator token.
 * @param operand Operand expression.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_unary_op_node(TokenType op, ASTNode *operand);

/**
 * @brief Creates an integer literal node.
 * @param value Integer literal value.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_int_literal_node(int value);

/**
 * @brief Creates a double literal node.
 * @param value Double literal value.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_double_literal_node(double value);

/**
 * @brief Creates a string literal node.
 * @param value String literal value.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_string_literal_node(char *value);

/**
 * @brief Creates a boolean literal node.
 * @param value Boolean literal value.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_boolean_literal_node(bool value);

/**
 * @brief Creates an identifier node.
 * @param name Identifier name.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_identifier_node(char *name);

/**
 * @brief Creates a function call node.
 * @param name Function name.
 * @param arguments Linked list of argument expressions.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_func_call_node(char *name, ASTNode *arguments);

/**
 * @brief Creates a parameter node.
 * @param name Parameter name.
 * @param type Parameter type.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_parameter_node(char *name, DataType type);

/**
 * @brief Recursively releases an AST and its owned strings.
 * @param node Root node to release. NULL is accepted.
 */
void free_ast(ASTNode *node);

#endif
