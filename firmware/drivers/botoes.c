#include "botoes.h"
#include "debounce.h"
#include "gpio.h"
#include "systick.h"

static Deb b[2];

static void amostra_1ms(void)                                 /* roda dentro da interrupcao do SysTick */
{
  deb_amostra(&b[BOTAO_MODO],   !gpio_read(GPIOA, 0));        /* ativo em nivel baixo (pull-up externo) */
  deb_amostra(&b[BOTAO_AJUSTE], !gpio_read(GPIOA, 1));
}

void botoes_init(void)
{
  gpio_in(GPIOA, 0, GPIO_NOPULL);                             /* pull-up de 10k no esquemático (R14, R12) */
  gpio_in(GPIOA, 1, GPIO_NOPULL);
  b[BOTAO_MODO].estavel   = !gpio_read(GPIOA, 0);             /* botao ja apertado na partida nao gera evento */
  b[BOTAO_AJUSTE].estavel = !gpio_read(GPIOA, 1);
  systick_hook(amostra_1ms);
}

uint8_t botao_evento(uint8_t id)      { return deb_evento(&b[id]); }
uint8_t botao_pressionado(uint8_t id) { return b[id].estavel; }
