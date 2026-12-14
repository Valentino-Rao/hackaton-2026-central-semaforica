#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

void telemetry_init(void);
void vTaskTelemetry(void *pvParameters);

#endif /* TELEMETRY_H */
