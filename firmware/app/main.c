#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "exti.h"
#include "max30102.h"

#define LED_VERDE 8U /* PA8 */
#define LED_VERM  9U /* PA9 */

uint32_t amostras[32];      /* inspecionar no GDB */
int      ultimo_status;
int      ultimo_n;

void main(void)
{
  systick_init();
  gpio_out(GPIOA, LED_VERDE);
  gpio_out(GPIOA, LED_VERM);
  i2c_init();

  ultimo_status = max30102_init();
  if (ultimo_status) { gpio_set(GPIOA, LED_VERM); for (;;); }   /* falha na init: LED vermelho fixo */
  exti1_init();

  for (;;)
  {
    if (exti1_pendente)
    {
      exti1_pendente = 0;
      ultimo_n = max30102_read(amostras, 32);
      if (ultimo_n < 0) gpio_set(GPIOA, LED_VERM);
      else { gpio_clear(GPIOA, LED_VERM); gpio_set(GPIOA, LED_VERDE); delay_ms(20); gpio_clear(GPIOA, LED_VERDE); }
    }
  }
}
