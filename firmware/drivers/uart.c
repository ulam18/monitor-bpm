#include "stm32f411xe.h"
#include "uart.h"
#include "gpio.h"
#include "systick.h"

void uart_init(void)
{
  gpio_af(GPIOA, 2, 7, 0);                                 /* TX */
  gpio_af(GPIOA, 3, 7, 0);                                 /* RX */

  RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
  (void)RCC->APB1ENR;

  USART2->BRR = (F_CPU + UART_BAUD / 2U) / UART_BAUD;      /* oversampling de 16: BRR = fclk / baud */
  USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
  while (!(USART2->SR & USART_SR_TXE)) { }
  USART2->DR = (uint8_t)c;
}

void uart_write(const char *s, uint16_t n) { while (n--) uart_putc(*s++); }
void uart_puts(const char *s)              { while (*s) uart_putc(*s++); }

int uart_getc(void)
{
  uint32_t sr = USART2->SR;
  if (sr & (USART_SR_RXNE | USART_SR_ORE)) return (int)(USART2->DR & 0xFFU);   /* ler o DR limpa RXNE e ORE */
  return -1;
}
