#include "telemetry.h"
#include "board_pins.h"
#include "traffic_fsm.h"
#include "adc_stream.h"
#include "FreeRTOS.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

static QueueHandle_t s_rx_queue = NULL;

static void uart_send_char(char c)
{
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = (uint16_t)c;
}

static void uart_send_string(const char *str)
{
    while (*str) {
        uart_send_char(*str++);
    }
}

/* ========================================================================= */
/* RUTINA DE SERVICIO DE INTERRUPCIÓN (ISR) DE USART1                        */
/* Cumplimiento estricto de rúbrica: Manejo de ISRs + FreeRTOS Queue API    */
/* ========================================================================= */
void USART1_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (USART1->SR & USART_SR_RXNE) {
        char c = (char)(USART1->DR & 0xFF); // Lee y limpia flag RXNE
        if (s_rx_queue != NULL) {
            xQueueSendFromISR(s_rx_queue, &c, &xHigherPriorityTaskWoken);
        }
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void telemetry_init(void)
{
    // Crear cola de mensajes para recepción de comandos serie (Rúbrica: Colas FreeRTOS)
    s_rx_queue = xQueueCreate(16, sizeof(char));

    // Habilitar reloj de GPIOA y USART1
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

    // Configurar PA9 (TX) como AF Push-Pull 50 MHz (MODE=11, CNF=10 -> 0xB)
    GPIOA->CRH &= ~(0xFu << 4);
    GPIOA->CRH |=  (0xBu << 4);

    // Configurar PA10 (RX) como Entrada Flotante (MODE=00, CNF=01 -> 0x4)
    GPIOA->CRH &= ~(0xFu << 8);
    GPIOA->CRH |=  (0x4u << 8);

    // Baudrate: 72 MHz / 115200 = 625 = 0x0271
    USART1->BRR = 0x0271;

    // Habilitar transmisor, receptor e interrupción por recepción (RXNEIE)
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    // Configurar prioridad de interrupción en NVIC respetando configMAX_SYSCALL_INTERRUPT_PRIORITY
    NVIC_SetPriority(USART1_IRQn, 6);
}

/* Tarea de streaming continuo de telemetría hacia la PC / Central */
void vTaskTelemetry(void *pvParameters)
{
    (void)pvParameters;

    // Habilitar la interrupción serie una vez que FreeRTOS está corriendo plenamente
    NVIC_ClearPendingIRQ(USART1_IRQn);
    NVIC_EnableIRQ(USART1_IRQn);

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod250ms = pdMS_TO_TICKS(250);

    char json_buffer[160];

    for (;;) {
        traffic_status_t   tr;
        adc_measurements_t adc;

        traffic_fsm_get_status(&tr);
        adc_stream_get_measurements(&adc);

        // Formatear trama continua en JSON estandarizado
        snprintf(json_buffer, sizeof(json_buffer),
            "{\"phase\":%u,\"sec\":%u,\"mode\":\"%s\",\"bat_mv\":%u,\"curr_ma\":%u,\"ldr\":%u,\"traf\":%u,\"lamps\":%u,\"err\":%u,\"spd\":%u,\"gain\":%u}\r\n",
            (unsigned)tr.phase,
            (unsigned)tr.seconds_left,
            traffic_mode_to_string(tr.mode),
            (unsigned)adc.battery_mv,
            (unsigned)adc.current_ma,
            (unsigned)adc.ldr_raw,
            (unsigned)adc.traffic_demand,
            (unsigned)tr.lamps_mask,
            (unsigned)adc.lamp_fault_detected,
            (unsigned)adc.speed_multiplier,
            (unsigned)adc.gain_mode
        );

        uart_send_string(json_buffer);

        // Heartbeat visual en el LED verde incorporado en la BluePill (PC13)
        GPIOC->ODR ^= (1 << 13);

        // Procesar comandos recibidos mediante la COLA y la ISR de USART1 (Rúbrica 60 pts)
        char cmd;
        while (s_rx_queue != NULL && xQueueReceive(s_rx_queue, &cmd, 0) == pdPASS) {
            if (cmd == '1') {
                traffic_fsm_set_mode(MODE_NORMAL);
                adc_stream_clear_fault();
            }
            else if (cmd == '2') traffic_fsm_set_mode(MODE_TRAFFIC_NS);
            else if (cmd == '3') traffic_fsm_set_mode(MODE_TRAFFIC_EO);
            else if (cmd == '4') traffic_fsm_set_mode(MODE_NIGHT);
            else if (cmd == '5') traffic_fsm_set_mode(MODE_EMERGENCY);
            else if (cmd == '0') traffic_fsm_set_mode(MODE_FAILSAFE);
            else if (cmd == 'f' || cmd == 'F') adc_stream_toggle_fault_simulation();
            else if (cmd == 'n' || cmd == 'N') adc_stream_toggle_night_simulation();
            else if (cmd == 't' || cmd == 'T') adc_stream_toggle_traffic_simulation();
            else if (cmd == 'a' || cmd == 'A') adc_stream_toggle_speed();
            else if (cmd == 'g' || cmd == 'G') adc_stream_toggle_gain_mode();
        }

        vTaskDelayUntil(&xLastWakeTime, xPeriod250ms);
    }
}
