#include "adc_stream.h"
#include "board_pins.h"
#include "traffic_fsm.h"
#include "semphr.h"

static adc_measurements_t g_adc_data;
static SemaphoreHandle_t  g_adc_mutex = NULL;

static uint8_t s_sim_fault   = 0;
static uint8_t s_sim_night   = 0;
static uint8_t s_sim_traffic = 0;
static uint8_t s_speed_mult  = 1;
static uint8_t s_gain_mode   = 0; // 0 = Directo Shunt 4to (1.0x / 2.2 ohm sin filtro OpAmp), 1 = OpAmp 5to

static uint8_t  s_lamp_fault_latched = 0;
static uint8_t  s_ns_seen            = 0;
static uint8_t  s_eo_seen            = 0;
static uint16_t s_ns_max_seen        = 0;
static uint16_t s_eo_max_seen        = 0;

/* ========================================================================= */
/* FILTRO DIGITAL DE 8VO ORDEN (Smith DSP Guide - Cascada de 4 Biquads)     */
/* Butterworth pasa-bajos fc = 5 Hz @ fs = 100 Hz                            */
/* ========================================================================= */
typedef struct {
    float b0, b1, b2;
    float a1, a2;
    float w1, w2;
    uint8_t initialized;
} biquad_stage_t;

static biquad_stage_t s_biquads[4] = {
    {0.023080f, 0.046161f, 0.023080f, 1.793962f, -0.886283f, 0.0f, 0.0f, 0},
    {0.020886f, 0.041772f, 0.020886f, 1.623406f, -0.706950f, 0.0f, 0.0f, 0},
    {0.019469f, 0.038939f, 0.019469f, 1.513291f, -0.591168f, 0.0f, 0.0f, 0},
    {0.018780f, 0.037560f, 0.018780f, 1.459706f, -0.534826f, 0.0f, 0.0f, 0}
};

static float apply_8th_order_iir(float x)
{
    float val = x;
    for (int i = 0; i < 4; i++) {
        biquad_stage_t *b = &s_biquads[i];
        if (!b->initialized) {
            // Precarga en estado estacionario para evitar retardo de arranque
            float dc_gain_denom = 1.0f - b->a1 - b->a2;
            if (dc_gain_denom != 0.0f) {
                b->w1 = val / dc_gain_denom;
                b->w2 = b->w1;
            }
            b->initialized = 1;
        }
        float w0 = val + b->a1 * b->w1 + b->a2 * b->w2;
        float out = b->b0 * w0 + b->b1 * b->w1 + b->b2 * b->w2;
        b->w2 = b->w1;
        b->w1 = w0;
        val = out;
    }
    return val;
}

static uint16_t read_adc_channel(uint8_t channel)
{
    // Seleccionar canal regular
    ADC1->SQR3 = (channel & 0x1F);

    // Iniciar conversión por software
    ADC1->CR2 |= ADC_CR2_ADON;

    // Aguardar fin de conversión (EOC)
    uint32_t timeout = 50000;
    while (!(ADC1->SR & ADC_SR_EOC) && --timeout);

    // Lectura del registro de datos (limpia automáticamente el flag EOC)
    return (uint16_t)(ADC1->DR & 0x0FFF);
}

void adc_stream_init(void)
{
    g_adc_mutex = xSemaphoreCreateMutex();

    g_adc_data.current_ma          = 250;
    g_adc_data.ldr_raw             = 2000;
    g_adc_data.traffic_demand      = 0;
    g_adc_data.battery_mv          = 12400;
    g_adc_data.lamp_fault_detected = 0;
    g_adc_data.speed_multiplier    = 1;
    g_adc_data.gain_mode           = s_gain_mode;

    // 1. Habilitar reloj de GPIOA y ADC1
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_ADC1EN;

    // 2. Configurar PA0 (Shunt NS), PA1 (LDR), PA3 (Batería), PA5 (Shunt EO) como entrada analógica (MODE=00, CNF=00)
    //    Configurar PA2 (Sensor/Pulsador Tráfico) y PA4 (Falla) como Entrada Digital con Pull-Up interno
    GPIOA->CRL &= ~0x00FFFFFF;
    GPIOA->CRL |=  (0x8u << 8) | (0x8u << 16); // PA2 y PA4: Input with pull-up/pull-down
    GPIOA->ODR |=  (1 << 2)    | (1 << 4);     // Activar Pull-Up en PA2 y PA4

    // 3. Ajustar divisor de reloj ADC: 72 MHz / 6 = 12 MHz
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    // 4. Tiempo de muestreo: 55.5 ciclos en canales 0 (NS), 1 (LDR), 3 (Bat) y 5 (EO)
    ADC1->SMPR2 |= (0x5u << 0) | (0x5u << 3) | (0x5u << 9) | (0x5u << 15);

    // Longitud de secuencia regular: 1 conversión
    ADC1->SQR1 &= ~ADC_SQR1_L;

    // 6. Encender ADC y calibrar
    ADC1->CR2 |= ADC_CR2_ADON;

    // Pequeño retardo de estabilización
    for (volatile int i = 0; i < 10000; i++);

    // Calibración obligatoria del ADC
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while (ADC1->CR2 & ADC_CR2_RSTCAL);
    ADC1->CR2 |= ADC_CR2_CAL;
    while (ADC1->CR2 & ADC_CR2_CAL);
}

void adc_stream_toggle_fault_simulation(void)
{
    s_sim_fault = !s_sim_fault;
}

void adc_stream_toggle_night_simulation(void)
{
    s_sim_night = !s_sim_night;
}

void adc_stream_toggle_traffic_simulation(void)
{
    s_sim_traffic = !s_sim_traffic;
}

void adc_stream_toggle_speed(void)
{
    s_speed_mult = (s_speed_mult == 1) ? 5 : 1;
}

void adc_stream_toggle_gain_mode(void)
{
    s_gain_mode = !s_gain_mode;
}

uint8_t adc_stream_get_gain_mode(void)
{
    return s_gain_mode;
}

void adc_stream_clear_fault(void)
{
    s_lamp_fault_latched = 0;
    s_ns_seen            = 0;
    s_eo_seen            = 0;
    s_ns_max_seen        = 0;
    s_eo_max_seen        = 0;
}

void adc_stream_get_measurements(adc_measurements_t *out_data)
{
    if (out_data == NULL) return;
    if (g_adc_mutex != NULL) {
        if (xSemaphoreTake(g_adc_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            *out_data = g_adc_data;
            xSemaphoreGive(g_adc_mutex);
        }
    }
}

/* Tarea de muestreo continuo de canales analógicos */
void vTaskADCStream(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod200ms = pdMS_TO_TICKS(200);

    static uint8_t s_last_phase = 0;
    static uint8_t s_blanking_ticks = 0;

    for (;;) {
        // 1. Leer los canales analógicos físicos del STM32 (Shunt 1 NS, Shunt 2 EO, LDR, Batería)
        uint16_t raw_curr_ns = read_adc_channel(ADC_CH_CURR_NS_PIN); // PA0 (Semáforo 1 - Norte/Sur)
        uint16_t raw_curr_eo = read_adc_channel(ADC_CH_CURR_EO_PIN); // PA5 (Semáforo 2 - Este/Oeste)
        uint16_t raw_curr    = raw_curr_ns + raw_curr_eo;
        uint16_t raw_ldr     = read_adc_channel(ADC_CH_LDR_PIN);
        uint16_t raw_bat     = read_adc_channel(ADC_CH_BATTERY_PIN);

        // 2. Filtrado digital IIR de 8vo orden (Smith DSP Guide)
        float filtered_curr_f = apply_8th_order_iir((float)raw_curr);
        if (filtered_curr_f < 0.0f) filtered_curr_f = 0.0f;
        uint16_t filtered_curr = (uint16_t)filtered_curr_f;

        // 3. Conversión de tensión de ADC (mV)
        uint32_t vadc_mv = ((uint32_t)filtered_curr * 3300UL) / 4095UL;
        uint16_t curr_ma;

        if (s_gain_mode == 1) {
            // Modo OpAmp 5to: G = 3.57, R_shunt = 1.00 ohm
            // I_ma = (vadc_mv * 10000UL) / 35700UL
            curr_ma = (uint16_t)(((uint32_t)vadc_mv * 10000UL) / 35700UL);
        } else {
            // Modo Shunt Directo 4to: G = 1.00, R_shunt = 2.20 ohm
            // I_ma = (vadc_mv * 10UL) / 22UL
            curr_ma = (uint16_t)(((uint32_t)vadc_mv * 10UL) / 22UL);
        }

        // 4. Tensión de batería (divisor 1:4).
        // Si PA3 está desconectado o en banco de pruebas (< 2000 cuentas / < 6.4V),
        // se adopta 12.4V por defecto para evitar alarmas espurias de batería descargada.
        uint16_t bat_mv;
        if (raw_bat > 2000) {
            bat_mv = (uint16_t)(((uint32_t)raw_bat * 3300UL * 4UL) / 4095UL);
        } else {
            bat_mv = 12400; // Valor seguro por defecto en protoboard / banco
        }

        // 5. Entradas digitales y pulsador de prueba (PA4):
        uint8_t btn_fault_pressed = (!(GPIOA->IDR & (1 << 4)));
        if (btn_fault_pressed || s_sim_fault) {
            s_lamp_fault_latched = 1; // Disparo manual / test
        }

        // Entrada Digital de Tráfico en PA2 (Pulsador o sensor inductivo a GND)
        uint8_t btn_traffic_pressed = (!(GPIOA->IDR & (1 << 2)));
        uint8_t traffic_active = (btn_traffic_pressed || s_sim_traffic);

        // Simulación de LDR si fue forzado:
        if (s_sim_night) {
            raw_ldr = 400; // Fuerza oscuridad
        }

        // 6. Detección Inteligente de Falla en Circuito Real (Desconexión o quemado de LED):
        traffic_status_t tr_status;
        traffic_fsm_get_status(&tr_status);

        // Detectar cambio de fase para activar tiempo de guarda (Blanking Time)
        if (tr_status.phase != s_last_phase) {
            s_last_phase = tr_status.phase;
            s_blanking_ticks = 2; // 2 ticks de 200 ms = 400 ms de guarda
        } else if (s_blanking_ticks > 0) {
            s_blanking_ticks--;
        }

        // Registrar presencia física de semáforos cuando conducen corriente (> 6 cuentas):
        if (raw_curr_ns > 6) {
            s_ns_seen = 1;
            if (raw_curr_ns > s_ns_max_seen) s_ns_max_seen = raw_curr_ns;
        }
        if (raw_curr_eo > 6) {
            s_eo_seen = 1;
            if (raw_curr_eo > s_eo_max_seen) s_eo_max_seen = raw_curr_eo;
        }

        // Detección en Semáforo 1 (NS):
        // Si el semáforo estaba operando (s_ns_seen == 1), tiene lámparas encendidas en la FSM,
        // pasó el blanking time, y la corriente cae bruscamente a cero o a menos de la mitad:
        if (!s_lamp_fault_latched && s_blanking_ticks == 0) {
            if (s_ns_seen && (tr_status.lamps_mask & 0x0F) != 0) {
                if (raw_curr_ns < 4 || (s_ns_max_seen > 10 && raw_curr_ns < (s_ns_max_seen / 2))) {
                    s_lamp_fault_latched = 1;
                }
            }
            if (s_eo_seen && (tr_status.lamps_mask & 0xF0) != 0) {
                if (raw_curr_eo < 4 || (s_eo_max_seen > 10 && raw_curr_eo < (s_eo_max_seen / 2))) {
                    s_lamp_fault_latched = 1;
                }
            }
        }

        // Actualizar datos globales protegidos
        xSemaphoreTake(g_adc_mutex, portMAX_DELAY);
        g_adc_data.current_ma          = curr_ma;
        g_adc_data.ldr_raw             = raw_ldr;
        g_adc_data.traffic_demand      = traffic_active;
        g_adc_data.battery_mv          = bat_mv;
        g_adc_data.lamp_fault_detected = s_lamp_fault_latched;
        g_adc_data.speed_multiplier    = s_speed_mult;
        g_adc_data.gain_mode           = s_gain_mode;
        xSemaphoreGive(g_adc_mutex);

        vTaskDelayUntil(&xLastWakeTime, xPeriod200ms);
    }
}
