#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "exti.h"
#include "botoes.h"
#include "alarme.h"
#include "buzzer.h"
#include "uart.h"
#include "telemetria.h"
#include "max30102.h"
#include "bpm.h"
#include "ui.h"
#include "vigia.h"
#include <stdbool.h>

#define LED_VERDE 8U /* PA8 */
#define LED_VERM  9U /* PA9 */

/* NOVO: limite para considerar que ha dedo sobre o sensor.
 * Com dedo, o valor bruto sobe muito. Calibre olhando "amostras" no GDB. */
#define LIMIAR_DEDO  20000U

uint32_t amostras[32];      /* inspecionar no GDB */
int      ultimo_status;
int      ultimo_n;
volatile uint32_t cont_modo, cont_ajuste;   /* T5: apertos confirmados, conferir no GDB (50 apertos = 50) */
volatile uint16_t bpm_atual;                /* ultimo BPM valido (0 = sem medida); alimenta o alarme; ver no GDB */
static uint32_t   t_tentativa;              /* instante da ultima tentativa de leitura */
static uint8_t    falha_leitura;            /* 1 = a ultima leitura I2C falhou */
static Vigia      vigia;                    /* quando reiniciar o sensor e quando acender o verde (app/vigia.c) */
volatile uint32_t diag_reinits;             /* vezes que o sensor foi reiniciado por falta de dado (ver no GDB) */

/* Diagnostico (so leitura, no GDB: p diag_media, p diag_max_intervalo_ms, p max30102_diag).
 * Se "media" < LIMIAR_DEDO o BPM nem e calculado; "max - min" e a amplitude do pulso. */
volatile uint32_t diag_min, diag_max, diag_media, diag_blocos, diag_max_intervalo_ms, diag_falhas_init;
volatile uint8_t  diag_dedo;
static uint32_t   diag_t_bloco;

/* Gravacao do sinal bruto (ultimos ~5 s a 100 amostras/s) para analisar no PC: ver captura.gdb */
#define DIAG_RAW_N 512
volatile uint32_t diag_raw[DIAG_RAW_N];
volatile uint32_t diag_raw_i;                  /* total gravado; proxima posicao = diag_raw_i % 512 */

/* NOVO: transforma as amostras lidas em "dedo", "qualidade" e BPM para o OLED.
 * O BPM vem de bpm_processa() (app/bpm.c): 0 enquanto nao ha medida confiavel, e a tela mostra "Medindo...". */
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

  for (int i = 0; i < n; i++) diag_raw[diag_raw_i++ % DIAG_RAW_N] = amostras[i];
  diag_min = minimo; diag_max = maximo; diag_media = soma / (uint32_t)n;   /* diagnostico: ver no GDB */

  bool    dedo = (soma / (uint32_t)n) > LIMIAR_DEDO;
  diag_dedo = dedo;
  uint8_t qual = dedo ? calcula_qualidade(maximo - minimo) : 0;

  uint16_t bpm = 0;
  if (dedo) { for (int i = 0; i < n; i++) bpm = bpm_processa(amostras[i]); }
  else      bpm_reset();                      /* dedo saiu: a proxima medida recomeca do zero */

  bpm_atual = bpm;
  monitor_atualiza(dedo, bpm, qual);

  /* UART: uma linha por bloco, para o grafico no PC */
  Telemetria t = { bpm, alarme_min(), alarme_max(), alarme_ativo(), dedo, qual, soma / (uint32_t)n };
  char linha[TELEMETRIA_MAX];
  uart_write(linha, telemetria_formata(linha, &t));
}

void main(void)
{
  systick_init();
  gpio_out(GPIOA, LED_VERDE);
  gpio_out(GPIOA, LED_VERM);
  botoes_init();                              /* PA0/PA1 + debounce de 20 ms no SysTick */
  alarme_init();                              /* faixa inicial 60 a 100 BPM */
  buzzer_init();                              /* TIM3 CH1 no PB4, comeca mudo */
  uart_init();                                /* USART2 no PA2/PA3, 115200 8N1 */
  i2c_init();
  ui_init();                                  /* NOVO: SPI2 + OLED */

  /* Tenta de novo a cada 500 ms (com recuperacao do barramento): uma falha no boot, por exemplo
   * sensor ainda subindo ou SDA preso depois de o depurador parar a CPU no meio de uma
   * transacao, nao pode deixar a placa em "Modo de Espera" para sempre. */
  uint32_t t_init = systick_ms();
  while ((ultimo_status = max30102_init()) != 0) {
    diag_falhas_init++;
    gpio_set(GPIOA, LED_VERM);                /* falha na init: LED vermelho fixo */
    i2c_recover();
    while (!systick_expired(t_init, 500U)) ui_atualiza();   /* OLED fica em "Modo de Espera" */
    t_init = systick_ms();
  }
  gpio_clear(GPIOA, LED_VERM);
  exti1_init();

  t_tentativa = systick_ms();
  vigia_init(&vigia, t_tentativa);            /* carencia de VIGIA_SEM_DADO_MS antes da 1a re-init */

  for (;;)
  {
    ui_atualiza();                            /* NOVO: redesenha a cada 100 ms */

    uint32_t agora = systick_ms();

    if (botao_evento(BOTAO_MODO))   { cont_modo++;   alarme_modo(agora); }     /* entra na edicao / alterna minimo e maximo */
    if (botao_evento(BOTAO_AJUSTE)) { cont_ajuste++; alarme_ajuste(agora); }   /* soma 5 BPM ao limite em edicao */

    if (vigia_sem_dado(&vigia, agora)) bpm_atual = 0;                  /* sensor parou: nao alarma com BPM velho */
    alarme_atualiza(bpm_atual, agora);                                         /* tambem encerra a edicao por tempo */
    ui_faixa(alarme_min(), alarme_max(), (uint8_t)alarme_edicao(), alarme_ativo());

    buzzer_alarme(alarme_ativo(), agora);                                      /* bipes de 200 ms enquanto o alarme estiver ativo */

    /* LED vermelho: alarme de BPM ou falha de leitura. */
    if (alarme_ativo() || falha_leitura) gpio_set(GPIOA, LED_VERM);
    else                                 gpio_clear(GPIOA, LED_VERM);

    /* INT e ativo em baixo: nivel baixo = sensor ainda tem dado. Cobre borda perdida. */
    if (!gpio_read(GPIOB, 1)) exti1_pendente = 1;    /* Rede de seguranca: sem nenhuma tentativa ha 1 s, le mesmo sem interrupcao. */
    if (systick_expired(t_tentativa, 1000U)) exti1_pendente = 1;
    if (exti1_pendente) t_tentativa = systick_ms();

    /* LED verde: flash de VIGIA_VERDE_MS a cada bloco com amostras (nao trava o laco). */
    if (vigia_verde(&vigia, agora)) gpio_set(GPIOA, LED_VERDE);
    else                            gpio_clear(GPIOA, LED_VERDE);

    /* Recuperacao: sensor calado por VIGIA_SEM_DADO_MS (reiniciou, queda de tensao, barramento preso)
     * = refaz a init a cada VIGIA_REINIT_MS ate voltar a entregar amostras. */
    if (vigia_reinit(&vigia, agora))
    {
      diag_reinits = vigia.reinits;
      i2c_recover();
      ultimo_status = max30102_init();
      falha_leitura = (ultimo_status != 0);
      if (!falha_leitura) exti1_pendente = 1;
    }

    if (exti1_pendente)
    {
      exti1_pendente = 0;
      ultimo_n = max30102_read(amostras, 32);
      if (ultimo_n < 0) falha_leitura = 1;
      else {
        falha_leitura = 0;
        /* max30102_read() devolve 0 quando a FIFO nao tem amostras novas. Nesse caso
         * processa_amostras() dividiria por n = 0 e leria amostras[0] de uma leitura antiga. */
        if (ultimo_n > 0)
        {
          uint32_t t_dado = systick_ms();
          vigia_dado(&vigia, t_dado);                               /* zera a espera e dispara o verde (so com amostra de verdade) */
          if (diag_blocos++ > 0 && t_dado - diag_t_bloco > diag_max_intervalo_ms)
            diag_max_intervalo_ms = t_dado - diag_t_bloco;          /* > ~150 ms com 17 amostras/bloco = risco de overflow */
          diag_t_bloco = t_dado;
          processa_amostras(ultimo_n);                              /* manda dedo/BPM ao OLED e ao alarme */
        }
      }
    }
  }
}
