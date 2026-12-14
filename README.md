# Monitor de BPM com Alarme

Projeto final de Sistemas Embarcados I. Protótipo didático, sem finalidade diagnóstica.

## Resumo do projeto
&emsp;Esse Projeto tem como objetivo ler o batimento cardíaco a partir do dedo do paciente. Para mostrar o valor será implementado um display OLED ao mesmo tempo que armazena-se no computador. Por fim será adicionado um marcador de faixa em que quando o BPM está na faixa de valores ajustados pelos botões será acendido um LED verde e quando não será acendido um LED vermelho com um sinal sonoro produzido por um buzzer.

## Requisitos
&emsp;Será utilizado como microcontrolador o STM32f411CEU6 pois os membros do grupo já tinham e cumpre com os requisitos necessários do projeto. Também será utilizado o GPIO como configuração direto no registradores. Ademais o projeto terá dois barramentos sendo esse o I2C para comunicação com o sensor e o SPI para comunicação com o display. Por fim será utilizado dois itens opcionais o EXTI1 que verificará a existência de dados do sensor marcando as interrupções como momento de leitura sem ter que ficar consultando o sensor em laço, o outro sera um timer que estipulará um duty cycle para ligar e desligar o buzzer sem ocupar a CPU.

## Ligações da protoboard

Black Pill (STM32F411), lógica de 3,3 V. Fonte dos pinos: `docs/mapa_de_pinos.md` (esquemático definitivo).

| Módulo | Sinal | Pino da Black Pill | Observação |
|---|---|---|---|
| Sensor MAX30102 | SCL | PB8 | I2C1, pull-up externo 2,2 kΩ |
| | SDA | PB9 | I2C1, pull-up externo 2,2 kΩ |
| | INT | PB1 | EXTI1, ativo em baixo, pull-up 10 kΩ |
| | VIN / GND | 3V3_P / GND | |
| Display OLED SSD1306 | CS | PB12 | via resistor 33 Ω |
| | SCK (D0) | PB13 | SPI2, via resistor 33 Ω |
| | DC | PB14 | 0 = comando, 1 = dado |
| | MOSI (D1) | PB15 | SPI2, via resistor 33 Ω |
| | RES | PA4 | reset ativo em baixo |
| | VCC / GND | 3V3_P / GND | |
| Botão MODO | – | PA0 | ativo em baixo, pull-up 10 kΩ, RC de 1 kΩ + 100 nF |
| Botão AJUSTE | – | PA1 | idem |
| LED verde | – | PA8 | resistor 270 Ω |
| LED vermelho | – | PA9 | resistor 270 Ω |
| Buzzer | PWM | PB4 | TIM3 CH1, via 680 Ω no transistor NPN (BC547 na protoboard, BC847 na PCB) |
| UART (CH340) | TX | PA2 | liga no RX do CH340 |
| | RX | PA3 | liga no TX do CH340 |

PA13 e PA14 ficam livres para o SWD (ST-LINK). Todos os GND são comuns.

## Equipe
| Integrante | Responsável por |
|---|---|
| Nicholas Frutuoso Guimarães | Hardware (esquemático, layout, protoboard), SPI/OLED e buzzer |
| Henrique Akira Fujihara Nobuyasu | Firmware (GPIO, I2C, EXTI, sensor, algoritmo, integração) |
| Maria Luisa Gonçalves Ferreira | Validação, documentação, UART e scripts Python |

## Estrutura do repositório
- `firmware/` — código do STM32 (drivers, dispositivos, aplicação)
- `hardware/` — esquemático e layout no KiCad, Gerbers, vista 3D, fotos
- `tools/` — scripts Python e de depuração (GDB)
- `docs/` — proposta, capturas de sinal e relatório

## Como compilar e gravar

Requisitos (WSL Ubuntu 24.04): `arm-none-eabi-gcc`, `make`, `openocd`, `arm-none-eabi-gdb`.

```bash
cd firmware
make          # gera monitor_bpm.elf e monitor_bpm.bin
make test     # testes de lógica no PC (gcc nativo, sem hardware)
make flash    # grava via ST-LINK/SWD (OpenOCD)
make debug    # abre OpenOCD + GDB (debug.gdb: reset, load, break main)
```

Para o ST-LINK aparecer no WSL, rode no PowerShell do Windows como administrador:

```powershell
usbipd list
usbipd bind   --busid <BUSID do ST-LINK>
usbipd attach --wsl --busid <BUSID do ST-LINK>
```

## Monitoramento no PC (UART)

A placa envia uma linha por bloco de amostras, a 115200 baud, 8N1, pelo adaptador CH340:

`$BPM,bpm,min,max,alarme,dedo,qualidade,ir_medio`

Exemplo: `$BPM,72,60,100,0,1,3,48213` (bpm 0 = sem medida).

```powershell
pip install pyserial matplotlib
python tools/logger_bpm.py COM5                        # grava bpm_AAAAMMDD_HHMMSS.csv (Ctrl+C para parar)
python tools/grafico_bpm.py bpm_AAAAMMDD_HHMMSS.csv    # salva o gráfico .png ao lado do CSV
```

Troque `COM5` pela porta do CH340 (Gerenciador de Dispositivos → Portas).

Para testar sem a placa, use um par de portas virtuais do com0com:
`python tools/simula_placa.py COM7` e, em outro terminal, `python tools/logger_bpm.py COM8`.

Ligação da UART: PA2 (TX) → RX do CH340, PA3 (RX) → TX do CH340, GND comum.

## Entrega
14/12/2026

