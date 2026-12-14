# Central semafórica inteligente · Hackatón 2026

Proyecto del **Hackatón Integrador 2026** de Ingeniería Electrónica, UTN – Facultad Regional Córdoba (18 de septiembre de 2026), Grupo 11.
Alumnos de 3ro, 4to y 5to año armamos en un día una central semafórica autónoma para un cruce de dos vías con paso peatonal. Cada año resolvió su parte de la consigna.

<p>
  <img src="fotos/proto_4to.jpg" width="32%">
  <img src="fotos/implementacion_senalizacion_luminosa.jpg" width="32%">
  <img src="fotos/implementacion_etapa_audio.jpg" width="32%">
</p>

## Qué hace

- Ciclo semafórico de 80 s en dos fases (Norte/Sur y Este/Oeste), con flecha peatonal y aviso sonoro de cruce (1 Hz para cruzar, 4 Hz cuando está por terminar).
- Cambia de modo solo: noche intermitente según un LDR, hora pico según la demanda de tráfico, y modo seguro si se quema una luminaria.
- Mide la corriente de cada rama de LEDs con un shunt para detectar luminarias en falla, y la tensión de la batería de respaldo.
- Manda telemetría por UART a la PC, donde un script en Python muestra un panel en vivo y guarda un CSV.

<p align="center">
  <img src="fotos/panel_de_control.png" width="70%">
</p>

## Qué hizo cada año

| Año | Consignas |
| :--- | :--- |
| 3ro | Señalización luminosa con espejo de corriente; señalización sonora con etapa de audio |
| 4to | Detección de luminarias en falla; filtro antialias analógico; filtro digital FIR; control multitarea con FreeRTOS en el STM32F103 |
| 5to | Análisis de confiabilidad; diseño de las placas; cotización; alimentación con batería de respaldo |

## Contenido

```
informe/       informe final (.pdf) y sus fuentes LaTeX (.zip)
firmware/      firmware del STM32F103 (BluePill) con FreeRTOS, sin HAL, y el panel en Python
simulaciones/  simulaciones de LTspice del acondicionamiento de señal y del filtro antialias
consigna/      consigna del hackatón
fotos/         fotos de los prototipos en protoboard
```

Para compilar y cargar el firmware hacen falta `arm-none-eabi-gcc` y un ST-Link; los pasos y el mapa de pines están en [`firmware/README.md`](firmware/README.md), y el armado en protoboard en [`firmware/esquema_de_conexiones.md`](firmware/esquema_de_conexiones.md).
El panel se puede probar sin hardware con `python3 tools/central_host.py --demo`.

## Grupo 11

Francisco Benítez, Agustín Braida, Misael Díaz Sorbera, Pedro Ernst, Ezequiel Osella, Matías Peralta, Enzo Joel Pérez, Tomás Polizze, Valentino Rao y Lucas Sereno.
