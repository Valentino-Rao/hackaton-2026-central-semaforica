#!/usr/bin/env python3
"""
================================================================================
CENTRAL HOST - SUPERVISOR Y MONITOR EN TIEMPO REAL (HACKATHON 2026)
Recibe y procesa el streaming continuo de la BluePill (STM32F103)
================================================================================
"""

import sys
import time
import json
import argparse
import csv
import random
from datetime import datetime

try:
    import serial
except ImportError:
    serial = None

def clear_screen():
    sys.stdout.write("\033[2J\033[H")
    sys.stdout.flush()

def format_lamp_state(active, color_code="32"):
    return f"\033[1;{color_code}m[ ON ]\033[0m" if active else "\033[1;30m[ -- ]\033[0m"

def render_dashboard(data, log_count):
    clear_screen()
    phase = data.get("phase", 0)
    sec = data.get("sec", 0)
    mode = data.get("mode", "DESCONOCIDO")
    bat_mv = data.get("bat_mv", 0)
    bat_v = bat_mv / 1000.0
    bat_pct = max(0, min(100, int((bat_v - 10.5) / (12.6 - 10.5) * 100)))
    curr_ma = data.get("curr_ma", 0)
    ldr = data.get("ldr", 0)
    traf = data.get("traf", 0)
    lamps = data.get("lamps", 0)
    err = data.get("err", 0)

    # Decodificar bits de lámparas
    ns_red = bool(lamps & (1 << 0))
    ns_yel = bool(lamps & (1 << 1))
    ns_grn = bool(lamps & (1 << 2))
    ns_ped = bool(lamps & (1 << 3))

    eo_red = bool(lamps & (1 << 4))
    eo_yel = bool(lamps & (1 << 5))
    eo_grn = bool(lamps & (1 << 6))
    eo_ped = bool(lamps & (1 << 7))

    now_str = datetime.now().strftime("%H:%M:%S")

    print("=" * 76)
    print(f"      CENTRAL DE SEMÁFOROS INTELIGENTE - HACKATHON 2026      [{now_str}]")
    print("=" * 76)
    
    # Estado general
    mode_color = "\033[1;36m"
    if "NOCHE" in mode: mode_color = "\033[1;33m"
    elif "EMERGENCIA" in mode: mode_color = "\033[1;31m"
    elif "TRAFICO" in mode: mode_color = "\033[1;35m"

    print(f" MODO AUTÓNOMO : {mode_color}{mode:<16}\033[0m | FASE: \033[1;37m{phase:<2}\033[0m | TIEMPO RESTANTE: \033[1;33m{sec:>2}s\033[0m")
    print("-" * 76)

    # Estado de las vías
    print(" [FASE 1: VÍA NORTE / SUR]                 [FASE 2: VÍA ESTE / OESTE]")
    print(f"  Rojo Vehicular     : {format_lamp_state(ns_red, '31')}             Rojo Vehicular     : {format_lamp_state(eo_red, '31')}")
    print(f"  Amarillo Vehicular : {format_lamp_state(ns_yel, '33')}             Amarillo Vehicular : {format_lamp_state(eo_yel, '33')}")
    print(f"  Verde Vehicular    : {format_lamp_state(ns_grn, '32')}             Verde Vehicular    : {format_lamp_state(eo_grn, '32')}")
    print(f"  Flecha Peatonal    : {format_lamp_state(ns_ped, '36')}             Flecha Peatonal    : {format_lamp_state(eo_ped, '36')}")
    print("-" * 76)

    # Métricas del ADC
    spd = data.get("spd", 1)
    spd_str = "\033[1;33m[x5 ACELERADO (16s)]\033[0m" if spd == 5 else "\033[1;32m[x1 TIEMPO REAL (80s)]\033[0m"
    gain = data.get("gain", 1)
    gain_str = "\033[1;36m[OPAMP 5TO (3.57x / 1.0Ω)]\033[0m" if gain == 1 else "\033[1;33m[DIRECTO 4TO (1.0x / 2.2Ω)]\033[0m"

    print(" [INSTRUMENTACIÓN Y MEDICIÓN CONTINUA POR ADC EN BLUEPILL]")
    bat_bar = "█" * (bat_pct // 5) + "░" * (20 - (bat_pct // 5))
    print(f"  Batería de Respaldo : {bat_v:5.2f} V  [{bat_bar}] {bat_pct}%")
    print(f"  Corriente Ramas LED : {curr_ma:4d} mA")
    print(f"  Sensor Luz (LDR)    : {ldr:4d} cuentas  -> {'\033[1;33m[NOCHE]\033[0m' if ldr < 800 else '\033[1;32m[DÍA]\033[0m'}")
    print(f"  Demanda de Tráfico  : {traf:4d} cuentas  -> {'\033[1;35m[CONGESTIÓN NS]\033[0m' if traf > 2500 else '\033[1;32m[FLUIDO]\033[0m'}")
    print(f"  Front-End Analógico : {gain_str}")
    print(f"  Velocidad de Reloj  : {spd_str}")
    print("-" * 76)

    # Alarmas de Falla
    if err:
        print(" \033[1;41;37m ALERTA CRÍTICA: LÁMPARA EN FALLA O DESCONECTADA (CORRIENTE ANORMAL) \033[0m")
    else:
        print(" \033[1;32m ESTADO DEL SISTEMA: OPERATIVO - SIN FALLAS DETECTADAS (LAZO CERRADO OK)\033[0m")
    
    print("-" * 76)
    print(" [COMANDOS DE PRUEBA EN VIVO PARA PROTOBOARD]:")
    print("  'f': Simular Falla LED   | 'n': Simular Noche      | 't': Simular Tráfico")
    print("  'g': Alternar OpAmp/Dir  | 'a': Acelerar Ciclo x5  | '1': Modo Normal (80s)")
    print("-" * 76)
    print(f" Tramas registradas en CSV: {log_count:<6} | Presione Ctrl+C para salir")
    print("=" * 76)

def run_demo_mode(csv_writer):
    print("Iniciando Modo Demostración / Simulación en Vivo...")
    time.sleep(1)
    
    sec = 30
    phase = 1
    log_count = 0

    while True:
        sec -= 1
        if sec <= 0:
            phase = (phase % 8) + 1
            sec = 30 if phase == 1 else (26 if phase == 5 else (5 if phase in (2,3,6,7) else 2))

        # Generar máscara según fase
        if phase == 1:
            lamps = (1 << 2) | (1 << 3) | (1 << 4) # NS GRN + NS PED + EO RED
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 2:
            lamps = (1 << 2) | (1 << 4)
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 3:
            lamps = (1 << 1) | (1 << 4)
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 4:
            lamps = (1 << 0) | (1 << 4)
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 5:
            lamps = (1 << 6) | (1 << 7) | (1 << 0) # EO GRN + EO PED + NS RED
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 6:
            lamps = (1 << 6) | (1 << 0)
            mode = "NORMAL_80S"
            ldr = 2400
        elif phase == 7:
            lamps = (1 << 5) | (1 << 0)
            mode = "NORMAL_80S"
            ldr = 2400
        else:
            lamps = (1 << 0) | (1 << 4)
            mode = "NORMAL_80S"
            ldr = 2400

        data = {
            "phase": phase,
            "sec": sec,
            "mode": mode,
            "bat_mv": 12380 + random.randint(-20, 20),
            "curr_ma": 245 + random.randint(-5, 5) if lamps else 0,
            "ldr": ldr + random.randint(-30, 30),
            "traf": 120 + random.randint(-10, 10),
            "lamps": lamps,
            "err": 0
        }

        log_count += 1
        csv_writer.writerow([
            datetime.now().isoformat(),
            data["phase"], data["sec"], data["mode"],
            data["bat_mv"], data["curr_ma"], data["ldr"],
            data["traf"], data["lamps"], data["err"]
        ])

        render_dashboard(data, log_count)
        time.sleep(1)

def start_keyboard_thread(ser):
    import threading
    def listener():
        if sys.platform == "win32":
            try:
                import msvcrt
                while ser.is_open:
                    if msvcrt.kbhit():
                        ch = msvcrt.getch().decode("utf-8", errors="ignore")
                        ser.write(ch.encode("utf-8"))
                    time.sleep(0.05)
            except Exception:
                pass
        else:
            try:
                import select, termios, tty
                fd = sys.stdin.fileno()
                if not sys.stdin.isatty():
                    return
                old_settings = termios.tcgetattr(fd)
                try:
                    tty.setcbreak(fd)
                    while ser.is_open:
                        r, _, _ = select.select([sys.stdin], [], [], 0.05)
                        if r:
                            ch = sys.stdin.read(1)
                            if ch:
                                ser.write(ch.encode("utf-8"))
                finally:
                    termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
            except Exception:
                pass

    t = threading.Thread(target=listener, daemon=True)
    t.start()

def main():
    parser = argparse.ArgumentParser(description="Central Host Supervisor - Hackathon 2026 (115200 baudios por defecto)")
    parser.add_argument("port_pos", nargs="?", default=None, help="Puerto serie posicional (ej: /dev/ttyUSB0 o COM3)")
    parser.add_argument("--port", default=None, help="Puerto serie con flag (ej: --port /dev/ttyUSB0 o --port COM3)")
    parser.add_argument("--baud", type=int, default=115200, help="Velocidad en baudios (default: 115200)")
    parser.add_argument("--csv", default="telemetria_hackathon.csv", help="Archivo de log CSV")
    parser.add_argument("--demo", action="store_true", help="Ejecutar en modo demostración sin hardware físico")
    args = parser.parse_args()

    # Resolver puerto serie seleccionado
    default_port = "COM3" if sys.platform == "win32" else "/dev/ttyUSB0"
    target_port = args.port or args.port_pos or default_port

    # Abrir archivo CSV para logging de telemetría
    csv_file = open(args.csv, mode="a", newline="", buffering=1)
    csv_writer = csv.writer(csv_file)
    if csv_file.tell() == 0:
        csv_writer.writerow(["timestamp", "phase", "sec", "mode", "bat_mv", "curr_ma", "ldr", "traf", "lamps", "err"])

    if args.demo:
        try:
            run_demo_mode(csv_writer)
        except KeyboardInterrupt:
            print("\nDemo finalizada.")
        finally:
            csv_file.close()
            sys.exit(0)

    if serial is None:
        print("[ERROR] El módulo 'pyserial' no está disponible.")
        print("Para instalar en Linux: sudo pacman -S python-pyserial  (o pip install pyserial)")
        print("Para probar la interfaz sin placa conectada: python3 tools/central_host.py --demo")
        sys.exit(1)

    print(f"Conectando a {target_port} a {args.baud} baudios...")
    try:
        ser = serial.Serial(target_port, args.baud, timeout=1)
        print(f"Conectado exitosamente a {target_port} @ {args.baud} bps.")
        print("Esperando stream continuo de la BluePill...")
    except Exception as e:
        print(f"[ERROR] No se pudo abrir {target_port} a {args.baud} baudios: {e}")
        print("Tip: Podés probar el visor ahora mismo con: python3 tools/central_host.py --demo")
        sys.exit(1)

    # Iniciar hilo para envío de comandos en caliente desde el teclado
    start_keyboard_thread(ser)

    log_count = 0

    try:
        while True:
            line = ser.readline().decode("utf-8", errors="replace").strip()
            if not line:
                continue

            if line.startswith("{") and line.endswith("}"):
                try:
                    data = json.loads(line)
                    log_count += 1
                    
                    csv_writer.writerow([
                        datetime.now().isoformat(),
                        data.get("phase"),
                        data.get("sec"),
                        data.get("mode"),
                        data.get("bat_mv"),
                        data.get("curr_ma"),
                        data.get("ldr"),
                        data.get("traf"),
                        data.get("lamps"),
                        data.get("err")
                    ])

                    render_dashboard(data, log_count)
                except json.JSONDecodeError:
                    pass
    except KeyboardInterrupt:
        print("\nCerrando supervisor de central...")
    finally:
        csv_file.close()
        ser.close()

if __name__ == "__main__":
    main()
