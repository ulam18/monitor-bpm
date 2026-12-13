/* Teste do formato da linha enviada ao PC, no PC. */
#include <stdio.h>
#include <string.h>
#include "telemetria.h"

static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
  char b[TELEMETRIA_MAX];
  Telemetria t = { 72, 60, 100, 0, 1, 3, 48213 };
  uint16_t n = telemetria_formata(b, &t);
  CHECK(strcmp(b, "$BPM,72,60,100,0,1,3,48213\r\n") == 0);
  CHECK(n == strlen(b));

  Telemetria z = { 0, 40, 200, 0, 0, 0, 0 };                 /* zeros: um digito, sem string vazia */
  telemetria_formata(b, &z);
  CHECK(strcmp(b, "$BPM,0,40,200,0,0,0,0\r\n") == 0);

  Telemetria m = { 999, 65535, 65535, 7, 9, 4, 4294967295u }; /* valores maximos cabem em TELEMETRIA_MAX; flags viram 0/1 */
  n = telemetria_formata(b, &m);
  CHECK(strcmp(b, "$BPM,999,65535,65535,1,1,4,4294967295\r\n") == 0);
  CHECK(n < TELEMETRIA_MAX);

  printf("%s %d verificacoes, %d falhas\n", falhas ? "FALHA" : "ok   ", total, falhas);
  return falhas != 0;
}
