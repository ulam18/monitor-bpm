#pragma once
#include <stdint.h>

/* Debounce por software: o nivel so muda quando o valor lido discorda do estado atual por
 * DEBOUNCE_MS amostras seguidas (1 amostra por ms). Uma oscilacao mais curta que isso e descartada.
 * Logica pura, sem hardware: testada no PC (tests/test_debounce.c). */
#define DEBOUNCE_MS 20U

typedef struct {
  volatile uint8_t estavel;     /* 1 = pressionado (ja confirmado) */
  volatile uint8_t n_press;     /* apertos confirmados desde o inicio (contador, da a volta em 256) */
  uint8_t cont;                 /* amostras seguidas diferentes do estado atual */
  uint8_t lido;                 /* apertos ja entregues a quem consome */
} Deb;

void    deb_amostra(Deb *d, uint8_t pressionado);   /* chamar a cada 1 ms (escritor: interrupcao) */
uint8_t deb_evento(Deb *d);                         /* 1 por aperto novo, ate esvaziar (leitor: laco principal) */
