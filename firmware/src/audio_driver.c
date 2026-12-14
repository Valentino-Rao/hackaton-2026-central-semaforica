#include "audio_driver.h"
#include "board_pins.h"
#include "traffic_fsm.h"

void audio_driver_init(void)
{
    // Habilitar reloj de GPIOA y GPIOB
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    // Configurar PA8 como salida Push-Pull 50 MHz (MODE=11, CNF=00 -> 0x3)
    GPIOA->CRH &= ~(0xFu << 0);
    GPIOA->CRH |=  (0x3u << 0);

    // Configurar PB0 (Buzzer EO) y PB1 (Buzzer NS espejo) como salida Push-Pull 50 MHz (MODE=11, CNF=00 -> 0x3)
    GPIOB->CRL &= ~((0xFu << 0) | (0xFu << 4));
    GPIOB->CRL |=  ((0x3u << 0) | (0x3u << 4));

    // Iniciar con buzzers apagados
    GPIOA->BSRR = GPIO_BSRR_BR8;
    GPIOB->BSRR = GPIO_BSRR_BR0 | GPIO_BSRR_BR1;
}

/* Tarea de modulación y generación de audio para buzzers peatonales */
void vTaskAudioDriver(void *pvParameters)
{
    (void)pvParameters;

    uint32_t toggle_counter = 0;

    for (;;) {
        traffic_status_t status;
        traffic_fsm_get_status(&status);

        // Si estamos en modo noche, emergencia o fuera de cruce, silencio absoluto
        if (status.mode == MODE_NIGHT || status.mode == MODE_EMERGENCY) {
            GPIOA->BSRR = GPIO_BSRR_BR8;
            GPIOB->BSRR = GPIO_BSRR_BR0 | GPIO_BSRR_BR1;
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // Resolución de cadencia básica: ciclo cada 25 ms
        toggle_counter++;

        // --- Manejo del Cruce Norte / Sur (Pin PA8 y pin espejo PB1) ---
        if (status.ped_ns_audio == AUDIO_CAD_SLOW) {
            // 1 Hz: 500 ms ON (20 ticks de 25ms), 500 ms OFF (20 ticks)
            if ((toggle_counter % 40) < 20) {
                GPIOA->BSRR = GPIO_BSRR_BS8; // Nivel ALTO (3.3V) -> Buzzer suena
                GPIOB->BSRR = GPIO_BSRR_BS1;
            } else {
                GPIOA->BSRR = GPIO_BSRR_BR8; // Nivel BAJO (0V) -> Buzzer en silencio
                GPIOB->BSRR = GPIO_BSRR_BR1;
            }
        } else if (status.ped_ns_audio == AUDIO_CAD_FAST) {
            // 4 Hz: 125 ms ON (5 ticks), 125 ms OFF (5 ticks)
            if ((toggle_counter % 10) < 5) {
                GPIOA->BSRR = GPIO_BSRR_BS8; // Nivel ALTO
                GPIOB->BSRR = GPIO_BSRR_BS1;
            } else {
                GPIOA->BSRR = GPIO_BSRR_BR8; // Nivel BAJO
                GPIOB->BSRR = GPIO_BSRR_BR1;
            }
        } else {
            GPIOA->BSRR = GPIO_BSRR_BR8;
            GPIOB->BSRR = GPIO_BSRR_BR1;
        }

        // --- Manejo del Cruce Este / Oeste (Pin PB0) ---
        if (status.ped_eo_audio == AUDIO_CAD_SLOW) {
            // 1 Hz: 500 ms ON, 500 ms OFF
            if ((toggle_counter % 40) < 20) {
                GPIOB->BSRR = GPIO_BSRR_BS0; // Nivel ALTO (3.3V) -> Buzzer suena
            } else {
                GPIOB->BSRR = GPIO_BSRR_BR0; // Nivel BAJO (0V) -> Buzzer en silencio
            }
        } else if (status.ped_eo_audio == AUDIO_CAD_FAST) {
            // 4 Hz: 125 ms ON, 125 ms OFF
            if ((toggle_counter % 10) < 5) {
                GPIOB->BSRR = GPIO_BSRR_BS0; // Nivel ALTO
            } else {
                GPIOB->BSRR = GPIO_BSRR_BR0; // Nivel BAJO
            }
        } else {
            GPIOB->BSRR = GPIO_BSRR_BR0;
        }

        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
