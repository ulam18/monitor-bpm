#ifndef OLED_H
#define OLED_H

#include <stdint.h>

/* Display SSD1306 128x64 via SPI2.
 * Pinos: PB12 = CS, PB14 = DC, PA4 = RES (SCK/MOSI estao em spi.c).
 * Chame spi2_init() ANTES de oled_init(). */
void oled_init(void);

/* O desenho e feito num framebuffer na RAM; so aparece no display
 * depois de oled_atualiza(). */
void oled_limpa(void);          /* apaga o framebuffer                   */
void oled_atualiza(void);       /* envia os 1024 bytes ao display        */

void oled_pixel(int x, int y);
void oled_retangulo_cheio(int x, int y, int largura, int altura);
void oled_retangulo_vazio(int x, int y, int largura, int altura);

void oled_texto(int x, int y, const char *texto, int escala);
void oled_texto_centro(int y, const char *texto, int escala);

void oled_coracao(int x, int y, int escala);                 /* 11x10 px * escala */
void oled_barras(int x, int y_base, uint8_t nivel);          /* nivel 0..4        */

#endif