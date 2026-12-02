#include "bsp/beep.h"
#include "imx6ul_drivers/fsl_common.h"
#include "imx6ul_drivers/fsl_iomuxc.h"
#include "imx6ul_drivers/MCIMX6Y2.h"

void bsp_beep_init(void)
{
    IOMUXC_SetPinMux(IOMUXC_SNVS_SNVS_TAMPER1_GPIO5_IO01, 0);
    IOMUXC_SetPinConfig(IOMUXC_SNVS_SNVS_TAMPER1_GPIO5_IO01, 0x10b0);

    GPIO5->GDIR |= (1 << 1);
    GPIO5->DR &= ~(1 << 1);
}

void bsp_beep_on(void)
{
    GPIO5->DR |= (1 << 1);
}

void bsp_beep_off(void)
{
    GPIO5->DR &= ~(1 << 1);
}
