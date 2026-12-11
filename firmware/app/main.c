#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "exti.h"
#include "max30102.h"
#include "ui.h"                 
#include <stdbool.h>            

#define LED_VERDE 8U /* PA8 */
#define LED_VERM  9U /* PA9 */

/* NOVO: limite para considerar que ha dedo sobre o sensor.
 * Com dedo, o valor bruto sobe muito. Calibre olhando "amostras" no GDB. */
#define LIMIAR_DEDO  20000U

uint32_t amostras[32];      /* inspecionar no GDB */
int      ultimo_status;
int      ultimo_n;

/* NOVO: transforma as amostras lidas em "dedo" e "qualidade" para o OLED.
 * O BPM ainda nao e calculado aqui: enviamos 0, e a tela mostra "Medindo...". */
static void processa_amostras(int n)
{
  uint32_t minimo = amostras[0];
  uint32_t maximo = amostras[0];
  uint32_t soma   = 0;

  for (int i = 0; i < n; i++) {
    if (amostras[i] < minimo) minimo = amostras[i];
    if (amostras[i] > maximo) maximo = amostras[i];
    soma += amostras[i];
  }

  bool    dedo = (soma / (uint32_t)n) > LIMIAR_DEDO;
  uint8_t qual = dedo ? calcula_qualidade(maximo - minimo) : 0;

  monitor_atualiza(dedo, 0, qual);
}

void main(void)
{
  systick_init();
  gpio_out(GPIOA, LED_VERDE);
  gpio_out(GPIOA, LED_VERM);
  i2c_init();
  ui_init();                                  /* NOVO: SPI2 + OLED */

  ultimo_status = max30102_init();
  if (ultimo_status) {
    gpio_set(GPIOA, LED_VERM);                /* falha na init: LED vermelho fixo */
    for (;;) ui_atualiza();                   /* NOVO: OLED fica em "Modo de Espera" */
  }
  exti1_init();

  for (;;)
  {
    ui_atualiza();                            /* NOVO: redesenha a cada 100 ms */

    if (exti1_pendente)
    {
      exti1_pendente = 0;
      ultimo_n = max30102_read(amostras, 32);
      if (ultimo_n < 0) gpio_set(GPIOA, LED_VERM);
      else {
        gpio_clear(GPIOA, LED_VERM);
        gpio_set(GPIOA, LED_VERDE);
        delay_ms(20);
        gpio_clear(GPIOA, LED_VERDE);
        /* max30102_read() devolve 0 quando a FIFO nao tem amostras novas. Nesse caso
         * processa_amostras() dividiria por n = 0 e leria amostras[0] de uma leitura antiga. */
        if (ultimo_n > 0) processa_amostras(ultimo_n);   /* NOVO: manda dedo/qualidade ao OLED */
      }
    }
  }
}
