#include "traffic_fsm.h"
#include "board_pins.h"
#include "adc_stream.h"
#include "semphr.h"

static traffic_status_t g_status;
static SemaphoreHandle_t g_status_mutex = NULL;

/* Actualiza físicamente los registros ODR/BSRR de GPIOB según la máscara de lámparas */
static void update_physical_lamps(uint16_t mask)
{
    uint32_t bsrr_val = 0;

    // --- Fase 1: Norte / Sur (PB12 - PB15) ---
    if (mask & LAMP_MASK_NS_RED) bsrr_val |= GPIO_BSRR_BS12; else bsrr_val |= GPIO_BSRR_BR12;
    if (mask & LAMP_MASK_NS_YEL) bsrr_val |= GPIO_BSRR_BS13; else bsrr_val |= GPIO_BSRR_BR13;
    if (mask & LAMP_MASK_NS_GRN) bsrr_val |= GPIO_BSRR_BS14; else bsrr_val |= GPIO_BSRR_BR14;
    if (mask & LAMP_MASK_NS_PED) bsrr_val |= GPIO_BSRR_BS15; else bsrr_val |= GPIO_BSRR_BR15;

    // --- Fase 2: Este / Oeste (PB5 - PB8) ---
    if (mask & LAMP_MASK_EO_RED) bsrr_val |= GPIO_BSRR_BS5;  else bsrr_val |= GPIO_BSRR_BR5;
    if (mask & LAMP_MASK_EO_YEL) bsrr_val |= GPIO_BSRR_BS6;  else bsrr_val |= GPIO_BSRR_BR6;
    if (mask & LAMP_MASK_EO_GRN) bsrr_val |= GPIO_BSRR_BS7;  else bsrr_val |= GPIO_BSRR_BR7;
    if (mask & LAMP_MASK_EO_PED) bsrr_val |= GPIO_BSRR_BS8;  else bsrr_val |= GPIO_BSRR_BR8;

    GPIOB->BSRR = bsrr_val;
}

void traffic_fsm_init(void)
{
    g_status_mutex = xSemaphoreCreateMutex();

    g_status.mode         = MODE_NORMAL;
    g_status.phase        = 1;
    g_status.seconds_left = 30;
    g_status.lamps_mask   = 0;
    g_status.ped_ns_audio = AUDIO_CAD_OFF;
    g_status.ped_eo_audio = AUDIO_CAD_OFF;

    // Inicializar pines de luminarias en GPIOB como salida Push-Pull 2 MHz (MODE=10, CNF=00 -> 0x2)
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    // PB5, PB6, PB7, PB8
    GPIOB->CRL &= ~((0xFu << 20) | (0xFu << 24) | (0xFu << 28));
    GPIOB->CRL |=  ((0x2u << 20) | (0x2u << 24) | (0x2u << 28));

    GPIOB->CRH &= ~((0xFu << 0) | (0xFu << 16) | (0xFu << 20) | (0xFu << 24) | (0xFu << 28));
    GPIOB->CRH |=  ((0x2u << 0) | (0x2u << 16) | (0x2u << 20) | (0x2u << 24) | (0x2u << 28));

    // Iniciar con todas las lámparas apagadas
    update_physical_lamps(0);
}

void traffic_fsm_set_mode(traffic_mode_t new_mode)
{
    if (g_status_mutex != NULL) {
        if (xSemaphoreTake(g_status_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            g_status.mode = new_mode;
            xSemaphoreGive(g_status_mutex);
        }
    }
}

void traffic_fsm_get_status(traffic_status_t *out_status)
{
    if (out_status == NULL) return;
    if (g_status_mutex != NULL) {
        if (xSemaphoreTake(g_status_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            *out_status = g_status;
            xSemaphoreGive(g_status_mutex);
        }
    }
}

const char* traffic_mode_to_string(traffic_mode_t mode)
{
    switch (mode) {
        case MODE_NORMAL:      return "NORMAL_80S";
        case MODE_TRAFFIC_NS:  return "TRAFICO_NS";
        case MODE_TRAFFIC_EO:  return "TRAFICO_EO";
        case MODE_NIGHT:       return "NOCHE_INTERMIT";
        case MODE_EMERGENCY:   return "EMERGENCIA";
        case MODE_FAILSAFE:    return "FALLA_SEGURA";
        default:               return "DESCONOCIDO";
    }
}

/* Tarea Principal de Control de Tráfico (FreeRTOS) */
void vTaskTrafficFSM(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    uint8_t step_counter = 0;
    uint8_t night_toggle = 0;

    for (;;) {
        traffic_mode_t current_mode;
        
        xSemaphoreTake(g_status_mutex, portMAX_DELAY);
        current_mode = g_status.mode;
        xSemaphoreGive(g_status_mutex);

        switch (current_mode) {
            /* -------------------------------------------------------------
             * MODO NORMAL: CICLO ESTRICTO DE 80 SEGUNDOS
             * ------------------------------------------------------------- */
            case MODE_NORMAL:
            case MODE_TRAFFIC_NS:
            case MODE_TRAFFIC_EO: {
                uint8_t t_ns_grn = (current_mode == MODE_TRAFFIC_NS) ? 45 : ((current_mode == MODE_TRAFFIC_EO) ? 20 : 30);
                uint8_t t_eo_grn = (current_mode == MODE_TRAFFIC_EO) ? 40 : ((current_mode == MODE_TRAFFIC_NS) ? 15 : 26);
                
                uint8_t s1_end = t_ns_grn;
                uint8_t s2_end = s1_end + 5;  // 5s aviso fin cruce peatonal
                uint8_t s3_end = s2_end + 5;  // 5s amarillo NS
                uint8_t s4_end = s3_end + 2;  // 2s todo rojo despeje
                uint8_t s5_end = s4_end + t_eo_grn; // verde EO
                uint8_t s6_end = s5_end + 5;  // 5s aviso fin cruce peatonal EO
                uint8_t s7_end = s6_end + 5;  // 5s amarillo EO
                uint8_t s8_end = s7_end + 2;  // 2s todo rojo despeje

                uint8_t phase_id = 1;
                uint8_t sec_rem = 0;
                uint16_t mask = 0;
                uint8_t aud_ns = AUDIO_CAD_OFF;
                uint8_t aud_eo = AUDIO_CAD_OFF;

                if (step_counter < s1_end) {
                    phase_id = 1; // NS Verde + Peatón NS Habilitado
                    sec_rem = s1_end - step_counter;
                    mask = LAMP_MASK_NS_GRN | LAMP_MASK_NS_PED | LAMP_MASK_EO_RED;
                    aud_ns = AUDIO_CAD_SLOW;
                } else if (step_counter < s2_end) {
                    phase_id = 2; // NS Verde + Aviso Fin Peatón NS
                    sec_rem = s2_end - step_counter;
                    mask = LAMP_MASK_NS_GRN | LAMP_MASK_EO_RED;
                    aud_ns = AUDIO_CAD_FAST;
                } else if (step_counter < s3_end) {
                    phase_id = 3; // NS Amarillo + EO Rojo
                    sec_rem = s3_end - step_counter;
                    mask = LAMP_MASK_NS_YEL | LAMP_MASK_EO_RED;
                    aud_ns = AUDIO_CAD_OFF;
                } else if (step_counter < s4_end) {
                    phase_id = 4; // Todo Rojo Despeje
                    sec_rem = s4_end - step_counter;
                    mask = LAMP_MASK_NS_RED | LAMP_MASK_EO_RED;
                } else if (step_counter < s5_end) {
                    phase_id = 5; // EO Verde + Peatón EO Habilitado
                    sec_rem = s5_end - step_counter;
                    mask = LAMP_MASK_EO_GRN | LAMP_MASK_EO_PED | LAMP_MASK_NS_RED;
                    aud_eo = AUDIO_CAD_SLOW;
                } else if (step_counter < s6_end) {
                    phase_id = 6; // EO Verde + Aviso Fin Peatón EO
                    sec_rem = s6_end - step_counter;
                    mask = LAMP_MASK_EO_GRN | LAMP_MASK_NS_RED;
                    aud_eo = AUDIO_CAD_FAST;
                } else if (step_counter < s7_end) {
                    phase_id = 7; // EO Amarillo + NS Rojo
                    sec_rem = s7_end - step_counter;
                    mask = LAMP_MASK_EO_YEL | LAMP_MASK_NS_RED;
                    aud_eo = AUDIO_CAD_OFF;
                } else {
                    phase_id = 8; // Todo Rojo Despeje Final
                    sec_rem = s8_end - step_counter;
                    mask = LAMP_MASK_NS_RED | LAMP_MASK_EO_RED;
                }

                xSemaphoreTake(g_status_mutex, portMAX_DELAY);
                g_status.phase        = phase_id;
                g_status.seconds_left = sec_rem;
                g_status.lamps_mask   = mask;
                g_status.ped_ns_audio = aud_ns;
                g_status.ped_eo_audio = aud_eo;
                xSemaphoreGive(g_status_mutex);

                update_physical_lamps(mask);

                step_counter++;
                if (step_counter >= s8_end) {
                    step_counter = 0;
                }
                break;
            }

            /* -------------------------------------------------------------
             * MODO NOCHE: AMARILLO INTERMITENTE A 1 HZ / AUDIO APAGADO
             * ------------------------------------------------------------- */
            case MODE_NIGHT: {
                step_counter = 0;
                night_toggle = !night_toggle;
                uint16_t mask = (night_toggle) ? (LAMP_MASK_NS_YEL | LAMP_MASK_EO_YEL) : 0;

                xSemaphoreTake(g_status_mutex, portMAX_DELAY);
                g_status.phase        = 99; // Fase Noche
                g_status.seconds_left = 1;
                g_status.lamps_mask   = mask;
                g_status.ped_ns_audio = AUDIO_CAD_OFF;
                g_status.ped_eo_audio = AUDIO_CAD_OFF;
                xSemaphoreGive(g_status_mutex);

                update_physical_lamps(mask);
                break;
            }

            /* -------------------------------------------------------------
             * MODO EMERGENCIA: VERDE PRIORITARIO NS / ROJO TOTAL EO
             * ------------------------------------------------------------- */
            case MODE_EMERGENCY: {
                step_counter = 0;
                uint16_t mask = LAMP_MASK_NS_GRN | LAMP_MASK_EO_RED;

                xSemaphoreTake(g_status_mutex, portMAX_DELAY);
                g_status.phase        = 100;
                g_status.seconds_left = 0;
                g_status.lamps_mask   = mask;
                g_status.ped_ns_audio = AUDIO_CAD_OFF;
                g_status.ped_eo_audio = AUDIO_CAD_OFF;
                xSemaphoreGive(g_status_mutex);

                update_physical_lamps(mask);
                break;
            }

            /* -------------------------------------------------------------
             * MODO FALLA SEGURA: DESTELLO DE ALERTA AMARILLO + ROJO
             * ------------------------------------------------------------- */
            case MODE_FAILSAFE:
            default: {
                step_counter = 0;
                night_toggle = !night_toggle;
                uint16_t mask = (night_toggle) ? (LAMP_MASK_NS_YEL | LAMP_MASK_EO_RED) : 0;

                xSemaphoreTake(g_status_mutex, portMAX_DELAY);
                g_status.phase        = 101;
                g_status.seconds_left = 1;
                g_status.lamps_mask   = mask;
                g_status.ped_ns_audio = AUDIO_CAD_OFF;
                g_status.ped_eo_audio = AUDIO_CAD_OFF;
                xSemaphoreGive(g_status_mutex);

                update_physical_lamps(mask);
                break;
            }
        }

        adc_measurements_t adc_m;
        adc_stream_get_measurements(&adc_m);
        uint32_t step_delay_ms = (adc_m.speed_multiplier == 5) ? 200 : 1000;

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(step_delay_ms));
    }
}
