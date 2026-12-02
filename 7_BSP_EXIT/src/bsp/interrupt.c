#include "bsp/interrupt.h"
#include "imx6ul_drivers/core_ca7.h"

static uint32_t s_irq_nest;
static bsp_irq_handler_t s_irq_table[NUMBER_OF_INT_VECTORS];

void bsp_interrupt_init(void)
{
    GIC_Init();
    bsp_interrupt_table_init();
    __set_VBAR((uint32_t)0x87800000);
}

void bsp_interrupt_table_init(void)
{
    for (uint32_t i = 0; i < NUMBER_OF_INT_VECTORS; i++)
    {
        bsp_interrupt_register((IRQn_Type)i, bsp_interrupt_default_irqhanlder, NULL);
    }
}

void bsp_interrupt_register(IRQn_Type irq, bsp_sys_irq_handler_t handler, void *arg)
{
    if (irq >= NUMBER_OF_INT_VECTORS || !handler) return;

    s_irq_table[irq].cb = handler;
    s_irq_table[irq].arg = arg;
}

void bsp_interrupt_system_irqhanlder(uint32_t giccIar)
{
    uint32_t int_num = giccIar & 0x3FFUL;
    if (int_num == 1020 || int_num >= NUMBER_OF_INT_VECTORS) return;

    s_irq_nest++;
    s_irq_table[int_num].cb(int_num, s_irq_table[int_num].arg);
    s_irq_nest--;
}

void bsp_interrupt_default_irqhanlder(uint32_t giccIar, void *arg)
{
    for (;;);
}
