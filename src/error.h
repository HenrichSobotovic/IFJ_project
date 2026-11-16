/**
 * @file error.h
 *
 * @author Filip Simor (xsimorf00)
 * @date 2.10.2026
 */

#ifndef ERROR_H
#define ERROR_H

/**
 * @brief error codes
 */
#define ERR_LEXICAL 1
#define ERR_SYNTAX 2
#define ERR_UNDEFINED 3
#define ERR_REDEFINITION 4
#define ERR_FUNCTION_CALL 5
#define ERR_TYPE 6
#define ERR_IMMUTABLE 7
#define ERR_SEMANTIC 10
#define ERR_INTERNAL 99

/**
 * @brief function responsible for printing error codes in stderr
 * @param error_code the error code to print
 */
void print_error(int error_code);

#endif
