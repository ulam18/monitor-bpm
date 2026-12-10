#include "stm32f411xe.h"

#define LED_VERDE 8U /* PA8 */

static void atraso(void)
{
  for (volatile uint32_t i = 0; i < 400000; i++);
}

void main(void)
{
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
  (void)RCC->AHB1ENR;                                   /* espera o clock propagar */
  GPIOA->MODER = (GPIOA->MODER & ~(3U << (2 * LED_VERDE))) | (1U << (2 * LED_VERDE)); /* saida; preserva PA13/PA14 (SWD) */

  for (;;)
  {
    GPIOA->BSRR = 1U << LED_VERDE;
    atraso();
    GPIOA->BSRR = 1U << (LED_VERDE + 16);
    atraso();
  }
}
