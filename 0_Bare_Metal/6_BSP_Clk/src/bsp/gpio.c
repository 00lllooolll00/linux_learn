#include "bsp/gpio.h"

void bsp_gpio_init(GPIO_Type *base, uint32_t pin, const bsp_gpio_config_t *cfg)
{
    if (cfg->direction == BSP_GPIO_INPUT) base->GDIR &= ~(1 << pin);
    else
    {
        base->GDIR |= (1 << pin);
        bsp_gpio_set(base, pin, cfg->output_level);
    }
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
