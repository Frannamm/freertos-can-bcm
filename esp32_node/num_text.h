#ifndef NUM_TEXT_H
#define NUM_TEXT_H
#include <stdint.h>

/* Own number-to-text routines (no stdio formatting, team MISRA rule). */
void NumText_Dec3(char *dst, uint8_t value);   /* exactly 3 chars, e.g. "075" */
void NumText_Bits4(char *dst, uint8_t mask);   /* exactly 4 chars, bit0 first */

#endif
