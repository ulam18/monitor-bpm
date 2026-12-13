#include "telemetria.h"

static char *num(char *p, uint32_t v)
{
  char tmp[10]; uint8_t n = 0;
  do { tmp[n++] = (char)('0' + v % 10U); v /= 10U; } while (v);
  while (n) *p++ = tmp[--n];
  return p;
}

uint16_t telemetria_formata(char *buf, const Telemetria *t)
{
  char *p = buf;
  *p++ = '$'; *p++ = 'B'; *p++ = 'P'; *p++ = 'M';
  *p++ = ','; p = num(p, t->bpm);
  *p++ = ','; p = num(p, t->min);
  *p++ = ','; p = num(p, t->max);
  *p++ = ','; p = num(p, t->alarme ? 1U : 0U);
  *p++ = ','; p = num(p, t->dedo ? 1U : 0U);
  *p++ = ','; p = num(p, t->qualidade);
  *p++ = ','; p = num(p, t->ir_medio);
  *p++ = '\r'; *p++ = '\n'; *p = '\0';
  return (uint16_t)(p - buf);
}
