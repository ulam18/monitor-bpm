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

/* Faixa do alarme, para a tela de ajuste e o aviso de alarme:
 *   min, max : limites atuais em BPM
 *   edicao   : 0 = nao esta editando, 1 = editando o minimo, 2 = editando o maximo
 *   alarme   : 1 = alarme ativo (a tela ganha uma moldura)                    */
void ui_faixa(uint16_t min, uint16_t max, uint8_t edicao, uint8_t alarme);

#endif