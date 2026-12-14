#ifndef ADC_STREAM_H
#define ADC_STREAM_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

/**
 * ============================================================================
 * MÓDULO: adc_stream.h
 * Muestreo continuo de canales analógicos y streaming de mediciones
 * ============================================================================
 */

typedef struct {
    uint16_t current_ma;          // Corriente de consumo de ramas LED (mA)
    uint16_t ldr_raw;             // Nivel de luz ambiental (0=Oscuro, 4095=Luz plena)
    uint8_t  traffic_demand;      // Demanda vehicular digital (1=Vehículos detectados, 0=Libre)
    uint16_t battery_mv;          // Tensión del banco de baterías de respaldo (mV)
    uint8_t  lamp_fault_detected; // Bandera: 1 si se detecta lámpara quemada
    uint8_t  speed_multiplier;    // 1 = Tiempo real (80s), 5 = Modo Acelerado para pruebas
    uint8_t  gain_mode;           // 1 = Etapa OpAmp 5to (3.57x / 1.0 ohm), 0 = Shunt Directo 4to (1.0x / 2.2 ohm)
} adc_measurements_t;

void adc_stream_init(void);
void adc_stream_get_measurements(adc_measurements_t *out_data);
void adc_stream_toggle_fault_simulation(void);
void adc_stream_toggle_night_simulation(void);
void adc_stream_toggle_traffic_simulation(void);
void adc_stream_toggle_speed(void);
void adc_stream_toggle_gain_mode(void);
uint8_t adc_stream_get_gain_mode(void);
void adc_stream_clear_fault(void);

void vTaskADCStream(void *pvParameters);

#endif /* ADC_STREAM_H */
