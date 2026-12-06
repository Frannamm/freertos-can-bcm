#include "num_text.h"

void NumText_Dec3(char *dst, uint8_t value)
{
    dst[0] = (char)('0' + (value / 100U));
    dst[1] = (char)('0' + ((value / 10U) % 10U));
    dst[2] = (char)('0' + (value % 10U));
}

void NumText_Bits4(char *dst, uint8_t mask)
{
    uint8_t i;

    for (i = 0U; i < 4U; i++)
    {
        if (((mask >> i) & 1U) != 0U)
        {
            dst[i] = '1';
        }
        else
        {
            dst[i] = '0';
        }
    }
}
