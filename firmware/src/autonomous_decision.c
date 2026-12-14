#include "autonomous_decision.h"
#include "adc_stream.h"
#include "traffic_fsm.h"

#define LDR_THRESHOLD_NIGHT         1500    // Por debajo de 1500 cuentas: Oscuridad / Noche (al tapar con el dedo da ~1200)
#define LDR_THRESHOLD_DAY           1800    // Por encima de 1800 cuentas: Luz natural / Día
#define BATTERY_CRITICAL_MV         10500   // 10.5V: Nivel crítico de batería

void autonomous_decision_init(void)
{
    // No requiere inicialización de hardware adicional
}

/* Tarea del Motor de Decisión Autónomo (Auto-Adaptive Engine) */
void vTaskAutonomousDecision(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod500ms = pdMS_TO_TICKS(500);

    uint8_t night_detection_count = 0;
    uint8_t day_detection_count   = 0;
    uint8_t traffic_count         = 0;

    static uint8_t s_failsafe_retry_ticks = 0;

    for (;;) {
        adc_measurements_t adc;
        traffic_status_t   traffic;

        adc_stream_get_measurements(&adc);
        traffic_fsm_get_status(&traffic);

        // 1. PRIORIDAD MÁXIMA: Falla crítica de luminarias con Auto-Recuperación
        if (adc.lamp_fault_detected) {
            if (traffic.mode != MODE_FAILSAFE) {
                traffic_fsm_set_mode(MODE_FAILSAFE);
                s_failsafe_retry_ticks = 0;
            } else {
                // Durante FAILSAFE: Cada 5 segundos (10 ticks de 500ms), intentar auto-recuperarse
                // Si el usuario ya reconectó el LED, el sistema verifica y vuelve solo a NORMAL
                s_failsafe_retry_ticks++;
                if (s_failsafe_retry_ticks >= 10) {
                    s_failsafe_retry_ticks = 0;
                    adc_stream_clear_fault();          // Limpiar bandera de falla para probar
                    traffic_fsm_set_mode(MODE_NORMAL); // Reanudar operación normal
                }
            }
        }
        else if (traffic.mode == MODE_FAILSAFE) {
            // Si la falla se resolvió por restablecimiento de corriente, volver solo a NORMAL
            traffic_fsm_set_mode(MODE_NORMAL);
            s_failsafe_retry_ticks = 0;
        }
        // 2. PRIORIDAD ALTA: Batería crítica (proteger batería y pasar a intermitente)
        // Solo aplica si hay una batería real de 12V conectada en descarga (entre 8.0V y 10.5V)
        else if (adc.battery_mv >= 8000 && adc.battery_mv < BATTERY_CRITICAL_MV) {
            if (traffic.mode != MODE_NIGHT) {
                traffic_fsm_set_mode(MODE_NIGHT);
            }
        }
        // 3. PRIORIDAD NORMAL: Detección automática Día / Noche vía sensor LDR
        else {
            if (adc.ldr_raw < LDR_THRESHOLD_NIGHT) {
                night_detection_count++;
                day_detection_count = 0;
            } else if (adc.ldr_raw > LDR_THRESHOLD_DAY) {
                day_detection_count++;
                night_detection_count = 0;
            }

            // Confirmación sostenida de Noche (2 segundos consecutivos en oscuridad = 4 ticks de 500ms)
            if (night_detection_count >= 4) {
                if (traffic.mode != MODE_NIGHT && traffic.mode != MODE_EMERGENCY) {
                    traffic_fsm_set_mode(MODE_NIGHT);
                }
            }
            // Confirmación sostenida de Día (2 segundos consecutivos con luz = 4 ticks de 500ms)
            else if (day_detection_count >= 4) {
                // Si estaba en modo noche por oscuridad y ahora hay luz, volver automáticamente a normal
                if (traffic.mode == MODE_NIGHT) {
                    traffic_fsm_set_mode(MODE_NORMAL);
                }

                // Evaluar si hay demanda de tráfico en la vía Norte/Sur (digital o simulada)
                if (adc.traffic_demand) {
                    traffic_count++;
                    if (traffic_count >= 2) {
                        if (traffic.mode != MODE_TRAFFIC_NS && traffic.mode != MODE_EMERGENCY) {
                            traffic_fsm_set_mode(MODE_TRAFFIC_NS);
                        }
                    }
                } else {
                    traffic_count = 0;
                    if (traffic.mode != MODE_NORMAL && traffic.mode != MODE_EMERGENCY) {
                        traffic_fsm_set_mode(MODE_NORMAL);
                    }
                }
            }
        }

        vTaskDelayUntil(&xLastWakeTime, xPeriod500ms);
    }
}
