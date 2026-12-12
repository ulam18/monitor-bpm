# ==========================================
# MONITOR BPM - CAPTURA DO SINAL BRUTO
# Passo a passo:
#   1. make openocd            (outro terminal)
#   2. make flash              (grava e roda)
#   3. Dedo no sensor, parado, por uns 15 s (ate a tela mostrar "Medindo...")
#   4. make captura            (este script; NAO regrava: so para a CPU e le a RAM)
# Gera captura_raw.bin e captura_idx.bin na pasta firmware.
# ==========================================

set pagination off
set confirm off
set print pretty on

target extended-remote :3333
monitor halt

echo \n=== Estado dos detectores ===\n
print bpm_diag
echo \n=== FIFO ===\n
print max30102_diag
echo \n=== Ultimo bloco ===\n
print diag_min
print diag_max
print diag_media
print diag_max_intervalo_ms

dump binary memory captura_raw.bin (char*)&diag_raw[0] (char*)&diag_raw[512]
dump binary value captura_idx.bin diag_raw_i
echo \nGravado: captura_raw.bin e captura_idx.bin\n

monitor resume
detach
quit
