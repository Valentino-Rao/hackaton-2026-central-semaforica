#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "stm32f103xb.h"

/**
 * ============================================================================
 * ASIGNACIÓN DE PINES - CENTRAL INTELIGENTE DE SEMÁFOROS (HACKATHON 2026)
 * Microcontrolador: STM32F103C8T6 (BluePill) @ 72 MHz
 * ============================================================================
 */

/* ----------------------------------------------------------------------------
 * 1. LUMINARIAS FASE 1: VÍA NORTE / SUR (Puerto B)
 * ---------------------------------------------------------------------------- */
#define LED_NS_RED_PORT         GPIOB
#define LED_NS_RED_PIN          12      // PB12: Rojo Vehicular NS
#define LED_NS_YEL_PORT         GPIOB
#define LED_NS_YEL_PIN          13      // PB13: Amarillo Vehicular NS
#define LED_NS_GRN_PORT         GPIOB
#define LED_NS_GRN_PIN          14      // PB14: Verde Vehicular NS
#define LED_NS_PED_PORT         GPIOB
#define LED_NS_PED_PIN          15      // PB15: Flecha Peatonal / Verde Peatón NS

/* ----------------------------------------------------------------------------
 * 2. LUMINARIAS FASE 2: VÍA ESTE / OESTE (Puerto B)
 * ---------------------------------------------------------------------------- */
#define LED_EO_RED_PORT         GPIOB
#define LED_EO_RED_PIN          5       // PB5: Rojo Vehicular EO
#define LED_EO_YEL_PORT         GPIOB
#define LED_EO_YEL_PIN          6       // PB6: Amarillo Vehicular EO
#define LED_EO_GRN_PORT         GPIOB
#define LED_EO_GRN_PIN          7       // PB7: Verde Vehicular EO
#define LED_EO_PED_PORT         GPIOB
#define LED_EO_PED_PIN          8       // PB8: Flecha Peatonal / Verde Peatón EO

/* ----------------------------------------------------------------------------
 * 3. SEÑALES SONORAS / BUZZERS PEATONALES
 * ---------------------------------------------------------------------------- */
#define BUZZER_NS_PORT          GPIOA
#define BUZZER_NS_PIN           8       // PA8: Buzzer / Audio Peatonal Cruce NS
#define BUZZER_NS_MIRROR_PORT   GPIOB
#define BUZZER_NS_MIRROR_PIN    1       // PB1: Buzzer NS en paralelo (junto a PB0 en el mismo conector)
#define BUZZER_EO_PORT          GPIOB
#define BUZZER_EO_PIN           0       // PB0: Buzzer / Audio Peatonal Cruce EO

/* ----------------------------------------------------------------------------
 * 4. CANALES ANALÓGICOS DE MEDICIÓN CONTINUA (ADC1 - Puerto A)
 * ---------------------------------------------------------------------------- */
#define ADC_CH_CURRENT_PIN      0       // PA0: Alias de compatibilidad
#define ADC_CH_CURR_NS_PIN      0       // PA0 (ADC1_IN0): Shunt Semáforo 1 (Norte / Sur)
#define ADC_CH_CURR_EO_PIN      5       // PA5 (ADC1_IN5): Shunt Semáforo 2 (Este / Oeste)
#define ADC_CH_LDR_PIN          1       // PA1 (ADC1_IN1): Sensor LDR Luz Ambiente (Día/Noche)
#define ADC_CH_BATTERY_PIN      3       // PA3 (ADC1_IN3): Tensión Banco Baterías Respaldo

/* ----------------------------------------------------------------------------
 * 5. PINES DE ENTRADA DIGITAL Y PRUEBA RÁPIDA (Stand-Alone Testing)
 * ---------------------------------------------------------------------------- */
#define TRAFFIC_BTN_PORT        GPIOA
#define TRAFFIC_BTN_PIN         2       // PA2: Entrada digital (Pull-Up) para pulsador/lazo de tráfico
#define TEST_FAULT_BTN_PORT     GPIOA
#define TEST_FAULT_BTN_PIN      4       // PA4: Pulsador a GND (Pull-Up interno) para simular falla

/* ----------------------------------------------------------------------------
 * 6. COMUNICACIÓN SERIE Y TELEMETRÍA (USART1 @ 115200 bps - Puerto A)
 * ---------------------------------------------------------------------------- */
#define UART_TX_PORT            GPIOA
#define UART_TX_PIN             9       // PA9: USART1 TX
#define UART_RX_PORT            GPIOA
#define UART_RX_PIN             10      // PA10: USART1 RX

/* ----------------------------------------------------------------------------
 * 7. INDICADOR DE ESTADO / HEARTBEAT DEL SISTEMA OPERATIVO
 * ---------------------------------------------------------------------------- */
#define LED_HEARTBEAT_PORT      GPIOC
#define LED_HEARTBEAT_PIN       13      // PC13: LED integrado BluePill (Activo Bajo)

#endif /* BOARD_PINS_H */
