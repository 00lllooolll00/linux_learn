#include "bsp/led.h"
#include "imx6ul_drivers/fsl_common.h"
#include "imx6ul_drivers/fsl_iomuxc.h"
#include "imx6ul_drivers/MCIMX6Y2.h"

void bsp_led_init(void)
{
    IOMUXC_SetPinMux(IOMUXC_GPIO1_IO03_GPIO1_IO03, 0);
    IOMUXC_SetPinConfig(IOMUXC_GPIO1_IO03_GPIO1_IO03, 0x10b0);

    GPIO1->GDIR |= (1 << 3);
    GPIO1->DR &= ~(1 << 3);
}

void bsp_led_on(void)
{
    GPIO1->DR &= ~(1 << 3);
}

void bsp_led_off(void)
{
    GPIO1->DR |= (1 << 3);
}
