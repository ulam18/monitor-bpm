"""Finge ser a placa: manda linhas $BPM pela porta serial (para testar o logger sem hardware).
Uso: python tools/simula_placa.py COM3
"""
import sys
import time
import serial

porta = sys.argv[1] if len(sys.argv) > 1 else "COM3"
with serial.Serial(porta, 115200) as s:
    while True:
        s.write(b"$BPM,72,60,100,0,1,3,48213\r\n")
        time.sleep(0.17)
