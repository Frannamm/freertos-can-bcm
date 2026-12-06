#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>
#include <stdbool.h>

#define LCD_COLS 16U

bool LcdI2c_Init(void);                                  /* I2C + HD44780 4-bit init */
bool LcdI2c_WriteLine(uint8_t row, const char *text16);  /* row 0 or 1, exactly 16 chars */
void LcdI2c_Scan(void);                                  /* prints I2C addresses found */

#endif
