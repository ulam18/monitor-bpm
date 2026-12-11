#pragma once
#include <stdint.h>

#define F_CPU 16000000U                  /* HSI, sem PLL */

void     systick_init(void);             /* tick de 1 ms */
uint32_t systick_ms(void);
void     delay_ms(uint32_t n);
void     systick_hook(void (*f)(void));   /* f roda a cada 1 ms, dentro da interrupcao (curta!) */

/* true se passaram dt ms desde t0 (seguro contra overflow do contador) */
static inline uint8_t systick_expired(uint32_t t0, uint32_t dt)
{
  return (uint32_t)(systick_ms() - t0) >= dt;
}
