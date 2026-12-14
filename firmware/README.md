# Central Semafórica Inteligente Autónoma - Hackathon 2026
**Firmware Multitarea en STM32F103 (BluePill) con FreeRTOS v10.x**
*Técnicas Digitales II - UTN Facultad Regional Córdoba*

---

## 📌 Descripción General
Este proyecto implementa el sistema embebido central (Punto D de la consigna) para la encrucijada semafórica inteligente de 2 fases completas (Norte/Sur y Este/Oeste). El sistema opera de manera **100% autónoma y continua**:
* **Streaming Continuo de ADC:** Digitaliza en segundo plano la corriente de ramas LED, el sensor de luz LDR (Día/Noche), la demanda de tráfico y la tensión de batería de respaldo.
* **Motor de Decisión Adaptativo:** Conmuta de forma automática entre el ciclo normal de 80s, el modo noche intermitente, el modo hora pico/tráfico y modos de falla sin requerir comandos de un operador humano.
* **Señales Sonoras Peatonales:** Modula los buzzers para cruce peatonal seguro (1 Hz) y aviso de despeje (4 Hz), silenciándolos automáticamente durante la noche.
* **Supervisor Host en PC:** Script en Python que procesa el flujo JSON por USART1, despliega un dashboard interactivo en vivo y genera un registro CSV.

---

## 🔌 Mapa de Conexiones de Hardware (BluePill)

| Función | Pin STM32 | Modo / Configuración | Destino en Protoboard / Circuito |
| :--- | :---: | :---: | :--- |
| **Rojo NS** | `PB12` | Salida Push-Pull | Driver / LED Rojo Vía Norte/Sur |
| **Amarillo NS** | `PB13` | Salida Push-Pull | Driver / LED Amarillo Vía Norte/Sur |
| **Verde NS** | `PB14` | Salida Push-Pull | Driver / LED Verde Vía Norte/Sur |
| **Flecha Peatonal NS** | `PB15` | Salida Push-Pull | Driver / LED Flecha Peatonal NS |
| **Rojo EO** | `PB5` | Salida Push-Pull | Driver / LED Rojo Vía Este/Oeste |
| **Amarillo EO** | `PB6` | Salida Push-Pull | Driver / LED Amarillo Vía Este/Oeste |
| **Verde EO** | `PB7` | Salida Push-Pull | Driver / LED Verde Vía Este/Oeste |
| **Flecha Peatonal EO** | `PB8` | Salida Push-Pull | Driver / LED Flecha Peatonal EO |
| **Buzzer Cruce NS** | `PA8` | Salida Push-Pull / Modulada | Etapa Clase A de Audio (3er Año) / Buzzer NS |
| **Buzzer Cruce EO** | `PB0` | Salida Push-Pull / Modulada | Etapa Clase A de Audio (3er Año) / Buzzer EO |
| **Sensor Corriente** | `PA0` | ADC1_IN0 (Analógico) | Resistencia Shunt / Acondicionamiento de 3er Año |
| **Sensor LDR (Luz)** | `PA1` | ADC1_IN1 (Analógico) | Divisor resistivo con fotorresistencia LDR |
| **Sensor Tráfico** | `PA2` | ADC1_IN2 (Analógico) | Potenciómetro o pulsador de demanda vehicular |
| **Tensión Batería** | `PA3` | ADC1_IN3 (Analógico) | Divisor resistivo 1:4 del banco de baterías (12V) |
| **UART TX** | `PA9` | AF Push-Pull (115200 bps) | Conversor USB-UART RX (hacia la PC) |
| **UART RX** | `PA10`| Entrada Flotante | Conversor USB-UART TX (hacia la PC) |
| **Heartbeat LED** | `PC13`| Salida Push-Pull | LED integrado BluePill (parpadeo en reposo) |

---

## 🚦 Cronograma del Ciclo Normal de 80 Segundos

| Fase | Duración | Semáforo Norte/Sur | Semáforo Este/Oeste | Buzzer Peatonal |
| :---: | :---: | :---: | :---: | :---: |
| **1** | **30 s** | **VERDE** + Flecha Peatonal | **ROJO** | Cruce NS Lento (1 Hz) |
| **2** | **5 s** | **VERDE** (Aviso fin cruce) | **ROJO** | Cruce NS Rápido (4 Hz) |
| **3** | **5 s** | **AMARILLO** | **ROJO** | Silenciado |
| **4** | **2 s** | **ROJO (Todo Rojo)** | **ROJO (Todo Rojo)** | Silenciado |
| **5** | **26 s** | **ROJO** | **VERDE** + Flecha Peatonal | Cruce EO Lento (1 Hz) |
| **6** | **5 s** | **ROJO** | **VERDE** (Aviso fin cruce) | Cruce EO Rápido (4 Hz) |
| **7** | **5 s** | **ROJO** | **AMARILLO** | Silenciado |
| **8** | **2 s** | **ROJO (Todo Rojo)** | **ROJO (Todo Rojo)** | Silenciado |
| **Total**| **80 s** | *(Suma: 30 + 5 + 5 + 2 + 26 + 5 + 5 + 2 = 80s)* | | |

---

## 💻 Instrucciones de Uso y Compilación

### 1. Compilar el Firmware
```bash
cd firmware
make clean && make -j4
```
Genera los binarios `app.elf`, `app.bin` y `app.hex` optimizados.

### 2. Flashear la BluePill (ST-Link / OpenOCD)
```bash
make flash
```
*(O utilizar STM32CubeProgrammer / st-flash apuntando a `app.bin` en `0x08000000`).*

### 3. Ejecutar el Monitor Supervisor en la PC
```bash
# Modo con hardware conectado por USB-UART a 115200 baudios:
python3 tools/central_host.py --port /dev/ttyUSB0

# Modo demostración / simulación en pantalla sin hardware:
python3 tools/central_host.py --demo
```
El supervisor desplegará un tablero en tiempo real con el estado de las luces, mediciones del ADC y registrará todas las tramas en `telemetria_hackathon.csv`.
