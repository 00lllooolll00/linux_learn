#include "bsp/key.h"
#include "bsp/gpio.h"
#include "bsp/delay.h"

#define DOWN 0

void bsp_key_init(void)
{
    IOMUXC_SetPinMux(IOMUXC_UART1_CTS_B_GPIO1_IO18, 0);
    /*
    bit 16:0 HYS 关闭
    bit [15:14]: 11 默认 22K 上拉
    bit [13]: 1 pull 功能
    bit [12]: 1 pull/keeper 使能
    bit [11]: 0 关闭开路输出
    bit [7:6]: 10 速度 100Mhz
    bit [5:3]: 000 关闭输出
    bit [0]: 0 低转换率 
    */
    IOMUXC_SetPinConfig(IOMUXC_UART1_CTS_B_GPIO1_IO18, 0xf080);

    bsp_gpio_config_t cfg = { 0 };
    cfg.direction = BSP_GPIO_INPUT;
    bsp_gpio_init(GPIO1, 18, &cfg);
}

bool bsp_key_read(void)
{
    int ret = 0;
    static bool release = true;

    if (release && bsp_gpio_read(GPIO1, 18) == DOWN)
    {
        bsp_sf_delay(10);
        if (bsp_gpio_read(GPIO1, 18) == DOWN)
        {
            ret = true;
            release = false;
        }
    }
    else if (!release && bsp_gpio_read(GPIO1, 18) != DOWN)
    {
        bsp_sf_delay(10);
        if (bsp_gpio_read(GPIO1, 18) != DOWN)
        {
            ret = false;
            release = true;
        }
    }

    return ret;
}
