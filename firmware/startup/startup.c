#include <stdint.h>
#include "stm32f411xe.h"                 /* so para os numeros de IRQ (IRQn_Type) */

#pragma GCC diagnostic ignored "-Woverride-init"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define SRAM_START  0x20000000U                     /* Inicio da SRAM CORTEX-M */
#define SRAM_SIZE   (128U * 1024U)                  /* Tam. SRAM STM32F411 128K */
#define SRAM_END    ((SRAM_START) + (SRAM_SIZE) - 1)/* Final da SRAM STM32F411 */

#define STACK_START (SRAM_END + 1)                  /* Inicio da Stack */

#define N_EXC 16                                    /* Excecoes do nucleo */
#define N_IRQ 86                                    /* IRQs do STM32F411 (0 a 85) */

void main(void);

void reset_handler     (void);
void nmi_handler       (void) __attribute__ ((weak, alias("default_handler")));
void hardfault_handler (void) __attribute__ ((weak, alias("default_handler")));
void memmanage_handler (void) __attribute__ ((weak, alias("default_handler")));
void busfault_handler  (void) __attribute__ ((weak, alias("default_handler")));
void usagefault_handler(void) __attribute__ ((weak, alias("default_handler")));
void svc_handler       (void) __attribute__ ((weak, alias("default_handler")));
void debugmon_handler  (void) __attribute__ ((weak, alias("default_handler")));
void pendsv_handler    (void) __attribute__ ((weak, alias("default_handler")));
void systick_handler   (void) __attribute__ ((weak, alias("default_handler")));

/* Perifericos usados no projeto; os demais caem no default_handler */
void exti1_handler     (void) __attribute__ ((weak, alias("default_handler")));
void tim3_handler      (void) __attribute__ ((weak, alias("default_handler")));
void usart2_handler    (void) __attribute__ ((weak, alias("default_handler")));
void spi2_handler      (void) __attribute__ ((weak, alias("default_handler")));

void default_handler(void);

extern uint32_t _sdata;     /* Inicio da secao .data */
extern uint32_t _edata;     /* Fim da secao .data */
extern uint32_t _la_data;   /* Origem da secao .data na FLASH */

extern uint32_t _sbss;      /* Inicio da secao .bss */
extern uint32_t _ebss;      /* Fim da secao .bss */

uint32_t vectors[N_EXC + N_IRQ] __attribute__((section(".isr_vectors"))) =
{
  STACK_START,                            /* 0x0000 0000 */
  (uint32_t)reset_handler,                /* 0x0000 0004 */
  (uint32_t)nmi_handler,                  /* 0x0000 0008 */
  (uint32_t)hardfault_handler,            /* 0x0000 000c */
  (uint32_t)memmanage_handler,            /* 0x0000 0010 */
  (uint32_t)busfault_handler,             /* 0x0000 0014 */
  (uint32_t)usagefault_handler,           /* 0x0000 0018 */
  0,                                      /* 0x0000 001c */
  0,                                      /* 0x0000 0020 */
  0,                                      /* 0x0000 0024 */
  0,                                      /* 0x0000 0028 */
  (uint32_t)svc_handler,                  /* 0x0000 002c */
  (uint32_t)debugmon_handler,             /* 0x0000 0030 */
  0,                                      /* 0x0000 0034 */
  (uint32_t)pendsv_handler,               /* 0x0000 0038 */
  (uint32_t)systick_handler,              /* 0x0000 003c */

  /* IRQs de perifericos (posicao = N_EXC + IRQn). A tabela antiga tinha so as 16 excecoes
   * do nucleo: a 1a interrupcao do sensor (EXTI1) saltava para fora dela e travava.
   * Aqui todas as 86 apontam para o default_handler; as usadas sao sobrescritas abaixo
   * e os handlers fracos sao substituidos pelos drivers (ex.: exti1_handler em exti.c). */
  [N_EXC ... N_EXC + N_IRQ - 1] = (uint32_t)default_handler,
  [N_EXC + EXTI1_IRQn]          = (uint32_t)exti1_handler,
  [N_EXC + TIM3_IRQn]           = (uint32_t)tim3_handler,
  [N_EXC + USART2_IRQn]         = (uint32_t)usart2_handler,
  [N_EXC + SPI2_IRQn]           = (uint32_t)spi2_handler,
};

void reset_handler(void)
{
  uint32_t i; 

  /* Copia a secao .data para a RAM */
   
  uint32_t size = (uint32_t)&_edata - (uint32_t)&_sdata;
  uint8_t *pDst = (uint8_t*)&_sdata;                      /* SRAM */
  uint8_t *pSrc = (uint8_t*)&_la_data;                    /* FLASH */
  
  for(i = 0; i < size; i++)
  {
    *pDst++ = *pSrc++;
  }

  /* Preenche a secao .bss com zero */

  size = (uint32_t)&_ebss - (uint32_t)&_sbss;
  pDst = (uint8_t*)&_sbss;
  for(i = 0 ; i < size; i++)
  {
    *pDst++ = 0;
  }

  /* Chama a funcao main() */
  main();
}

void default_handler(void)
{
  while(1);
}
