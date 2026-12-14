#include "stm32f103xb.h"
#include "FreeRTOS.h"
#include "task.h"

#include "board_pins.h"
#include "traffic_fsm.h"
#include "audio_driver.h"
#include "adc_stream.h"
#include "autonomous_decision.h"
#include "telemetry.h"

/* Inicialización del LED de estado / Heartbeat (PC13) */
static void heartbeat_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH &= ~(0xFu << 20);
    GPIOC->CRH |=  (0x2u << 20); // Output Push-Pull 2 MHz

    // Destello de verificación de arranque: 3 pulsos visibles al resetear
    // Indica con certeza que el microprocesador está alimentado y ejecutando código
    for (int i = 0; i < 3; i++) {
        GPIOC->BRR = GPIO_BRR_BR13;   // LED ON (activo bajo)
        for (volatile int d = 0; d < 350000; d++);
        GPIOC->BSRR = GPIO_BSRR_BS13; // LED OFF
        for (volatile int d = 0; d < 350000; d++);
    }
    GPIOC->BRR = GPIO_BRR_BR13; // Encendido temporal hasta que tome el control la tarea
}

/* Tarea o Gancho de Reposo (Idle Hook) de FreeRTOS */
void vApplicationIdleHook(void)
{
    // Idle hook
}

/* Gancho en caso de agotamiento de memoria dinámica en FreeRTOS */
void vApplicationMallocFailedHook(void)
{
    // Destello rápido continuo para alertar falla de memoria Heap
    for (;;) {
        GPIOC->ODR ^= (1 << 13);
        for (volatile int d = 0; d < 120000; d++);
    }
}

/* Gancho en caso de desbordamiento de pila (Stack Overflow) */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    // Destello ultra-rápido continuo
    for (;;) {
        GPIOC->ODR ^= (1 << 13);
        for (volatile int d = 0; d < 50000; d++);
    }
}

int main(void)
{
    // SystemInit() ya configuró el reloj del sistema de forma segura antes de main()

    // 1. Inicialización y prueba visual de hardware
    heartbeat_init();
    traffic_fsm_init();
    audio_driver_init();
    adc_stream_init();
    autonomous_decision_init();
    telemetry_init();

    // 2. Creación de las tareas de FreeRTOS con sus respectivas prioridades
    BaseType_t ret;
    ret = xTaskCreate(vTaskTrafficFSM,          "TrafficFSM",   256, NULL, 3, NULL);
    if (ret != pdPASS) vApplicationMallocFailedHook();

    ret = xTaskCreate(vTaskAudioDriver,         "Audio",        128, NULL, 2, NULL);
    if (ret != pdPASS) vApplicationMallocFailedHook();

    ret = xTaskCreate(vTaskADCStream,           "ADCStream",    192, NULL, 2, NULL);
    if (ret != pdPASS) vApplicationMallocFailedHook();

    ret = xTaskCreate(vTaskAutonomousDecision,  "AutoDecision", 160, NULL, 2, NULL);
    if (ret != pdPASS) vApplicationMallocFailedHook();

    ret = xTaskCreate(vTaskTelemetry,           "Telem",        256, NULL, 1, NULL);
    if (ret != pdPASS) vApplicationMallocFailedHook();

    // 3. Iniciar el planificador de tiempo real
    vTaskStartScheduler();

    // Si llega a esta línea, la memoria heap fue insuficiente para crear la Idle Task
    vApplicationMallocFailedHook();
    for (;;);
}
