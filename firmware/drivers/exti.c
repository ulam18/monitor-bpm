#include "exti.h"
#include "gpio.h"

volatile uint8_t exti1_pendente;

void exti1_handler(void)
{
  EXTI->PR = 1U << 1;                     /* limpa o pendente (escrever 1) */
  exti1_pendente = 1;
}

void exti1_init(void)
{
  gpio_in(GPIOB, 1, GPIO_NOPULL);                                        /* pull-up externo (R7, 10k) */
  RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
  (void)RCC->APB2ENR;
  SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(0xFU << 4)) | (1U << 4);    /* EXTI1 <- porta B */
  EXTI->FTSR |= 1U << 1;
  EXTI->PR    = 1U << 1;
  EXTI->IMR  |= 1U << 1;
  NVIC_EnableIRQ(EXTI1_IRQn);
  if (!gpio_read(GPIOB, 1)) exti1_pendente = 1;   /* INT ja estava baixo: ha dado esperando */
}
