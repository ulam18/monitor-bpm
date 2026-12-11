#include "stm32f411xe.h"
#include "buzzer.h"
#include "gpio.h"
#include "systick.h"

#define TIM3_CLK_HZ  1000000U                              /* apos o prescaler */
#define TIM3_ARR     (TIM3_CLK_HZ / BUZZER_HZ - 1U)        /* 2700 Hz -> 369 -> 2702,7 Hz (erro de 0,1%) */
#define TIM3_CCR     ((TIM3_ARR + 1U) * BUZZER_DUTY_PCT / 100U)

void buzzer_init(void)
{
  gpio_af(GPIOB, 4, 2, 0);                                 /* PB4 = TIM3_CH1 (AF2), push-pull */

  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
  (void)RCC->APB1ENR;

  TIM3->PSC   = F_CPU / TIM3_CLK_HZ - 1U;                  /* 16 MHz -> 1 MHz */
  TIM3->ARR   = TIM3_ARR;
  TIM3->CCR1  = 0;                                         /* comeca mudo */
  TIM3->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;   /* PWM modo 1, com preload */
  TIM3->CCER  = TIM_CCER_CC1E;                             /* liga a saida do canal 1 */
  TIM3->CR1   = TIM_CR1_ARPE;
  TIM3->EGR   = TIM_EGR_UG;                                /* carrega PSC/ARR/CCR1 */
  TIM3->CR1  |= TIM_CR1_CEN;
}

void buzzer_liga(void)    { TIM3->CCR1 = TIM3_CCR; }
void buzzer_desliga(void) { TIM3->CCR1 = 0; }

void buzzer_alarme(uint8_t ativo, uint32_t agora)
{
  if (ativo && ((agora / BUZZER_BIP_MS) & 1U) == 0U) buzzer_liga();
  else                                               buzzer_desliga();
}
