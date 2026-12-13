# Gera docs/Correcoes_Firmware_Monitor_BPM.pdf  (python docs/gerar_pdf_correcoes.py)
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib.units import cm
from reportlab.lib import colors
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Preformatted, Table, TableStyle, PageBreak
from xml.sax.saxutils import escape
import os

SAIDA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Correcoes_Firmware_Monitor_BPM.pdf")

ss = getSampleStyleSheet()
H1 = ParagraphStyle("H1", parent=ss["Heading1"], fontSize=17, spaceAfter=6)
H2 = ParagraphStyle("H2", parent=ss["Heading2"], fontSize=13, spaceBefore=12, spaceAfter=4,
                    textColor=colors.HexColor("#8a1c1c"))
P = ParagraphStyle("P", parent=ss["BodyText"], fontSize=10, leading=13.5)
SM = ParagraphStyle("SM", parent=P, fontSize=8.5, leading=11, textColor=colors.HexColor("#444444"))
CELL = ParagraphStyle("CELL", parent=P, fontSize=8.8, leading=11)
CODE = ParagraphStyle("CODE", fontName="Courier", fontSize=8, leading=9.6,
                      backColor=colors.HexColor("#f2f2f2"), borderPadding=4, leftIndent=2, spaceBefore=3, spaceAfter=6)


def p(t, st=P): return Paragraph(t, st)
def code(t): return Preformatted(t.strip("\n"), CODE)


def tabela(linhas, larguras):
    dados = [[p(escape(c) if i else "<b>%s</b>" % escape(c), CELL) for c in l] for i, l in enumerate(linhas)]
    t = Table(dados, colWidths=larguras, repeatRows=1)
    t.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#dddddd")),
        ("GRID", (0, 0), (-1, -1), 0.4, colors.grey),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
    ]))
    return t


s = []
s += [p("Monitor de BPM com Alarme — correções e pendências do firmware", H1),
      p("Projeto final de Sistemas Embarcados I · base: commit c047d91 (11/12/2026) · entrega: 14/12/2026", SM),
      Spacer(1, 6),
      p("<b>Resumo do diagnóstico.</b> O firmware compila sem avisos e os 5 conjuntos de teste de PC passam "
        "(306 verificações). A tabela de vetores, o linker e os registradores estão corretos. Não há um erro único "
        "que impeça tudo de funcionar; há <b>1 defeito confirmado</b>, <b>2 riscos de travamento</b> na placa e "
        "<b>pendências em relação à proposta</b>. Este documento diz onde trocar ou acrescentar código e o que ainda "
        "precisa ser refeito. Nada disso foi testado na placa.")]

s += [p("Visão geral", H2),
      tabela([
          ["#", "Item", "Arquivo", "Tipo", "Prioridade"],
          ["1", "Faltam letras na fonte do OLED", "firmware/devices/oled.c", "Trocar/acrescentar", "Alta"],
          ["2", "Trava se o INT do sensor ficar baixo", "firmware/app/main.c, drivers/exti.c", "Trocar/acrescentar", "Alta"],
          ["3", "LIMIAR_DEDO sem calibração", "firmware/app/main.c", "Medir e trocar valor", "Alta"],
          ["4", "Polaridade do sinal / precisão (T7)", "firmware/app/bpm.c", "Medir; só ajustar se preciso", "Média"],
          ["5", "Sem script Python no PC (T12)", "tools/ (novo arquivo)", "Criar", "Alta"],
          ["6", "README sem 'Como compilar e gravar'", "README.md", "Escrever", "Média"],
          ["7", "LED verde diverge do README", "firmware/app/main.c", "Decidir e (talvez) trocar", "Baixa"],
          ["8", "Testes T0–T12, capturas e relatório", "docs/capturas, docs/relatorio", "Refazer/produzir", "Alta"],
      ], [0.7 * cm, 5.6 * cm, 4.6 * cm, 3.7 * cm, 2.2 * cm])]

# 1
s += [p("1. Fonte do OLED sem letras (defeito confirmado)", H2),
      p("<b>Onde:</b> <font face='Courier'>firmware/devices/oled.c</font>, vetor <font face='Courier'>fonte[]</font> "
        "(logo após a linha do <font face='Courier'>'s'</font>). A tela de edição, criada no commit 93fd4d4, escreve "
        "\"Limite MIN\", \"Limite MAX\" e \"Faixa 60 a 100\", mas a fonte só tem "
        "<font face='Courier'>espaço . - 0-9 B E M P S a d e i l m n o p r s</font>. Faltam <b>L, t, I, N, A, X, F, x</b>; "
        "desenha_char() ignora o que não acha, então o texto aparece quebrado."),
      p("<b>O que fazer:</b> acrescentar estas linhas dentro de <font face='Courier'>fonte[]</font> (colunas de 5 bits, "
        "bit 0 = linha de cima, mesmo formato das existentes):"),
      code("""
    {'A', {0x7E,0x11,0x11,0x11,0x7E}},
    {'F', {0x7F,0x09,0x09,0x09,0x01}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}},
    {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'t', {0x04,0x3F,0x44,0x40,0x20}},
    {'x', {0x44,0x28,0x10,0x28,0x44}},
"""),
      p("<b>Conferir:</b> com UI_MODO_TESTE em 1 (ui.c) ou apertando MODO na placa, a tela deve mostrar "
        "\"Limite MIN\" e \"Faixa 60 a 100\" legíveis. Se mudar algum texto de tela no futuro, confira se todas as "
        "letras existem na fonte.")]

# 2
s += [p("2. Trava quando o INT do MAX30102 não gera nova borda", H2),
      p("<b>Onde:</b> <font face='Courier'>firmware/app/main.c</font> (laço principal) e "
        "<font face='Courier'>firmware/drivers/exti.c</font> (exti1_init). O EXTI1 só reage à <b>borda de descida</b> "
        "do PB1 e o laço só lê o sensor quando <font face='Courier'>exti1_pendente == 1</font>. Se uma leitura falhar "
        "antes de ler INT_STATUS1, o INT continua baixo, não vem outra borda e o firmware nunca mais lê o sensor: "
        "OLED em \"Modo de Espera\" e LED vermelho fixo. Também perde a primeira borda se o INT já estiver baixo "
        "quando o EXTI é habilitado."),
      p("<b>O que fazer — (a)</b> no fim de <font face='Courier'>exti1_init()</font>, depois de "
        "NVIC_EnableIRQ, acrescentar:"),
      code("""
  if (!gpio_read(GPIOB, 1)) exti1_pendente = 1;   /* INT ja estava baixo: ha dado esperando */
"""),
      p("<b>(b)</b> em <font face='Courier'>main.c</font>, logo <b>antes</b> de "
        "<font face='Courier'>if (exti1_pendente)</font>, acrescentar a verificação por nível e uma releitura de "
        "segurança a cada 1 s (declare <font face='Courier'>static uint32_t t_tentativa;</font> junto das outras "
        "variáveis estáticas):"),
      code("""
    /* INT e ativo em baixo: nivel baixo = sensor ainda tem dado. Cobre borda perdida. */
    if (!gpio_read(GPIOB, 1)) exti1_pendente = 1;
    /* Rede de seguranca: sem nenhuma tentativa ha 1 s, le mesmo sem interrupcao. */
    if (systick_expired(t_tentativa, 1000U)) exti1_pendente = 1;
    if (exti1_pendente) t_tentativa = systick_ms();
"""),
      p("<b>Conferir:</b> desconectar e reconectar o fio SDA com o programa rodando; o sistema deve voltar a ler "
        "sozinho em até 1 s. No GDB, <font face='Courier'>ultimo_n</font> volta a ficar positivo. Isso muda o "
        "critério do teste T6 (1 interrupção por bloco): confira que continua dando ~1 leitura a cada 170 ms.")]

# 3
s += [p("3. Calibrar LIMIAR_DEDO (provável causa de \"Sem dedo\" para sempre)", H2),
      p("<b>Onde:</b> <font face='Courier'>firmware/app/main.c:20</font>, "
        "<font face='Courier'>#define LIMIAR_DEDO 20000U</font>. O próprio comentário diz \"Calibre olhando "
        "amostras no GDB\"; o valor nunca foi medido. Com pulso de 215 µs o ADC é de 17 bits (máximo 131071). "
        "Se o valor real com dedo ficar abaixo de 20000, o estado nunca sai de \"Sem dedo\"."),
      p("<b>O que refazer:</b>"),
      p("1. Gravar, abrir <font face='Courier'>make debug</font>, parar em <font face='Courier'>processa_amostras</font>."),
      p("2. Anotar <font face='Courier'>print amostras</font> <b>sem dedo</b> e <b>com dedo</b> (3 medições cada; "
        "ou usar o campo ir_medio da linha $BPM da UART)."),
      p("3. Colocar o LIMIAR_DEDO no ponto médio entre as duas médias (ex.: sem dedo ≈ 3000 e com dedo ≈ 60000 "
        "→ limiar ≈ 30000)."),
      p("4. Reconferir os cortes de <font face='Courier'>calcula_qualidade()</font> em ui.c "
        "(200 / 1000 / 3000 / 8000); eles também são exemplos, não medidos."),
      p("5. Se o valor com dedo ficar perto de 131071 (saturado), reduzir CFG_LED1 em "
        "<font face='Courier'>devices/max30102.c</font> (0x7D = 25 mA; testar 0x3F ≈ 12 mA).")]

# 4
s += [p("4. Polaridade do sinal e precisão (T7)", H2),
      p("<b>Onde:</b> <font face='Courier'>firmware/app/bpm.c</font>. O commit ad2e9d7 admite que a polaridade do "
        "MAX30102 ainda não foi medida e por isso o algoritmo roda dois detectores (d[0] e d[1]). Os testes de PC "
        "usam sinal sintético, não sinal real."),
      p("<b>O que refazer:</b> gravar 30 s de <font face='Courier'>amostras</font> com dedo parado (UART, linha "
        "$BPM), plotar em Python e comparar com um oxímetro/relógio (T7: erro ≤ ±5 BPM em 90% das leituras). "
        "Só mexer em MIN_PICO, N_MIN ou TOL_PCT se o BPM não publicar com sinal real. Corrigir também o comentário "
        "de <font face='Courier'>bpm.h</font> (diz 2 s, o código usa PERDA_AMOSTRAS = 300, isto é, 3 s).")]

# 5
s += [p("5. Script Python no PC (falta criar)", H2),
      p("<b>Onde:</b> <font face='Courier'>tools/</font> só tem .gitkeep. A proposta e o README pedem guardar "
        "os dados no computador (T12), mas nenhum script existe. O firmware já envia, a 115200 8N1, uma linha por "
        "bloco: <font face='Courier'>$BPM,bpm,min,max,alarme,dedo,qualidade,ir_medio\\r\\n</font>."),
      p("<b>O que fazer:</b> criar <font face='Courier'>tools/logger_bpm.py</font> (instalar antes: "
        "<font face='Courier'>pip install pyserial</font>; ajustar a porta COM do CH340):"),
      code('''
import sys, time, serial   # pip install pyserial

porta = sys.argv[1] if len(sys.argv) > 1 else "COM5"
arq = open("bpm_%s.csv" % time.strftime("%Y%m%d_%H%M%S"), "w", encoding="utf-8")
arq.write("t_s,bpm,min,max,alarme,dedo,qualidade,ir_medio\\n")
t0 = time.time()
with serial.Serial(porta, 115200, timeout=1) as s:
    while True:
        linha = s.readline().decode("ascii", "ignore").strip()
        if not linha.startswith("$BPM,"):
            continue                      # ignora lixo / linha cortada
        campos = linha[5:].split(",")
        if len(campos) != 7 or not all(c.isdigit() for c in campos):
            continue
        arq.write("%.2f,%s\\n" % (time.time() - t0, ",".join(campos)))
        arq.flush()
        print(linha)
'''),
      p("Depois: um segundo script (matplotlib) para o gráfico BPM × tempo, que serve de captura do T12 e do T7. "
        "Confira antes se o RX do CH340 está em PA2 (TX do STM32) e o GND comum.")]

# 6
s += [p("6. README: seção \"Como compilar e gravar\"", H2),
      p("<b>Onde:</b> <font face='Courier'>README.md</font>, a seção está escrita como \"(a preencher...)\". A "
        "proposta exige README com build, gravação, depuração e montagem. Neste computador o ARM GCC e o make só "
        "existem no WSL (Ubuntu-24.04); no PowerShell do Windows o <font face='Courier'>make</font> falha. "
        "Texto sugerido:"),
      code("""
## Como compilar e gravar
Requisitos: arm-none-eabi-gcc, make, openocd, arm-none-eabi-gdb (WSL Ubuntu 24.04).

cd firmware
make          # gera monitor_bpm.elf e .bin
make test     # testes de logica no PC (gcc nativo)
make flash    # grava via ST-LINK/SWD (OpenOCD)
make debug    # OpenOCD + GDB (debug.gdb: reset, load, break main)

ST-LINK no WSL (PowerShell do Windows, como administrador, uma vez por sessao):
usbipd list
usbipd bind   --busid <BUSID do ST-LINK>
usbipd attach --wsl --busid <BUSID do ST-LINK>
"""),
      p("Acrescentar também: ligação da protoboard (tabela de docs/mapa_de_pinos.md) e como rodar "
        "tools/logger_bpm.py. Hoje o ST-LINK não aparece na lista do usbipd; confirme o cabo antes de gravar.")]

# 7
s += [p("7. LED verde: README × código", H2),
      p("<b>Onde:</b> <font face='Courier'>firmware/app/main.c</font>, bloco após a leitura da FIFO. O README diz "
        "\"LED verde quando o BPM está na faixa\"; a proposta diz \"LED verde (batimento)\"; o código só pisca "
        "20 ms a cada leitura da FIFO (a cada ~170 ms, sem relação com o batimento nem com a faixa). A equipe "
        "precisa <b>decidir</b> qual vale e alinhar o texto. Se for \"na faixa\", trocar o pisca por:"),
      code("""
    /* dentro do for(;;), junto do controle do LED vermelho; remover o pisca de 20 ms */
    if (bpm_atual && !alarme_ativo()) gpio_set(GPIOA, LED_VERDE);
    else                              gpio_clear(GPIOA, LED_VERDE);
"""),
      p("Esse trecho também elimina o <font face='Courier'>delay_ms(20)</font> bloqueante do laço.")]

# 8
s += [p("8. Testes, capturas e relatório (refazer na placa)", H2),
      p("Nenhum teste de bancada (T0–T12) está registrado: <font face='Courier'>docs/capturas</font> e "
        "<font face='Courier'>docs/relatorio</font> só têm .gitkeep. Só os testes de lógica rodam no PC. "
        "Ordem sugerida, com o que anexar ao relatório:"),
      tabela([
          ["Teste", "O que medir", "Evidência"],
          ["T0/T1", "Ligações x esquemático; 3,3 V ± 3%", "Foto + leitura do multímetro"],
          ["T2/T3", "I2C responde em 0x57, PART_ID = 0x15, subida < 300 ns", "Analisador lógico + osciloscópio"],
          ["T4", "OLED mostra as telas (já com a fonte corrigida)", "Foto + captura da inicialização SPI"],
          ["T5", "50 apertos = cont_modo/cont_ajuste 50 (GDB)", "Print do GDB"],
          ["T6", "1 interrupção por bloco, 100 ± 2 amostras/s", "Captura do INT no analisador"],
          ["T7", "Erro ≤ ±5 BPM em 90% (contra oxímetro)", "CSV do logger + tabela esperado × obtido"],
          ["T8/T9", "Sem dedo → mensagem em 2 s; fora da faixa → alarme em 3 s", "Vídeo/cronômetro"],
          ["T10", "PWM do buzzer a 2700 Hz ± 2%", "Osciloscópio"],
          ["T11/T12", "Consumo ≤ 100 mA; dados no PC sem erro", "Multímetro + CSV"],
      ], [1.6 * cm, 9.2 * cm, 6.0 * cm]),
      Spacer(1, 4),
      p("O relatório ainda precisa de esquemático, layout 2D/3D, tabela esperado × obtido, conclusões e o parágrafo "
        "de contribuição de cada integrante.")]

s += [p("Ordem recomendada", H2),
      p("1) Itens 1 e 2 (código, 30 minutos) → 2) gravar e fazer o item 3 (calibrar o limiar) → 3) item 5 (logger) "
        "e item 4 (T7) → 4) itens 6, 7 e 8 (documentação e testes). Depois de cada mudança rode "
        "<font face='Courier'>make test</font> no WSL e confira que continua sem avisos."),
      Spacer(1, 6),
      p("Limite: este documento vem de análise estática, build e testes de PC. Os itens 2 e 3 são hipóteses de "
        "causa que só a placa confirma; compare com o sintoma real (tela de espera, \"Sem dedo\", BPM que não "
        "aparece, OLED apagado).", SM)]

SimpleDocTemplate(SAIDA, pagesize=A4, leftMargin=2 * cm, rightMargin=2 * cm, topMargin=1.8 * cm,
                  bottomMargin=1.8 * cm, title="Correcoes do firmware - Monitor BPM",
                  author="Equipe Monitor BPM").build(s)
print("ok:", SAIDA)
