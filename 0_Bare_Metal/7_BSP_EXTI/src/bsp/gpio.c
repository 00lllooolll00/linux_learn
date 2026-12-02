#include "bsp/gpio.h"

void bsp_gpio_init(GPIO_Type *base, uint32_t pin, const bsp_gpio_config_t *cfg)
{
    if (cfg->direction == BSP_GPIO_INPUT) base->GDIR &= ~(1 << pin);
    else
    {
        base->GDIR |= (1 << pin);
        bsp_gpio_set(base, pin, cfg->output_level);
    }

    bsp_gpio_int_config(base, pin, cfg->interrupt);
}

uint32_t bsp_gpio_read(GPIO_Type *base, uint32_t pin)
{
    return (base->DR >> pin) & 0x1;
}

void bsp_gpio_set(GPIO_Type *base, uint32_t pin, uint32_t value)
{
    if (value) base->DR |= (1 << pin);
    else base->DR &= ~(1 << pin);
}

void bsp_gpio_int_config(GPIO_Type *base, uint32_t pin, bsp_gpio_interrupt_e mode)
{
    volatile uint32_t *icr;
    uint32_t icrShift;

    icrShift = pin;

    base->EDGE_SEL &= ~(1U << pin);

    if (pin < 16)
    {
        icr = &(base->ICR1);
    }
    else
    {
        icr = &(base->ICR2);
        icrShift -= 16;
    }

    switch (mode)
    {
        case (BSP_GPIO_INT_LOW):
            *icr &= ~(3U << (2 * icrShift));
            break;
        case (BSP_GPIO_INT_HIGH):
            *icr = (*icr & (~(3U << (2 * icrShift)))) | (1U << (2 * icrShift));
            break;
        case (BSP_GPIO_INT_RISING):
            *icr = (*icr & (~(3U << (2 * icrShift)))) | (2U << (2 * icrShift));
            break;
        case (BSP_GPIO_INT_FALLING):
            *icr |= (3U << (2 * icrShift));
            break;
        case (BSP_GPIO_INT_RISING_OR_FALLING):
            base->EDGE_SEL |= (1U << pin);
            break;
        default:
            break;
    }
}

void bsp_gpio_int_enable(GPIO_Type *base, uint32_t pin)
{
    base->IMR |= (1 << pin);
}

void bsp_gpio_int_disable(GPIO_Type *base, uint32_t pin)
{
    base->IMR &= ~(1 << pin);
}

void bsp_gpio_int_clear_flags(GPIO_Type *base, uint32_t pin)
{
    base->ISR |= (1 << pin);
}
