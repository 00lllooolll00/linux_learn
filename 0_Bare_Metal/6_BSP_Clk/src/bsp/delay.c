#include "bsp/delay.h"

void bsp_sf_delay(uint32_t n)
{
    uint32_t n1 = n;
    while (n1--)
    {
        uint32_t n2 = 0x7ff;
        while (n2--);
    }
}


