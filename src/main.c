/**
 * Project: Implementation of IFJ26 imperative language compilor
 *
 * @file main.c
 * @brief Main entry point of the IFJ26 compiler
 * @authors Henrich Sobotovič (xsoboth00), Ondrej Pomietlo (xpomieo00), Matej Sedliak (xsedlim00),
 * Filip Šimor (xsimorf00)
 */

#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Main function of the compiler. Reads from stdin and writes IFJcode26 to stdout.
 * @return 0 on successful compilation, or respective error code.
 */
int main(void) {
    // ====TEST====
    int c = getchar();
    (void)c;

    printf(".IFJcode26\n");

    return 0;
}