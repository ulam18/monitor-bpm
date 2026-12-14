# ==========================================
# MONITOR BPM - DIAGNOSTICO DA AQUISICAO (MAX30102)
# Mostra a cada 1 s os contadores de FIFO e do bloco de amostras.
# O alvo roda livre: as leituras usam "monitor mdw" (OpenOCD), sem parar a CPU.
#
# Uso (em outro terminal: make openocd):
#   make diag          ou     arm-none-eabi-gdb -x diag.gdb monitor_bpm.elf
# Ctrl+C para sair.
# ==========================================

set pagination off
set confirm off

target extended-remote :3333
monitor reset halt
load

# Enderecos das variaveis (com a CPU parada, antes de soltar)
set $d_fifo  = (unsigned long)&max30102_diag
set $d_min   = (unsigned long)&diag_min
set $d_max   = (unsigned long)&diag_max
set $d_media = (unsigned long)&diag_media
set $d_blocos = (unsigned long)&diag_blocos
set $d_gap   = (unsigned long)&diag_max_intervalo_ms
set $d_dedo  = (unsigned long)&diag_dedo
set $d_status = (unsigned long)&ultimo_status
set $d_finit  = (unsigned long)&diag_falhas_init
set $d_reinit = (unsigned long)&diag_reinits
set $d_bpm    = (unsigned long)&bpm_diag
set $d_bpmat  = (unsigned long)&bpm_atual

# Solta a CPU pelo OpenOCD (o GDB nao fica preso em "continue")
monitor resume

echo \n=== Diagnostico MAX30102 (Ctrl+C para sair) ===\n
echo Leitura da FIFO (struct max30102_diag, em palavras de 32 bits):\n
echo   +0x00: int_status | wr<<8 | ovf<<16 | rd<<24\n
echo   +0x04: n_ultimo (byte baixo)\n
echo   +0x08: leituras   +0x0C: vazias   +0x10: com_overflow\n
echo   +0x14: cheias     +0x18: erros_i2c +0x1C: amostras\n

while 1
  echo \n--------------------------------\n
  echo Init do sensor: status (0=ok, 0xfffffffe=NACK, 0xffffffff=timeout, 0xfffffffd=erro de barramento, 0xfffffff6=modo/ID errado) e falhas na init:\n
  eval "monitor mdw 0x%x 1", $d_status
  eval "monitor mdw 0x%x 1", $d_finit
  echo Re-inicializacoes por falta de dado (sobe = sensor parou de amostrar):\n
  eval "monitor mdw 0x%x 1", $d_reinit
  echo FIFO:\n
  eval "monitor mdw 0x%x 8", $d_fifo
  echo Bloco (min, max, media):\n
  eval "monitor mdw 0x%x 1", $d_min
  eval "monitor mdw 0x%x 1", $d_max
  eval "monitor mdw 0x%x 1", $d_media
  echo Blocos processados, maior intervalo entre blocos (ms):\n
  eval "monitor mdw 0x%x 1", $d_blocos
  eval "monitor mdw 0x%x 1", $d_gap
  echo Dedo (byte baixo):\n
  eval "monitor mdw 0x%x 1", $d_dedo
  echo BPM enviado ao display (0 = "Medindo..."), em 16 bits:\n
  eval "monitor mdh 0x%x 1", $d_bpmat
  echo Algoritmo de BPM (struct bpm_diag, 15 palavras):\n
  echo   +0x00/+0x04: env[0], env[1]   +0x08/+0x0C: picos[0], picos[1]\n
  echo   +0x10: n_iv[0] (byte 0), n_iv[1] (byte 1), depois iv[0][0..] em 16 bits\n
  echo   +0x34: y_max   +0x38: y_min  (filtrado, janela de 256 amostras)\n
  eval "monitor mdw 0x%x 15", $d_bpm
  shell sleep 1
end
