#ifndef UI_H
#define UI_H

#include <stdint.h>
#include <stdbool.h>

/* Inicializa SPI2 + OLED. Chame depois de inicializar o systick. */
void ui_init(void);

/* Chame em TODA volta do while(1). Ela mesma redesenha a tela a cada 100 ms. */
void ui_atualiza(void);

/* Informa o que o sensor leu:
 *   dedo      : true se ha dedo sobre o sensor
 *   bpm       : batimentos por minuto (0 = ainda nao calculado)
 *   qualidade : 0 (sem sinal) a 4 (sinal otimo)                             */
void monitor_atualiza(bool dedo, uint16_t bpm, uint8_t qualidade);

/* Converte a amplitude pico a pico do sinal IR em 0..4 barras.
 * Os limites em ui.c sao EXEMPLOS: calibre com o seu sensor. */
uint8_t calcula_qualidade(uint32_t amplitude_pulso);

#endif