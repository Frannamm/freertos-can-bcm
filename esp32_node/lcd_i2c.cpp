/* HD44780 16x2 LCD behind a PCF8574 backpack.
 * Typical wiring of the expander: P0=RS P1=RW P2=EN P3=Backlight P4..P7=D4..D7. */
#include <Wire.h>
#include "app_config.h"
#include "lcd_i2c.h"

#define LCD_RS 0x01U
#define LCD_EN 0x04U
#define LCD_BL 0x08U

static bool ExpanderWrite(uint8_t value)
{
    Wire.beginTransmission((uint8_t)LCD_I2C_ADDR);
    (void)Wire.write(value);
    return (Wire.endTransmission() == 0);
}

static bool WriteNibble(uint8_t nibble, uint8_t rs)
{
    const uint8_t base = (uint8_t)(((uint8_t)(nibble << 4U)) | LCD_BL | rs);
    bool ok = ExpanderWrite((uint8_t)(base | LCD_EN));

    delayMicroseconds(2U);
    ok = ok && ExpanderWrite(base);
    delayMicroseconds(60U);
    return ok;
}

static bool WriteByte(uint8_t value, uint8_t rs)
{
    bool ok = WriteNibble((uint8_t)(value >> 4U), rs);

    ok = ok && WriteNibble((uint8_t)(value & 0x0FU), rs);
    return ok;
}

bool LcdI2c_Init(void)
{
    bool ok;

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(100000U);

    vTaskDelay(pdMS_TO_TICKS(50U));
    ok = WriteNibble(0x3U, 0U);
    vTaskDelay(pdMS_TO_TICKS(5U));
    ok = ok && WriteNibble(0x3U, 0U);
    delayMicroseconds(200U);
    ok = ok && WriteNibble(0x3U, 0U);
    ok = ok && WriteNibble(0x2U, 0U);          /* 4-bit mode */
    ok = ok && WriteByte(0x28U, 0U);           /* 2 lines, 5x8 font */
    ok = ok && WriteByte(0x0CU, 0U);           /* display on, cursor off */
    ok = ok && WriteByte(0x01U, 0U);           /* clear */
    vTaskDelay(pdMS_TO_TICKS(3U));
    ok = ok && WriteByte(0x06U, 0U);           /* entry mode */
    return ok;
}

bool LcdI2c_WriteLine(uint8_t row, const char *text16)
{
    uint8_t i;
    uint8_t addr = 0x80U;
    bool ok;

    if (row != 0U)
    {
        addr = (uint8_t)(addr | 0x40U);
    }
    ok = WriteByte(addr, 0U);
    for (i = 0U; i < LCD_COLS; i++)
    {
        ok = ok && WriteByte((uint8_t)text16[i], LCD_RS);
    }
    return ok;
}

void LcdI2c_Scan(void)
{
    uint8_t a;
    uint8_t found = 0U;

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    for (a = 0x08U; a < 0x78U; a++)
    {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0)
        {
            Serial.print("I2C device at 0x");
            Serial.println((int)a, HEX);
            found++;
        }
    }
    if (found == 0U)
    {
        Serial.println("No I2C device found: check SDA/SCL wiring and power");
    }
}
