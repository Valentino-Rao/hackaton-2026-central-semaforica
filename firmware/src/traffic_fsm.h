#ifndef TRAFFIC_FSM_H
#define TRAFFIC_FSM_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

/**
 * ============================================================================
 * MÓDULO: traffic_fsm.h
 * Máquina de Estados FSM para Central de Semáforos Inteligente
 * ============================================================================
 */

/* Modos de Operación de la Central */
typedef enum {
    MODE_NORMAL = 0,        // Ciclo estricto de 80s (35s NS / 31s EO + despejes)
    MODE_TRAFFIC_NS,        // Congestión en NS: Verde NS extendido a 50s
    MODE_TRAFFIC_EO,        // Congestión en EO: Verde EO extendido a 50s
    MODE_NIGHT,             // Noche: Amarillo intermitente 1 Hz, Audio silenciado
    MODE_EMERGENCY,         // Ambulancia/Bomberos: Verde permanente NS, Rojo EO
    MODE_FAILSAFE           // Resguardo por luminaria quemada
} traffic_mode_t;

/* Máscara de bits para lámparas activas */
#define LAMP_MASK_NS_RED    (1 << 0)
#define LAMP_MASK_NS_YEL    (1 << 1)
#define LAMP_MASK_NS_GRN    (1 << 2)
#define LAMP_MASK_NS_PED    (1 << 3)
#define LAMP_MASK_EO_RED    (1 << 4)
#define LAMP_MASK_EO_YEL    (1 << 5)
#define LAMP_MASK_EO_GRN    (1 << 6)
#define LAMP_MASK_EO_PED    (1 << 7)

/* Modos de cadencia de audio peatonal */
#define AUDIO_CAD_OFF       0
#define AUDIO_CAD_SLOW      1   // 1 Hz (Cruce peatonal seguro)
#define AUDIO_CAD_FAST      2   // 4 Hz (Aviso de finalización de cruce)

/* Estructura global de estado de la intersección */
typedef struct {
    traffic_mode_t mode;
    uint8_t        phase;           // Número de fase interna (1 a 8)
    uint8_t        seconds_left;    // Segundos restantes en el estado actual
    uint16_t       lamps_mask;      // Estado físico de las 8 luminarias
    uint8_t        ped_ns_audio;    // Cadencia de audio peatonal NS
    uint8_t        ped_eo_audio;    // Cadencia de audio peatonal EO
} traffic_status_t;

/* Funciones Públicas */
void traffic_fsm_init(void);
void traffic_fsm_set_mode(traffic_mode_t new_mode);
void traffic_fsm_get_status(traffic_status_t *out_status);
const char* traffic_mode_to_string(traffic_mode_t mode);

/* Tarea FreeRTOS */
void vTaskTrafficFSM(void *pvParameters);

#endif /* TRAFFIC_FSM_H */
