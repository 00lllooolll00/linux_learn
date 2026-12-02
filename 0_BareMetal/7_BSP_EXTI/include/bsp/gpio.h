#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include "main.h"
#include "imx6ul_drivers/fsl_common.h"
#include "imx6ul_drivers/fsl_iomuxc.h"
#include "imx6ul_drivers/MCIMX6Y2.h"

typedef enum
{
    BSP_GPIO_INPUT,
    BSP_GPIO_OUTPUT,
} bsp_gpio_direction_e;

typedef enum
{
    BSP_GPIO_INT_NONE,
    BSP_GPIO_INT_LOW,
    BSP_GPIO_INT_HIGH,
    BSP_GPIO_INT_RISING,
    BSP_GPIO_INT_FALLING,
    BSP_GPIO_INT_RISING_OR_FALLING,
} bsp_gpio_interrupt_e;

typedef struct
{
    bsp_gpio_direction_e direction;
    bsp_gpio_interrupt_e interrupt;
    uint8_t output_level;
} bsp_gpio_config_t;

void bsp_gpio_init(GPIO_Type *base, uint32_t pin, const bsp_gpio_config_t *cfg);
uint32_t bsp_gpio_read(GPIO_Type *base, uint32_t pin);
void bsp_gpio_set(GPIO_Type *base, uint32_t pin, uint32_t value);
void bsp_gpio_int_config(GPIO_Type *base, uint32_t pin, bsp_gpio_interrupt_e mode);
void bsp_gpio_int_enable(GPIO_Type *base, uint32_t pin);
void bsp_gpio_int_disable(GPIO_Type *base, uint32_t pin);
void bsp_gpio_int_clear_flags(GPIO_Type *base, uint32_t pin);

#endif // BSP_GPIO_H
