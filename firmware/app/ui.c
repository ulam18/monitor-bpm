#include "ui.h"
#include "oled.h"
#include "spi.h"
#include "systick.h"          /* AJUSTE: o seu systick.h */

/* ----------------------------------------------------------------------------
 *  CONFIGURACOES
 * -------------------------------------------------------------------------- */
#define UI_MODO_TESTE       0      /* 1 = simulador de telas, 0 = usa dados reais */
#define PERIODO_QUADRO_MS   100U   /* 10 telas por segundo                        */
#define TIMEOUT_DADO_MS     3000U  /* sem dado novo por 3 s -> Modo de Espera     */

/* AJUSTE AQUI: nome da funcao de milissegundos do seu systick.c */
#define MILLIS()   systick_ms()

/* ----------------------------------------------------------------------------
 *  DADOS VINDOS DO SENSOR
 * -------------------------------------------------------------------------- */
static volatile bool     s_recebeu;
static volatile bool     s_dedo;
static volatile uint16_t s_bpm;
static volatile uint8_t  s_qualidade;
static volatile uint32_t s_ultimo_ms;

/* Faixa do alarme (vem de alarme.c, via main) */
static volatile uint16_t s_min, s_max;
static volatile uint8_t  s_edicao, s_alarme;

void ui_faixa(uint16_t min, uint16_t max, uint8_t edicao, uint8_t alarme)
{
    s_min = min; s_max = max; s_edicao = edicao; s_alarme = alarme;
}

/* Escreve v (0..999) em buf, sem zeros a esquerda; devolve o novo fim. */
static char *num_texto(char *buf, uint16_t v)
{
    if (v > 999) v = 999;
    if (v >= 100) *buf++ = (char)('0' +  v / 100);
    if (v >= 10)  *buf++ = (char)('0' + (v / 10) % 10);
    *buf++ = (char)('0' + v % 10);
    return buf;
}

/* Tela de ajuste: "Limite MIN" ou "Limite MAX", valor grande e a faixa completa. */
static void desenha_edicao(void)
{
    uint16_t min = s_min, max = s_max;
    uint8_t  ed  = s_edicao;

    char faixa[16], *p = faixa;
    *p++ = 'F'; *p++ = 'a'; *p++ = 'i'; *p++ = 'x'; *p++ = 'a'; *p++ = ' ';
    p = num_texto(p, min);
    *p++ = ' '; *p++ = 'a'; *p++ = ' ';
    p = num_texto(p, max);
    *p = '\0';

    char valor[4];
    *num_texto(valor, ed == 1 ? min : max) = '\0';

    oled_texto_centro(2, ed == 1 ? "Limite MIN" : "Limite MAX", 2);
    oled_texto_centro(24, valor, 4);
    oled_texto_centro(56, faixa, 1);
}

void monitor_atualiza(bool dedo, uint16_t bpm, uint8_t qualidade)
{
    if (qualidade > 4) qualidade = 4;

    s_dedo      = dedo;
    s_bpm       = bpm;
    s_qualidade = qualidade;
    s_ultimo_ms = MILLIS();          /* carimba a hora da chegada */
    s_recebeu   = true;
}

uint8_t calcula_qualidade(uint32_t amplitude_pulso)
{
    if (amplitude_pulso <   200) return 0;
    if (amplitude_pulso <  1000) return 1;
    if (amplitude_pulso <  3000) return 2;
    if (amplitude_pulso <  8000) return 3;
    return 4;
}

/* ----------------------------------------------------------------------------
 *  ESTADOS E TELAS
 * -------------------------------------------------------------------------- */
typedef enum {
    ESTADO_ESPERA,      /* nao chega dado                      */
    ESTADO_SEM_DEDO,    /* sensor ok, sem dedo                 */
    ESTADO_MEDINDO,     /* dedo presente, BPM ainda nao pronto */
    ESTADO_BPM          /* BPM disponivel                      */
} Estado;

static Estado calcula_estado(void)
{
    if (!s_recebeu || (MILLIS() - s_ultimo_ms) >= TIMEOUT_DADO_MS)
        return ESTADO_ESPERA;
    if (!s_dedo)     return ESTADO_SEM_DEDO;
    if (s_bpm == 0)  return ESTADO_MEDINDO;
    return ESTADO_BPM;
}

/* [coracao] BPM ........ [barras] */
static void desenha_cabecalho(uint8_t qualidade)
{
    oled_coracao(0, 0, 2);
    oled_texto(28, 3, "BPM", 2);
    oled_barras(102, 19, qualidade);
}

static void desenha_tela(Estado estado)
{
    uint16_t bpm  = s_bpm;
    uint8_t  qual = s_qualidade;

    oled_limpa();

    if (s_edicao) {                      /* editando a faixa: tem prioridade sobre as outras telas */
        desenha_edicao();
        return;
    }

    switch (estado) {
    case ESTADO_ESPERA:
        oled_texto_centro(12, "Modo de", 2);
        oled_texto_centro(34, "Espera",  2);
        break;

    case ESTADO_SEM_DEDO:
        desenha_cabecalho(0);
        oled_texto_centro(34, "Sem dedo", 2);
        break;

    case ESTADO_MEDINDO:
        desenha_cabecalho(qual);
        oled_texto_centro(34, "Medindo...", 2);
        break;

    case ESTADO_BPM: {
        if (bpm > 999) bpm = 999;

        char texto[4];
        *num_texto(texto, bpm) = '\0';

        desenha_cabecalho(qual);
        oled_texto_centro(28, texto, 4);
        break;
    }
    }

    if (s_alarme && estado == ESTADO_BPM)        /* alarme ativo: moldura em volta da tela */
        oled_retangulo_vazio(0, 0, 128, 64);
}

/* ----------------------------------------------------------------------------
 *  SIMULADOR (ciclo de 25 s) - so com UI_MODO_TESTE = 1
 *   0-4 s espera | 4-8 s sem dedo | 8-13 s medindo | 13-25 s BPM
 * -------------------------------------------------------------------------- */
#if UI_MODO_TESTE
static void simulador(void)
{
    static uint32_t t_ultimo = 0;
    if ((MILLIS() - t_ultimo) < 500U) return;
    t_ultimo = MILLIS();

    uint32_t t = MILLIS() % 25000U;

    if (t < 4000U) {
        /* nao chama nada: o timeout leva ao Modo de Espera */
    } else if (t < 8000U) {
        monitor_atualiza(false, 0, 0);
    } else if (t < 13000U) {
        monitor_atualiza(true, 0, (uint8_t)(1 + (t - 8000U) / 2500U));
    } else {
        monitor_atualiza(true, (uint16_t)(70 + (t / 1000U) % 25U),
                         (uint8_t)(3 + (t / 3000U) % 2U));
    }
}
#endif

/* ----------------------------------------------------------------------------
 *  API
 * -------------------------------------------------------------------------- */
void ui_init(void)
{
    spi2_init();
    oled_init();
}

void ui_atualiza(void)
{
    static uint32_t t_quadro = 0;

#if UI_MODO_TESTE
    simulador();
#endif

    if ((MILLIS() - t_quadro) >= PERIODO_QUADRO_MS) {
        t_quadro = MILLIS();
        desenha_tela(calcula_estado());
        oled_atualiza();
    }
}