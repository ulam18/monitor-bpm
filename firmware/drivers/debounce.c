#include "debounce.h"

void deb_amostra(Deb *d, uint8_t pressionado)
{
  uint8_t p = pressionado ? 1 : 0;
  if (p == d->estavel) { d->cont = 0; return; }            /* igual ao estado: zera a contagem */
  if (++d->cont < DEBOUNCE_MS) return;                     /* diferente, mas ainda nao por tempo suficiente */
  d->cont = 0;
  d->estavel = p;
  if (p) d->n_press++;                                     /* so o aperto gera evento */
}

uint8_t deb_evento(Deb *d)
{
  if (d->lido == d->n_press) return 0;
  d->lido++;
  return 1;
}
