# Esquema de Conexiones de Hardware — Central Semafórica Inteligente
**Hackathon 2026 — Técnicas Digitales II (UTN FRC)**  
*Firmware Multitarea sobre STM32F103C8T6 (BluePill) con FreeRTOS v10.x*

---

## 🚦 2. Conexiones por Subsistema

### A. Semáforo Vía 1 (Norte / Sur) — Luminarias Vehiculares y Peatonales
Pines de salida digital **Push-Pull** (3.3V activo en ALTO):

| Función | Pin BluePill | Conexión en Protoboard |
| :--- | :---: | :--- |
| **Luz Roja (NS)** | `PB12` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Rojo $\rightarrow$ Cátodo a GND |
| **Luz Amarilla (NS)** | `PB13` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Amarillo $\rightarrow$ Cátodo a GND |
| **Luz Verde (NS)** | `PB14` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Verde $\rightarrow$ Cátodo a GND |
| **Flecha Peatonal (NS)** | `PB15` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Blanco/Verde $\rightarrow$ Cátodo a GND |

---

### B. Semáforo Vía 2 (Este / Oeste) — Luminarias Vehiculares y Peatonales
Pines de salida digital **Push-Pull** (3.3V activo en ALTO):

| Función | Pin BluePill | Conexión en Protoboard |
| :--- | :---: | :--- |
| **Luz Roja (EO)** | `PB5` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Rojo $\rightarrow$ Cátodo a GND |
| **Luz Amarilla (EO)** | `PB6` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Amarillo $\rightarrow$ Cátodo a GND |
| **Luz Verde (EO)** | `PB7` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Verde $\rightarrow$ Cátodo a GND |
| **Flecha Peatonal (EO)** | `PB8` | Resistencia $220\ \Omega$ $\rightarrow$ Ánodo LED Blanco/Verde $\rightarrow$ Cátodo a GND |

---

### C. Señalización Sonora Peatonal (Audio / Buzzers)
Pines de salida modulada por software para cruce seguro (1 Hz paso lento, 4 Hz despeje rápido):

| Función | Pin BluePill | Conexión en Protoboard |
| :--- | :---: | :--- |
| **Buzzer Cruce NS** | `PA8` | Resistencia $1\ \text{k}\Omega$ a Base de transistor NPN (BC547), o terminal positivo de Buzzer activo de 3.3V (terminal negativo a GND) |
| **Buzzer Cruce EO** | `PB0` | Resistencia $1\ \text{k}\Omega$ a Base de transistor NPN (BC547), o terminal positivo de Buzzer activo de 3.3V (terminal negativo a GND) |
| *Buzzer Auxiliar NS* | `PB1` | Salida réplica en fase para doble señalización |

---

### D. Entradas Analógicas — Sensores y Monitoreo (ADC1 de 12 bits)
*Rango de medición: 0 a 3.3V (0 a 4095 cuentas).*

| Función | Pin BluePill | Canal ADC | Conexión en Protoboard / Circuito |
| :--- | :---: | :---: | :--- |
| **Sensado Corriente NS** | `PA0` | `ADC1_IN0` | Salida de la etapa de acondicionamiento / Resistor Shunt de la Vía Norte/Sur |
| **Sensado Corriente EO** | `PA5` | `ADC1_IN5` | Salida de la etapa de acondicionamiento / Resistor Shunt de la Vía Este/Oeste |
| **Sensor de Luz (LDR)** | `PA1` | `ADC1_IN1` | **Divisor Resistivo:** Resistencia $10\ \text{k}\Omega$ a 3.3V y Fotorresistencia LDR a GND. El punto medio va a `PA1` |
| **Tensión de Batería** | `PA3` | `ADC1_IN3` | **Divisor Resistivo 1:4:** Resistencia $33\ \text{k}\Omega$ desde +12V batería a `PA3`, y resistencia $10\ \text{k}\Omega$ desde `PA3` a GND (o potenciómetro a 3.3V para simulación) |

---

### E. Entradas Digitales de Control / Demanda (Pulsadores)
*Configuradas con **Pull-Up interno**. Al presionar el botón se conecta directamente a masa (GND).*

| Función | Pin BluePill | Conexión en Protoboard |
| :--- | :---: | :--- |
| **Demanda Vehicular / Tráfico** | `PA2` | Terminal de Pulsador $\rightarrow$ El otro terminal a **GND**. *(Al pulsar, fuerza ciclo adaptativo por alta congestión)* |
| **Inyección Forzada de Falla** | `PA4` | Terminal de Pulsador $\rightarrow$ El otro terminal a **GND**. *(Al pulsar, simula desconexión y dispara modo intermitente failsafe)* |

---

### F. Comunicaciones con PC (Telemetría USART1 y Dashboard)
Velocidad de comunicación: **115200 baudios, 8 bits de datos, 1 bit de parada, sin paridad (8N1)**.

| Función STM32 | Pin BluePill | Conversor USB-Serial (CP2102 / FT232 / CH340) |
| :--- | :---: | :---: |
| **USART1_TX (Transmisión)** | `PA9` | **RXD** del Conversor USB-Serial |
| **USART1_RX (Recepción)** | `PA10` | **TXD** del Conversor USB-Serial |
| **Masa de Referencia** | `GND` | **GND** del Conversor USB-Serial *(Obligatorio puente de masa)* |

---

### G. Diagnóstico de Sistema y Programación
* **`PC13`**: LED integrado en la placa BluePill. Opera como **Heartbeat** conmutando periódicamente para indicar que el kernel FreeRTOS está ejecutando las tareas normalmente.
* **Puerto SWD (cabecera superior):**
  * `3.3V` $\rightarrow$ Pin 1 ST-Link
  * `SWDIO` $\rightarrow$ Pin SWDIO ST-Link
  * `SWCLK` $\rightarrow$ Pin SWCLK ST-Link
  * `GND` $\rightarrow$ Pin GND ST-Link

---

## 🛠️ 3. Guía de Armado Rápido en Protoboard (Paso a Paso)

1. **Alimentación y Masa común:**
   * Conectar el pin `3.3V` de la BluePill a la pista roja superior (`+`).
   * Conectar el pin `GND` de la BluePill a la pista azul inferior (`-`).
   * **Importante:** Conectar el pin `GND` del conversor USB-Serial a la misma pista azul de masa (`-`).

2. **Montaje de los 8 LEDs:**
   * Ubicar 4 LEDs en fila para la Vía Norte/Sur (Rojo, Amarillo, Verde, Azul/Blanco).
   * Ubicar 4 LEDs en fila para la Vía Este/Oeste (Rojo, Amarillo, Verde, Azul/Blanco).
   * Colocar una resistencia de $220\ \Omega$ o $330\ \Omega$ en serie con el ánodo (pata larga) de cada LED hacia el pin correspondiente de la BluePill.
   * Conectar los cátodos (pata corta) directamente a la pista azul de masa (`-`).

3. **Montaje de los 2 Pulsadores:**
   * Conectar un terminal del pulsador de Tráfico a `PA2` y el otro terminal a masa (`-`).
   * Conectar un terminal del pulsador de Falla a `PA4` y el otro terminal a masa (`-`).
   * *(No hacen falta resistencias externas de pull-up porque el microcontrolador tiene pull-ups internos activados por software).*

4. **Sensor LDR (Día / Noche):**
   * Conectar una resistencia de $10\ \text{k}\Omega$ entre la pista roja (`+3.3V`) y una fila libre.
   * Conectar el LDR entre esa misma fila y la pista azul (`- GND`).
   * Conectar un cable jumper desde esa fila al pin `PA1` de la BluePill.

5. **Buzzers Peatonales:**
   * Conectar el terminal positivo (+) del buzzer NS a `PA8` y el negativo a `GND`.
   * Conectar el terminal positivo (+) del buzzer EO a `PB0` y el negativo a `GND`.

---

## 💻 4. Verificación y Puesta en Marcha

### Compilación y Carga del Firmware
Desde la terminal en Linux:
```bash
cd firmware
make clean && make -j4
make flash
```

### Ejecutar el Dashboard de Supervisión en PC
```bash
# Modo interactivo conectado por USB:
python3 tools/central_host.py --port /dev/ttyUSB0

# Modo demostración sin hardware conectado:
python3 tools/central_host.py --demo
```
Al iniciar, el dashboard mostrará en tiempo real el ciclo de 80 segundos, los cambios de fase verde/amarillo/rojo, el estado de los buzzers y las lecturas de corriente y batería.
