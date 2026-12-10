#pragma once
#include "stm32f411xe.h"

#define GPIO_NOPULL   0U
#define GPIO_PULLUP   1U
#define GPIO_PULLDOWN 2U

void gpio_out(GPIO_TypeDef *p, uint8_t pin);                                   /* push-pull */
void gpio_in (GPIO_TypeDef *p, uint8_t pin, uint8_t pull);
void gpio_out_od(GPIO_TypeDef *p, uint8_t pin);                                /* open-drain */
void gpio_af (GPIO_TypeDef *p, uint8_t pin, uint8_t af, uint8_t open_drain);   /* velocidade media */

static inline void    gpio_set  (GPIO_TypeDef *p, uint8_t pin) { p->BSRR = 1U << pin; }
static inline void    gpio_clear(GPIO_TypeDef *p, uint8_t pin) { p->BSRR = 1U << (pin + 16U); }
static inline uint8_t gpio_read (GPIO_TypeDef *p, uint8_t pin) { return (p->IDR >> pin) & 1U; }
