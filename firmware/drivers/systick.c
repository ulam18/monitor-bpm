#include "stm32f411xe.h"
#include "systick.h"

static volatile uint32_t ms;
static void (*hook)(void);

void systick_hook(void (*f)(void)) { hook = f; }

void systick_handler(void)
{
  ms++;
  if (hook) hook();
}

void systick_init(void)
{
  SysTick->LOAD = F_CPU / 1000U - 1U;
  SysTick->VAL  = 0;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

uint32_t systick_ms(void) { return ms; }

void delay_ms(uint32_t n)
{
  uint32_t t0 = ms;
  while (!systick_expired(t0, n));
}
