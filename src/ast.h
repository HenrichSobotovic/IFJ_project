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
    AST_RETURN,
    AST_VAR_DEF,
    AST_VAR_ASSIGN,
    AST_IF_STATEMENT,
    AST_WHILE_LOOP,
    AST_FOR_LOOP,
    // Block of statements / declarations
    AST_BLOCK,
    AST_BINARY_OP,
    AST_UNARY_OP,
    AST_LITERAL_INT,
    AST_LITERAL_DOUBLE,
    AST_LITERAL_STRING,
    AST_LITERAL_BOOLEAN,
    AST_LITERAL_UNIT,
    AST_IDENTIFIER,
    AST_FUNC_CALL,
    AST_PARAMETER,
    AST_MEMBER_ACCESS,
    AST_PARAM_LIST,
    AST_ARG_LIST,
    AST_INTERPOLATED_STRING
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
 * @brief For-loop payload.
 */
typedef struct {
    char *iterator_name;
    ASTNode *from;
    ASTNode *to_or_until;
    bool is_until;
    ASTNode *step;
    ASTNode *guards;
    ASTNode *body;
} ASTForLoop;

/**
 * @brief Function-call payload.
 */
typedef struct {
    char *name;
    ASTNode *arg_lists;
} ASTFuncCall;

/**
 * @brief Member-access payload.
 */
typedef struct {
    // Object expression on the left side of the dot
    ASTNode *object;
    // Expression on the right side of the dot
    char *member_name;
    ASTNode *arg_lists;
} ASTMemberAccess;

/**
 * @brief Parameter-list payload.
 */
typedef struct {
    // Linked list of parameters
    ASTNode *parameters;
} ASTParamList;

/**
 * @brief Argument-list payload.
 */
typedef struct {
    ASTNode *arguments;
} ASTArgList;

/**
 * @brief Interpolated-string payload.
 */
typedef struct {
    ASTNode *parts;
} ASTInterpolatedString;

/**
 * @brief Function-definition payload.
 */
typedef struct {
    char *name;
    // Linked list of parameter-list nodes
    ASTNode *param_lists;
    DataType return_type;
    ASTNode *body;
    bool return_type_declared;
    bool is_main;
    ASTNode *extension_receiver;
} ASTFunctionDef;

/**
 * @brief Return-statement payload.
 */
typedef struct {
    ASTNode *expression;
} ASTReturn;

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
    // Static type of the node, set by semantic analysis (UNKNOWN until analyzed)
    DataType value_type;
    // Union to hold the specific data for each node type
    union {
        ASTProgram program;
        ASTFunctionDef function_def;
        ASTReturn return_stmt;
        ASTVarDef var_def;
        ASTVarAssign var_assign;
        ASTIfStatement if_statement;
        ASTWhileLoop while_loop;
        ASTForLoop for_loop;
        ASTBlock block;
        ASTBinaryOp binary_op;
        ASTUnaryOp unary_op;
        ASTFuncCall func_call;
        ASTMemberAccess member_access;
        ASTParamList param_list;
        ASTArgList arg_list;
        ASTInterpolatedString interpolated_string;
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
 * @param param_lists Linked list of parameter-list nodes.
 * @param return_type Function return type.
 * @param body Function body.
 * @param return_type_declared Whether the return type is explicitly declared.
 * @param extension_receiver Extension receiver parameter, or NULL for normal functions.
 * @param is_main Whether the function has the @main annotation.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_function_def_node(char *name, ASTNode *param_lists, DataType return_type,
                                  ASTNode *body, bool return_type_declared,
                                  ASTNode *extension_receiver, bool is_main);

/**
 * @brief Creates a return statement node.
 * @param expression Return expression, or NULL for a bare return.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_return_node(ASTNode *expression);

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
 * @brief Creates a for loop node.
 * @param iterator_name Loop iterator name.
 * @param from Initial loop value.
 * @param to_or_until Loop limit expression.
 * @param is_until Whether the loop uses until semantics.
 * @param step Optional loop step expression.
 * @param guards Linked list of loop guards.
 * @param body Loop body.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_for_loop_node(char *iterator_name, ASTNode *from, ASTNode *to_or_until,
                              bool is_until, ASTNode *step, ASTNode *guards, ASTNode *body);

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
 * @brief Creates a unit literal node.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_unit_literal_node(void);

/**
 * @brief Creates an identifier node.
 * @param name Identifier name.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_identifier_node(char *name);

/**
 * @brief Creates a function call node.
 * @param name Function name.
 * @param arg_lists Linked list of argument-list nodes.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_func_call_node(char *name, ASTNode *arg_lists);

/**
 * @brief Creates a member-access node.
 * @param object Object expression on the left side of the dot.
 * @param member_name Member name.
 * @param arg_lists Optional linked list of argument-list nodes.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_member_access_node(ASTNode *object, char *member_name, ASTNode *arg_lists);

/**
 * @brief Creates a parameter-list node.
 * @param parameters Linked list of parameter nodes.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_param_list_node(ASTNode *parameters);

/**
 * @brief Creates an argument-list node.
 * @param arguments Linked list of argument expressions.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_arg_list_node(ASTNode *arguments);

/**
 * @brief Creates an interpolated-string node.
 * @param parts Linked list of string literals and expression nodes.
 * @return Newly allocated node, or NULL on allocation failure.
 */
ASTNode *create_interpolated_string_node(ASTNode *parts);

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
