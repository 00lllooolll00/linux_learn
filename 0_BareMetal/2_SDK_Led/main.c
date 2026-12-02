#include "fsl_common.h"
#include "fsl_iomuxc.h"
#include "MCIMX6Y2.h"
#include "main.h"

void clk_enable(void)
{
    CCM->CCGR0 = UINT32_MAX;
    CCM->CCGR1 = UINT32_MAX;
    CCM->CCGR2 = UINT32_MAX;
    CCM->CCGR3 = UINT32_MAX;
    CCM->CCGR4 = UINT32_MAX;
    CCM->CCGR5 = UINT32_MAX;
    CCM->CCGR6 = UINT32_MAX;
}

void led_init(void)
{
    IOMUXC_SetPinMux(IOMUXC_GPIO1_IO03_GPIO1_IO03, 0);
    IOMUXC_SetPinConfig(IOMUXC_GPIO1_IO03_GPIO1_IO03, 0x10b0);

    GPIO1->GDIR |= (1 << 3);
    GPIO1->DR &= ~(1 << 3);
}

void led_on(void)
{
    GPIO1->DR &= ~(1 << 3);
}

void led_off(void)
{
    GPIO1->DR |= (1 << 3);
}

void sf_delay(uint32_t n)
{
    uint32_t n1 = n;
    while (n1--)
    {
        uint32_t n2 = 0x7ff;
        while (n2--);
    }
}

int main(void)
{
    clk_enable();
    led_init();
    for (;;)
    {
        led_on();
        sf_delay(500);
        led_off();
        sf_delay(500);
    }
}
