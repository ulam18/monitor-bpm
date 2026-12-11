# Monitor de BPM com Alarme

Projeto final de Sistemas Embarcados I. Protótipo didático, sem finalidade diagnóstica.

## Resumo do projeto
&emsp;Esse Projeto tem como objetivo ler o batimento cardíaco apartir do dedo do paciente. Para mostrar o valor será implementado um display OLED ao mesmo tempo que armazena-se no computador. Por fim será adicionado um marcador de faixa em que quando o BPM está na faixa de valores ajustados pelos botões será acendido um LED verde e quando não será acendido um LED vermelho com um sinal sonoro produzido por um buzzer.

## Requisitos
&emsp;Será utilizado como microcontrolador o STM32f411CEU6 pois os membros do grupo já tinham e cumpre com os requisitos necessrios do projeto. Também será utilizado o GPIO como configuração direto no registradores. Ademais o projeto terá dois barramentos sendo esse o I2C para comunicação com o sensor e o SPI para comunicação com o display. Por fim será utilizado dois itens opicionais o EXTI1 que verificará a existencia de dados do sensor marcando as interrupções como momento de leitura sem ter que ficar consultando o sensor em laço, o outro sera um timer que estipulará um duty cycle para ligar e desligar o buzzer sem ocupar a CPU.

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
(a preencher quando o firmware estiver pronto)

## Entrega
14/12/2026

