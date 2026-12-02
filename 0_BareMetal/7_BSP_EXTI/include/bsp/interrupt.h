#ifndef BSP_INTERRUPT_H
#define BSP_INTERRUPT_H

#include "main.h"
#include "imx6ul_drivers/fsl_common.h"
#include "imx6ul_drivers/fsl_iomuxc.h"
#include "imx6ul_drivers/MCIMX6Y2.h"
#include "imx6ul_drivers/core_ca7.h"

typedef void (*bsp_sys_irq_handler_t)(uint32_t giccIar, void *arg);

typedef struct
{
    bsp_sys_irq_handler_t cb;
    void *arg;
} bsp_irq_handler_t;

void bsp_interrupt_init(void);
void bsp_interrupt_table_init(void);
void bsp_interrupt_register(IRQn_Type irq, bsp_sys_irq_handler_t handler, void *arg);
void bsp_interrupt_system_irqhanlder(uint32_t giccIar);
void bsp_interrupt_default_irqhanlder(uint32_t giccIar, void *arg);

#endif // BSP_INTERRUPT_H
