#pragma once
#include <stdint.h>

/* USART2 para o PC (via adaptador CH340): PA2 = TX, PA3 = RX (AF7), 8N1, por consulta (sem interrupcao).
 * APB1 a 16 MHz: BRR = 16 MHz / 115200 = 139 (erro de 0,08%). */
#define UART_BAUD 115200U

void    uart_init(void);
void    uart_putc(char c);                        /* espera o TXE */
void    uart_write(const char *s, uint16_t n);
void    uart_puts(const char *s);
int     uart_getc(void);                          /* -1 se nao ha byte; limpa overrun */
