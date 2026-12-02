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
