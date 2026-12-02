#include "bsp/clk.h"
#include "imx6ul_drivers/fsl_common.h"
#include "imx6ul_drivers/fsl_iomuxc.h"
#include "imx6ul_drivers/MCIMX6Y2.h"

void bsp_clk_enable(void)
{
    CCM->CCGR0 = UINT32_MAX;
    CCM->CCGR1 = UINT32_MAX;
    CCM->CCGR2 = UINT32_MAX;
    CCM->CCGR3 = UINT32_MAX;
    CCM->CCGR4 = UINT32_MAX;
    CCM->CCGR5 = UINT32_MAX;
    CCM->CCGR6 = UINT32_MAX;
}

void bsp_clk_init(void)
{
    // 设置 ARM 内核时钟为 528M
    if (!(((CCM->CCSR) >> 2) & 0x1))
    {
        CCM->CCSR &= ~(1 << 8);
        CCM->CCSR |= (1 << 2);
    }

    CCM_ANALOG->PLL_ARM = (1 << 13) | ((88 << 0) & 0x7f);
    CCM->CCSR &= ~(1 << 2);
    CCM->CACRR = 1;

    // 设置 PLL2(SYS PLL)的 PFD
    uint32_t reg = CCM_ANALOG->PFD_528;
    reg &= ~(0x3f3f3f3f);
    reg |= 22 << 24;
    reg |= 24 << 16;
    reg |= 16 << 8;
    reg |= 27 << 0;
    CCM_ANALOG->PFD_528 = reg;

    // 设置 PLL3(USB1) 的 PFD
    reg = 0;
    reg = CCM_ANALOG->PFD_480;
    reg &= ~(0x3f3f3f3f);
    reg |= 19 << 24;
    reg |= 17 << 16;
    reg |= 16 << 8;
    reg |= 12 << 0;
    CCM_ANALOG->PFD_480 = reg;

    // 设置 AHB 最小时钟 6M 最大 132M
    CCM->CBCMR &= ~(3 << 18);
    CCM->CBCMR |= (1 << 18);
    CCM->CBCDR &= ~(1 << 25);
    while (CCM->CDHIPR & (1 << 5)); // 等待握手完毕

#if 0
    // 先关闭 AHB_ROOT_CLK 输出
    CCM->CBCDR &= ~(7 << 10);
    CCM->CBCDR |= 2 << 10;
    while(CCM->CDHIPR & (1 << 1));
#endif

    // 设置 IPG_CLK_ROOT 最小 3M 最大 66M
    CCM->CBCDR &= ~(3 << 8);
    CCM->CBCDR |= 1 << 8;

    // 设置 PERCLK_CLK_ROOT 时钟
    CCM->CSCMR1 &= ~(1 << 6);
    CCM->CSCMR1 &= ~(7 << 0);
    bsp_clk_enable();
}
