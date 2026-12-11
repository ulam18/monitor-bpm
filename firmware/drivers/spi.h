#ifndef SPI_H
#define SPI_H

#include <stdint.h>

/* Configura o SPI2 como mestre, modo 0, 8 bits, MSB primeiro.
 * Pinos: PB13 = SCK, PB15 = MOSI (funcao alternativa AF5).
 * O CS e o DC NAO ficam aqui: quem controla e o dispositivo (ver oled.c). */
void spi2_init(void);

/* Envia n bytes e so retorna quando o ultimo bit saiu pelo MOSI. */
void spi2_enviar(const uint8_t *dados, uint16_t n);

#endif