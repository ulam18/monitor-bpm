#include "gpio.h"

static void campo2(volatile uint32_t *r, uint8_t pin, uint32_t v)
{
  *r = (*r & ~(3U << (2U * pin))) | (v << (2U * pin));
}

static void clock_porta(GPIO_TypeDef *p)
{
  RCC->AHB1ENR |= 1U << (((uint32_t)p - GPIOA_BASE) >> 10);   /* portas a cada 0x400 */
  (void)RCC->AHB1ENR;                                         /* espera o clock propagar */
}

void gpio_out(GPIO_TypeDef *p, uint8_t pin)
{
  clock_porta(p);
  p->OTYPER &= ~(1U << pin);
  campo2(&p->MODER, pin, 1U);
}

void gpio_in(GPIO_TypeDef *p, uint8_t pin, uint8_t pull)
{
  clock_porta(p);
  campo2(&p->PUPDR, pin, pull);
  campo2(&p->MODER, pin, 0U);
}

void gpio_af(GPIO_TypeDef *p, uint8_t pin, uint8_t af, uint8_t open_drain)
{
  clock_porta(p);
  p->AFR[pin >> 3] = (p->AFR[pin >> 3] & ~(0xFU << (4U * (pin & 7U)))) | ((uint32_t)af << (4U * (pin & 7U)));
  if (open_drain) p->OTYPER |= 1U << pin; else p->OTYPER &= ~(1U << pin);
  campo2(&p->OSPEEDR, pin, 1U);
  campo2(&p->MODER, pin, 2U);
}

void gpio_out_od(GPIO_TypeDef *p, uint8_t pin)
{
  clock_porta(p);
  p->OTYPER |= 1U << pin;
  campo2(&p->MODER, pin, 1U);
}
