/* STEP 2 - I2C scan + LCD 16x2 hello (PCF8574 backpack).
 * Wiring: SDA=GPIO21, SCL=GPIO22, LCD VCC=5V (VIN), GND=GND.
 * Expected: the Serial Monitor lists the I2C address (0x27 or 0x3F), the LCD shows text.
 * If the LCD is lit but blank, turn the small contrast screw on the backpack. */
#include <Wire.h>

#define PIN_SDA 21
#define PIN_SCL 22
uint8_t lcdAddr = 0x27;

#define LCD_RS 0x01
#define LCD_EN 0x04
#define LCD_BL 0x08

bool expWrite(uint8_t v)
{
    Wire.beginTransmission(lcdAddr);
    Wire.write(v);
    return (Wire.endTransmission() == 0);
}

void nibble(uint8_t n, uint8_t rs)
{
    uint8_t b = (uint8_t)((n << 4) | LCD_BL | rs);
    expWrite(b | LCD_EN);
    delayMicroseconds(2);
    expWrite(b);
    delayMicroseconds(60);
}

void lcdByte(uint8_t v, uint8_t rs) { nibble(v >> 4, rs); nibble(v & 0x0F, rs); }

void lcdInit()
{
    delay(50);
    nibble(0x3, 0); delay(5);
    nibble(0x3, 0); delayMicroseconds(200);
    nibble(0x3, 0);
    nibble(0x2, 0);
    lcdByte(0x28, 0); lcdByte(0x0C, 0); lcdByte(0x01, 0); delay(3); lcdByte(0x06, 0);
}

void lcdPrint(uint8_t row, const char *s)
{
    lcdByte(0x80 | (row ? 0x40 : 0x00), 0);
    for (uint8_t i = 0; s[i] != 0 && i < 16; i++) { lcdByte((uint8_t)s[i], LCD_RS); }
}

void setup()
{
    Serial.begin(115200);
    delay(500);
    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(100000);

    bool found = false;
    for (uint8_t a = 0x08; a < 0x78; a++)
    {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0)
        {
            Serial.print("I2C device at 0x");
            Serial.println(a, HEX);
            if (!found) { lcdAddr = a; found = true; }
        }
    }
    if (!found) { Serial.println("No I2C device found: check wiring"); return; }

    lcdInit();
    lcdPrint(0, "ESP32 dashboard");
    lcdPrint(1, "LCD OK");
}

void loop() { delay(1000); }
