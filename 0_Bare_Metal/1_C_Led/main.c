#include "main.h"
#include <stdint.h>

void clk_enable(void)
{
    CCM_CCGR0 = UINT32_MAX;
    CCM_CCGR1 = UINT32_MAX;
    CCM_CCGR2 = UINT32_MAX;
    CCM_CCGR3 = UINT32_MAX;
    CCM_CCGR4 = UINT32_MAX;
    CCM_CCGR5 = UINT32_MAX;
    CCM_CCGR6 = UINT32_MAX;
}

void led_init(void)
{
    SW_MUX_GPIO1_IO03 = 0x05; // GPIO1_IO3 复用为普通GPIO

    SW_PAD_GPIO1_IO03 = 0x10b0; // GPIO1_IO3 IO 属性

    GPIO1_GDIR = 0x00000008;
    GPIO1_DR = 0;
}

// 低电平点亮
void led_on(void)
{
    GPIO1_DR &= ~(1 << 3);
}

void led_off(void)
{
    GPIO1_DR |= (1 << 3);
}

void sf_delay(volatile uint32_t n)
{
    while (n--)
    {
        uint32_t t = 0x7ff;
        while (t--);
    }
}

int main(void)
{
    clk_enable();
    led_init();

    for (;;)
    {
        led_off();
        sf_delay(500);
        led_on();
        sf_delay(500);
    }
}
