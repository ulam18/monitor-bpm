#pragma once
#include <stdint.h>

/* Uma linha de texto por bloco de amostras, para o grafico no PC:
 *   $BPM,<bpm>,<min>,<max>,<alarme>,<dedo>,<qualidade>,<ir_medio>\r\n
 * Exemplo: $BPM,72,60,100,0,1,3,48213\r\n  (bpm 0 = sem medida). Logica pura, testada no PC. */
#define TELEMETRIA_MAX 64U

typedef struct {
  uint16_t bpm, min, max;
  uint8_t  alarme, dedo, qualidade;
  uint32_t ir_medio;
} Telemetria;

uint16_t telemetria_formata(char *buf, const Telemetria *t);   /* devolve o tamanho (sem '\0'); buf >= TELEMETRIA_MAX */
